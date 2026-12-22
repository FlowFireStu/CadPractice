#include "Core/Scene.h"

#include <map>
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
	/** @brief 实体内的选中目标：空 = 整个实体，有值 = 该实体上的子形状 */
	using SelectionTarget = std::optional<Render::SubShapeId>;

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
		case Geometry::ShapeType::Compound:
			return "复合体";
		case Geometry::ShapeType::CompSolid:
			return "复合实体";
		case Geometry::ShapeType::Solid:
			return "实体";
		case Geometry::ShapeType::Shell:
			return "壳";
		case Geometry::ShapeType::Face:
			return "面";
		case Geometry::ShapeType::Wire:
			return "线框";
		case Geometry::ShapeType::Edge:
			return "边";
		case Geometry::ShapeType::Vertex:
			return "顶点";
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
		case SelectionMode::Vertex:
			return Render::PickMode::Vertex;
		case SelectionMode::Edge:
			return Render::PickMode::Edge;
		case SelectionMode::Face:
			return Render::PickMode::Face;
		case SelectionMode::Solid:
			return Render::PickMode::Solid;
		case SelectionMode::None:
			break;
		}

		return std::nullopt;
	}
}

class Scene::Impl
{
public:
	Impl(Render::Renderer& renderer, AppSignals& appSignals);

	/**
	 * @brief 把选中项与悬停项映射成高亮档位，交给渲染器一次设完
	 *
	 * 选中态、悬停态与高亮由一次调用同步，不存在"选中了但没高亮"的中间态。
	 */
	void ApplyHighlight();

	/** @brief 摘除一条记录并释放渲染挂载，不改信号 */
	std::unique_ptr<Entity> TakeRecord(EntityId id);

	/** @brief 登记一条记录并挂载渲染，不改信号 */
	void InsertRecord(EntityId id, std::unique_ptr<Entity> entity);

	/** @brief 是否有悬停目标 */
	bool HasHover() const;

	/** @brief 是否有选中项 */
	bool HasSelection() const;

	/**
	 * @brief 实体记录：业务状态与它在渲染器里的挂载、选中与悬停态绑成一条
	 *
	 * 四者放在同一结构里，结构上不可能不同步。Entity 只管业务状态，
	 * handle 与交互态由 Scene 维护——这是状态到表现的唯一转换点。
	 */
	struct EntityRecord
	{
		std::unique_ptr<Entity> entity;
		std::optional<Render::RenderHandle> handle;  //!< 有值 = 当前已挂载
		std::set<SelectionTarget> hovered;           //!< 瞬时交互态，至多一个元素
		std::set<SelectionTarget> selected;          //!< 瞬时交互态，不随命令转移
	};

	/** @brief 一次拾取的结果：命中的记录与命中的子形状 */
	struct PickResult
	{
		EntityRecord* record = nullptr;
		SelectionTarget subShape;
	};

	/**
	 * @brief 按当前选择模式拾取屏幕坐标下的渲染目标，并反查所属实体记录
	 * @param displayX 显示坐标横轴，单位像素
	 * @param displayY 显示坐标纵轴，单位像素
	 * @return 未开启选择、未命中或句柄未登记时为空
	 */
	std::optional<PickResult> PickRecord(double displayX, double displayY);

	Render::Renderer& renderer;
	AppSignals& appSignals;

	/** @brief 实体记录表 */
	std::map<EntityId, EntityRecord> records;
	EntityId nextId = 1;

	/** @brief 当前选择模式，None 表示不响应选择 */
	SelectionMode selectionMode = SelectionMode::None;
};

Scene::Impl::Impl(Render::Renderer& renderer, AppSignals& appSignals)
	: renderer(renderer)
	, appSignals(appSignals)
{
}

void Scene::Impl::ApplyHighlight()
{
	// 每个目标只出现一次；选中与悬停落在同一目标时保留选中的档位。
	std::map<Render::RenderTarget, Render::HighlightLevel> levels;

	for (const auto& entry : records)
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

	renderer.SetHighlighted(levels);
}

std::optional<Scene::Impl::PickResult> Scene::Impl::PickRecord(double displayX, double displayY)
{
	// 未开启选择模式时左键不产生任何效果
	const std::optional<Render::PickMode> pickMode = ToPickMode(selectionMode);
	if (!pickMode.has_value())
		return std::nullopt;

	// 第一级：坐标 → 渲染目标。渲染器内部完成拾取。
	const std::optional<Render::RenderTarget> picked = renderer.Pick(displayX, displayY, *pickMode);
	if (!picked.has_value())
		return std::nullopt;

	// 第二级：渲染句柄 → 实体记录。线性扫实体记录，比对挂载句柄。
	// 隐藏的实体没有句柄，天然不会被命中。
	for (auto& entry : records)
	{
		EntityRecord& record = entry.second;
		if (record.handle.has_value() && *record.handle == picked->handle)
			return PickResult{ &record, picked->subShape };
	}

	return std::nullopt;
}

