#include "Scene.h"

#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "Core/AppSignals.h"
#include "Entity.h"
#include "Geometry/Shape.h"
#include "Render/RenderEnums.h"
#include "Render/RenderIds.h"
#include "Render/Renderer.h"
#include "Render/RenderTarget.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

namespace
{
	/**
	 * @brief 把形状的拓扑类型映射成面向用户的名称
	 *
	 * 这里翻译的是"引擎说了什么"，而不是"用户造了什么"：五类图元各自对应
	 * 的拓扑类型并不唯一，语义更细的类型名要等实体自己记录图元种类。
	 */
	std::string TypeNameOf(Geometry::ShapeType type)
	{
		switch (type)
		{
		case Geometry::ShapeType::Vertex:
			return "顶点";
		case Geometry::ShapeType::Edge:
			return "边";
		case Geometry::ShapeType::Face:
			return "面";
		case Geometry::ShapeType::Solid:
			return "实体";
		case Geometry::ShapeType::Unknown:
			return "未知";
		}

		return "未知";
	}

	/** @brief 把业务选择模式映射成渲染拾取粒度；None 不拾取 */
	std::optional<Render::PickMode> ToPickMode(SelectionMode mode)
	{
		switch (mode)
		{
		case SelectionMode::None:
			break;
		case SelectionMode::Shape:
			return Render::PickMode::Shape;
		case SelectionMode::Vertex:
			return Render::PickMode::Vertex;
		case SelectionMode::Edge:
			return Render::PickMode::Edge;
		case SelectionMode::Face:
			return Render::PickMode::Face;
		case SelectionMode::Solid:
			return Render::PickMode::Solid;
		}

		return std::nullopt;
	}
}

Scene::Scene(Render::Renderer& renderer, AppSignals& appSignals)
	: m_renderer(renderer)
	, m_appSignals(appSignals)
{
}

Scene::~Scene()
{
	// 场景析构时先把自己的渲染对象全部摘除，渲染器引用此刻必然有效。
	for (auto& record : m_records)
	{
		if (record.second.handle.has_value())
		{
			m_renderer.RemoveObject(*record.second.handle);
		}
	}
}

EntityId Scene::AddShape(const Geometry::Shape& shape)
{
	const EntityId id = m_nextId++;

	InsertRecord(id, std::make_unique<Entity>(shape));
	m_appSignals.entitiesChanged.Emit();

	return id;
}

std::vector<EntityId> Scene::AddShapes(const std::vector<Geometry::Shape>& shapes)
{
	if (shapes.empty())
		return {};

	std::vector<EntityId> ids;
	ids.reserve(shapes.size());

	for (const Geometry::Shape& shape : shapes)
	{
		const EntityId id = m_nextId++;
		InsertRecord(id, std::make_unique<Entity>(shape));
		ids.push_back(id);
	}

	// 一次发完：逐个发会让订阅者看到 N 次中间状态
	m_appSignals.entitiesChanged.Emit();

	return ids;
}

std::unique_ptr<Entity> Scene::ReplaceEntity(EntityId id, std::unique_ptr<Entity> entity)
{
	if (entity == nullptr)
		return nullptr;

	const auto it = m_records.find(id);
	const bool wasSelected = it != m_records.end() && !it->second.selected.empty();
	std::unique_ptr<Entity> replaced = TakeRecord(id);

	InsertRecord(id, std::move(entity));
	m_appSignals.entitiesChanged.Emit();

	// 记录被替换后选中态归零：原记录若被选中，选中集合确实少了一项
	if (wasSelected)
	{
		m_appSignals.selectionChanged.Emit();
	}

	return replaced;
}

std::map<EntityId, std::unique_ptr<Entity>> Scene::ReplaceEntities(std::map<EntityId, std::unique_ptr<Entity>> entities)
{
	std::map<EntityId, std::unique_ptr<Entity>> replaced;

	if (entities.empty())
		return replaced;

	bool inserted = false;
	bool replacedSelected = false;

	for (auto& entry : entities)
	{
		if (entry.second == nullptr)
			continue;

		const auto it = m_records.find(entry.first);
		if (it != m_records.end())
		{
			replacedSelected = replacedSelected || !it->second.selected.empty();
			replaced.emplace(entry.first, TakeRecord(entry.first));
		}

		InsertRecord(entry.first, std::move(entry.second));
		inserted = true;
	}

	if (inserted)
	{
		m_appSignals.entitiesChanged.Emit();
	}

	if (replacedSelected)
	{
		m_appSignals.selectionChanged.Emit();
	}

	return replaced;
}

std::unique_ptr<Entity> Scene::TakeEntity(EntityId id)
{
	const auto it = m_records.find(id);

	if (it == m_records.end())
		return nullptr;

	const bool wasSelected = !it->second.selected.empty();
	std::unique_ptr<Entity> entity = TakeRecord(id);

	m_appSignals.entitiesChanged.Emit();

	if (wasSelected)
	{
		m_appSignals.selectionChanged.Emit();
	}

	return entity;
}

std::map<EntityId, std::unique_ptr<Entity>> Scene::TakeEntities(const std::vector<EntityId>& ids)
{
	std::map<EntityId, std::unique_ptr<Entity>> entities;
	bool removedSelected = false;

	for (const EntityId id : ids)
	{
		const auto it = m_records.find(id);

		if (it == m_records.end())
			continue;

		removedSelected = removedSelected || !it->second.selected.empty();
		entities.emplace(id, TakeRecord(id));
	}

	if (!entities.empty())
	{
		m_appSignals.entitiesChanged.Emit();
	}

	if (removedSelected)
	{
		m_appSignals.selectionChanged.Emit();
	}

	return entities;
}

const Entity* Scene::GetEntity(EntityId id) const
{
	const auto it = m_records.find(id);

	if (it == m_records.end())
		return nullptr;

	return it->second.entity.get();
}

std::vector<EntityId> Scene::GetEntityIds() const
{
	std::vector<EntityId> ids;
	ids.reserve(m_records.size());

	for (const auto& record : m_records)
	{
		ids.push_back(record.first);
	}

	return ids;
}

std::size_t Scene::GetEntityCount() const
{
	return m_records.size();
}

void Scene::SetSelectionMode(SelectionMode mode)
{
	if (m_selectionMode == mode)
		return;

	m_selectionMode = mode;

	const bool hadHover = HasHover();

	for (auto& entry : m_records)
	{
		entry.second.hovered.clear();
	}

	ApplyHighlight();

	m_appSignals.selectionModeChanged.Emit();
	if (hadHover)
	{
		m_appSignals.hoverChanged.Emit();
	}
}

SelectionMode Scene::GetSelectionMode() const
{
	return m_selectionMode;
}

void Scene::HoverAt(double displayX, double displayY)
{
	const std::optional<PickResult> picked = PickRecord(displayX, displayY);
	if (!picked.has_value())
	{
		ClearHover();
		return;
	}

	bool changed = false;

	// 悬停只允许落在一个目标上，其余记录上残留的悬停一并清掉
	for (auto& entry : m_records)
	{
		EntityRecord& record = entry.second;
		if (&record != picked->record && !record.hovered.empty())
		{
			record.hovered.clear();
			changed = true;
		}
	}

	EntityRecord& hoveredRecord = *picked->record;
	const bool same = hoveredRecord.hovered.count(picked->subShape) > 0;
	if (!same)
	{
		hoveredRecord.hovered.clear();
		hoveredRecord.hovered.insert(picked->subShape);
		changed = true;
	}

	if (!changed)
		return;

	ApplyHighlight();
	m_appSignals.hoverChanged.Emit();
}

void Scene::ClearHover()
{
	if (!HasHover())
		return;

	for (auto& record : m_records)
	{
		record.second.hovered.clear();
	}

	ApplyHighlight();
	m_appSignals.hoverChanged.Emit();
}

void Scene::SelectAt(double displayX, double displayY)
{
	const std::optional<PickResult> picked = PickRecord(displayX, displayY);
	if (!picked.has_value())
		return;

	if (!picked->record->selected.insert(picked->subShape).second)
		return;

	ApplyHighlight();
	m_appSignals.selectionChanged.Emit();
}