std::unique_ptr<Entity> Scene::Impl::TakeRecord(EntityId id)
{
	const auto it = records.find(id);

	if (it == records.end())
		return nullptr;

	std::unique_ptr<Entity> entity = std::move(it->second.entity);

	// 摘除 actor，但不改实体的显隐状态：撤销时按原意图恢复。
	if (it->second.handle.has_value())
	{
		renderer.RemoveObject(*it->second.handle);
	}

	records.erase(it);

	return entity;
}

void Scene::Impl::InsertRecord(EntityId id, std::unique_ptr<Entity> entity)
{
	if (entity == nullptr)
		return;

	EntityRecord record;
	record.entity = std::move(entity);
	if (record.entity->IsVisible())
	{
		record.handle = renderer.AddShape(record.entity->GetShape());
	}

	TakeRecord(id);
	records.emplace(id, std::move(record));
}

bool Scene::Impl::HasHover() const
{
	for (const auto& record : records)
	{
		if (!record.second.hovered.empty())
			return true;
	}

	return false;
}

bool Scene::Impl::HasSelection() const
{
	for (const auto& record : records)
	{
		if (!record.second.selected.empty())
			return true;
	}

	return false;
}

Scene::Scene(Render::Renderer& renderer, AppSignals& appSignals)
	: m_impl(std::make_unique<Impl>(renderer, appSignals))
{
}

Scene::~Scene()
{
	// 场景析构时先把自己的渲染对象全部摘除，渲染器引用此刻必然有效。
	for (auto& record : m_impl->records)
	{
		if (record.second.handle.has_value())
		{
			m_impl->renderer.RemoveObject(*record.second.handle);
		}
	}
}

EntityId Scene::AddShape(const Geometry::Shape& shape)
{
	const EntityId id = m_impl->nextId++;

	m_impl->InsertRecord(id, std::make_unique<Entity>(shape));
	m_impl->appSignals.entitiesChanged.Emit();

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
		const EntityId id = m_impl->nextId++;
		m_impl->InsertRecord(id, std::make_unique<Entity>(shape));
		ids.push_back(id);
	}

	// 一次发完：逐个发会让订阅者看到 N 次中间状态
	m_impl->appSignals.entitiesChanged.Emit();

	return ids;
}

std::unique_ptr<Entity> Scene::ReplaceEntity(EntityId id, std::unique_ptr<Entity> entity)
{
	if (entity == nullptr)
		return nullptr;

	const auto it = m_impl->records.find(id);
	const bool wasSelected = it != m_impl->records.end() && !it->second.selected.empty();
	std::unique_ptr<Entity> replaced = m_impl->TakeRecord(id);

	m_impl->InsertRecord(id, std::move(entity));
	m_impl->appSignals.entitiesChanged.Emit();

	// 记录被替换后选中态归零：原记录若被选中，选中集合确实少了一项
	if (wasSelected)
	{
		m_impl->appSignals.selectionChanged.Emit();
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

		const auto it = m_impl->records.find(entry.first);
		if (it != m_impl->records.end())
		{
			replacedSelected = replacedSelected || !it->second.selected.empty();
			replaced.emplace(entry.first, m_impl->TakeRecord(entry.first));
		}

		m_impl->InsertRecord(entry.first, std::move(entry.second));
		inserted = true;
	}

	if (inserted)
	{
		m_impl->appSignals.entitiesChanged.Emit();
	}

	if (replacedSelected)
	{
		m_impl->appSignals.selectionChanged.Emit();
	}

	return replaced;
}

std::unique_ptr<Entity> Scene::TakeEntity(EntityId id)
{
	const auto it = m_impl->records.find(id);

	if (it == m_impl->records.end())
		return nullptr;

	const bool wasSelected = !it->second.selected.empty();
	std::unique_ptr<Entity> entity = m_impl->TakeRecord(id);

	m_impl->appSignals.entitiesChanged.Emit();

	if (wasSelected)
	{
		m_impl->appSignals.selectionChanged.Emit();
	}

	return entity;
}