void Scene::ClearSelection()
{
	if (!HasSelection())
		return;

	for (auto& record : m_records)
	{
		record.second.selected.clear();
	}

	ApplyHighlight();
	m_appSignals.selectionChanged.Emit();
}

std::vector<EntityId> Scene::GetSelectedEntityIds() const
{
	std::vector<EntityId> ids;

	for (const auto& record : m_records)
	{
		if (record.second.selected.count(std::nullopt) > 0)
		{
			ids.push_back(record.first);
		}
	}

	return ids;
}

std::vector<EntitySummary> Scene::GetSelectedEntitySummaries() const
{
	std::vector<EntitySummary> summaries;

	for (const auto& record : m_records)
	{
		if (record.second.selected.count(std::nullopt) <= 0)
			continue;

		const Geometry::ShapeType shapeType = record.second.entity->GetShape().GetType();

		EntitySummary summary;
		summary.id = record.first;
		summary.typeName = TypeNameOf(shapeType);
		summaries.push_back(std::move(summary));
	}

	return summaries;
}

void Scene::FitView()
{
	m_renderer.ResetCamera();
}

void Scene::ApplyHighlight()
{
	// 每个目标只出现一次；选中与悬停落在同一目标时保留选中的档位。
	std::map<Render::RenderTarget, Render::HighlightLevel> levels;

	for (const auto& entry : m_records)
	{
		const EntityRecord& record = entry.second;
		if (!record.handle.has_value())
			continue;

		for (const SelectionTarget& target : record.hovered)
		{
			levels[Render::RenderTarget{ *record.handle, target }] = Render::HighlightLevel::Soft;
		}

		for (const SelectionTarget& target : record.selected)
		{
			levels[Render::RenderTarget{ *record.handle, target }] = Render::HighlightLevel::Strong;
		}
	}

	m_renderer.SetHighlighted(levels);
}

std::unique_ptr<Entity> Scene::TakeRecord(EntityId id)
{
	const auto it = m_records.find(id);

	if (it == m_records.end())
		return nullptr;

	std::unique_ptr<Entity> entity = std::move(it->second.entity);

	// 摘除 actor，但不改实体的显隐状态：撤销时按原意图恢复。
	if (it->second.handle.has_value())
	{
		m_renderer.RemoveObject(*it->second.handle);
	}

	m_records.erase(it);

	return entity;
}

void Scene::InsertRecord(EntityId id, std::unique_ptr<Entity> entity)
{
	if (entity == nullptr)
		return;

	EntityRecord record;
	record.entity = std::move(entity);
	if (record.entity->IsVisible())
	{
		record.handle = m_renderer.AddShape(record.entity->GetShape());
	}

	TakeRecord(id);
	m_records.emplace(id, std::move(record));
}

bool Scene::HasHover() const
{
	for (const auto& record : m_records)
	{
		if (!record.second.hovered.empty())
			return true;
	}

	return false;
}

bool Scene::HasSelection() const
{
	for (const auto& record : m_records)
	{
		if (!record.second.selected.empty())
			return true;
	}

	return false;
}

std::optional<Scene::PickResult> Scene::PickRecord(double displayX, double displayY)
{
	// 未开启选择模式时左键不产生任何效果
	const std::optional<Render::PickMode> pickMode = ToPickMode(m_selectionMode);
	if (!pickMode.has_value())
		return std::nullopt;

	// 第一级：坐标 → 渲染目标。渲染器内部完成拾取。
	const std::optional<Render::RenderTarget> picked = m_renderer.Pick(displayX, displayY, *pickMode);
	if (!picked.has_value())
		return std::nullopt;

	// 第二级：渲染句柄 → 实体记录。线性扫实体记录，比对挂载句柄。
	// 隐藏的实体没有句柄，天然不会被命中。
	for (auto& entry : m_records)
	{
		EntityRecord& record = entry.second;
		if (record.handle.has_value() && *record.handle == picked->handle)
			return PickResult{ &record, picked->subShape };
	}

	return std::nullopt;
}

CADPRACTICE_CORE_NAMESPACE_END