std::map<EntityId, std::unique_ptr<Entity>> Scene::TakeEntities(const std::vector<EntityId>& ids)
{
	std::map<EntityId, std::unique_ptr<Entity>> entities;
	bool removedSelected = false;

	for (const EntityId id : ids)
	{
		const auto it = m_impl->records.find(id);

		if (it == m_impl->records.end())
			continue;

		removedSelected = removedSelected || !it->second.selected.empty();
		entities.emplace(id, m_impl->TakeRecord(id));
	}

	if (!entities.empty())
	{
		m_impl->appSignals.entitiesChanged.Emit();
	}

	if (removedSelected)
	{
		m_impl->appSignals.selectionChanged.Emit();
	}

	return entities;
}

const Entity* Scene::GetEntity(EntityId id) const
{
	const auto it = m_impl->records.find(id);

	if (it == m_impl->records.end())
		return nullptr;

	return it->second.entity.get();
}

std::vector<EntityId> Scene::GetEntityIds() const
{
	std::vector<EntityId> ids;
	ids.reserve(m_impl->records.size());

	for (const auto& record : m_impl->records)
	{
		ids.push_back(record.first);
	}

	return ids;
}

std::size_t Scene::GetEntityCount() const
{
	return m_impl->records.size();
}

void Scene::SetSelectionMode(SelectionMode mode)
{
	if (m_impl->selectionMode == mode)
		return;

	m_impl->selectionMode = mode;

	// 在四种选择粒度之间切换时保留已选中的目标，只清掉悬停预览；
	// 退出选择模式（None）仍清空选中，保持"退出即不选了"的既有语义。
	const bool hadHover = m_impl->HasHover();
	const bool hadSelection = mode == SelectionMode::None && m_impl->HasSelection();

	for (auto& record : m_impl->records)
	{
		record.second.hovered.clear();
		if (mode == SelectionMode::None)
		{
			record.second.selected.clear();
		}
	}

	m_impl->ApplyHighlight();

	m_impl->appSignals.selectionModeChanged.Emit();
	if (hadSelection)
	{
		m_impl->appSignals.selectionChanged.Emit();
	}
	if (hadHover)
	{
		m_impl->appSignals.hoverChanged.Emit();
	}
}

SelectionMode Scene::GetSelectionMode() const
{
	return m_impl->selectionMode;
}

void Scene::HoverAt(double displayX, double displayY)
{
	const std::optional<Impl::PickResult> picked = m_impl->PickRecord(displayX, displayY);
	if (!picked.has_value())
	{
		ClearHover();
		return;
	}

	bool changed = false;

	// 悬停只允许落在一个目标上，其余记录上残留的悬停一并清掉
	for (auto& entry : m_impl->records)
	{
		Impl::EntityRecord& record = entry.second;
		if (&record != picked->record && !record.hovered.empty())
		{
			record.hovered.clear();
			changed = true;
		}
	}

	Impl::EntityRecord& hoveredRecord = *picked->record;
	const bool same = hoveredRecord.hovered.count(picked->subShape) > 0;
	if (!same)
	{
		hoveredRecord.hovered.clear();
		hoveredRecord.hovered.insert(picked->subShape);
		changed = true;
	}

	if (!changed)
		return;

	m_impl->ApplyHighlight();
	m_impl->appSignals.hoverChanged.Emit();
}

void Scene::ClearHover()
{
	if (!m_impl->HasHover())
		return;

	for (auto& record : m_impl->records)
	{
		record.second.hovered.clear();
	}

	m_impl->ApplyHighlight();
	m_impl->appSignals.hoverChanged.Emit();
}

void Scene::SelectAt(double displayX, double displayY)
{
	const std::optional<Impl::PickResult> picked = m_impl->PickRecord(displayX, displayY);
	if (!picked.has_value())
		return;

	if (!picked->record->selected.insert(picked->subShape).second)
		return;

	m_impl->ApplyHighlight();
	m_impl->appSignals.selectionChanged.Emit();
}

void Scene::ClearSelection()
{
	if (!m_impl->HasSelection())
		return;

	for (auto& record : m_impl->records)
	{
		record.second.selected.clear();
	}

	m_impl->ApplyHighlight();
	m_impl->appSignals.selectionChanged.Emit();
}

std::vector<EntityId> Scene::GetSelectedEntityIds() const
{
	std::vector<EntityId> ids;

	for (const auto& record : m_impl->records)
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

	for (const auto& record : m_impl->records)
	{
		if (record.second.selected.count(std::nullopt) <= 0)
			continue;

		EntitySummary summary;
		summary.id = record.first;
		summary.typeName = TypeNameOf(record.second.entity->GetShape().GetType());
		summaries.push_back(std::move(summary));
	}

	return summaries;
}

void Scene::FitView()
{
	m_impl->renderer.ResetCamera();
}

CADPRACTICE_CORE_NAMESPACE_END
