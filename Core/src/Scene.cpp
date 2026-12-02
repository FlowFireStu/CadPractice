#include "Core/Scene.h"

#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "Core/AppSignals.h"
#include "Entity.h"
#include "Geometry/Shape.h"
#include "Render/Renderer.h"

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
}

class Scene::Impl
{
public:
	Impl(Render::Renderer& renderer, AppSignals& appSignals);

	/**
	 * @brief 把选中项映射成渲染句柄，交给渲染器一次设完高亮
	 *
	 * 选中态与高亮由一次调用同步，不存在"选中了但没高亮"的中间态。
	 */
	void ApplyHighlight();

	/** @brief 摘除一条记录并释放渲染挂载，不改信号 */
	std::unique_ptr<Entity> TakeRecord(EntityId id);

	/** @brief 登记一条记录并挂载渲染，不改信号 */
	void InsertRecord(EntityId id, std::unique_ptr<Entity> entity);

	/** @brief 是否有选中项 */
	bool HasSelection() const;

	/**
	 * @brief 实体记录：业务状态与它在渲染器里的挂载、选中态绑成一条
	 *
	 * 三者放在同一结构里，结构上不可能不同步。Entity 只管业务状态，
	 * handle 与 selected 由 Scene 维护——这是状态到表现的唯一转换点。
	 */
	struct EntityRecord
	{
		std::unique_ptr<Entity> entity;
		std::optional<Render::RenderHandle> handle;  //!< 有值 = 当前已挂载
		bool selected = false;                       //!< 瞬时交互态，不随命令转移
	};

	Render::Renderer& renderer;
	AppSignals& appSignals;

	/** @brief 实体记录表 */
	std::map<EntityId, EntityRecord> records;

	EntityId nextId = 1;

	/** @brief 只增不减，删除实体后不回退 */
	std::uint64_t nextPlacementOrdinal = 0;

	/** @brief 声明在 records 之后，因此析构时命令先于实体表销毁 */
	CommandStack commandStack;
};

Scene::Impl::Impl(Render::Renderer& renderer, AppSignals& appSignals)
	: renderer(renderer)
	, appSignals(appSignals)
	, commandStack(appSignals)
{
}

void Scene::Impl::ApplyHighlight()
{
	std::vector<Render::RenderHandle> handles;

	for (const auto& entry : records)
	{
		if (entry.second.selected && entry.second.handle.has_value())
		{
			handles.push_back(*entry.second.handle);
		}
	}

	renderer.SetHighlighted(handles);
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

bool Scene::Impl::HasSelection() const
{
	for (const auto& record : records)
	{
		if (record.second.selected)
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

CommandStack& Scene::GetCommandStack()
{
	return m_impl->commandStack;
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

void Scene::ReplaceEntity(EntityId id, std::unique_ptr<Entity> entity)
{
	if (entity == nullptr)
		return;

	const auto it = m_impl->records.find(id);
	const bool wasSelected = it != m_impl->records.end() && it->second.selected;

	m_impl->InsertRecord(id, std::move(entity));
	m_impl->appSignals.entitiesChanged.Emit();

	// 记录被替换后选中态归零：原记录若被选中，选中集合确实少了一项
	if (wasSelected)
	{
		m_impl->appSignals.selectionChanged.Emit();
	}
}

void Scene::ReplaceEntities(std::map<EntityId, std::unique_ptr<Entity>> entities)
{
	if (entities.empty())
		return;

	bool inserted = false;
	bool replacedSelected = false;

	for (auto& entry : entities)
	{
		if (entry.second == nullptr)
			continue;

		const auto it = m_impl->records.find(entry.first);
		replacedSelected = replacedSelected || (it != m_impl->records.end() && it->second.selected);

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
}

std::unique_ptr<Entity> Scene::TakeEntity(EntityId id)
{
	const auto it = m_impl->records.find(id);

	if (it == m_impl->records.end())
		return nullptr;

	const bool wasSelected = it->second.selected;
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

		removedSelected = removedSelected || it->second.selected;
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

void Scene::SelectAt(double displayX, double displayY)
{
	// 第一级：坐标 → 渲染句柄。渲染器内部线性扫自己的 actor 表。
	const std::optional<Render::RenderHandle> handle = m_impl->renderer.Pick(displayX, displayY);

	if (!handle.has_value())
		return;

	// 第二级：渲染句柄 → 实体标识。线性扫实体记录，比对挂载句柄。
	// 隐藏的实体没有句柄，天然不会被命中。
	bool changed = false;
	for (auto& record : m_impl->records)
	{
		if (record.second.handle.has_value() && *record.second.handle == *handle)
		{
			changed = !record.second.selected;
			record.second.selected = true;
			break;
		}
	}

	if (!changed)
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
		record.second.selected = false;
	}

	m_impl->ApplyHighlight();
	m_impl->appSignals.selectionChanged.Emit();
}

std::vector<EntityId> Scene::GetSelectedEntityIds() const
{
	std::vector<EntityId> ids;

	for (const auto& record : m_impl->records)
	{
		if (record.second.selected)
		{
			ids.push_back(record.first);
		}
	}

	return ids;
}

std::vector<EntitySummary> Scene::GetSelectedEntities() const
{
	std::vector<EntitySummary> summaries;

	for (const auto& record : m_impl->records)
	{
		if (!record.second.selected)
			continue;

		EntitySummary summary;
		summary.id = record.first;
		summary.typeName = TypeNameOf(record.second.entity->GetShape().GetType());
		summaries.push_back(std::move(summary));
	}

	return summaries;
}

std::uint64_t Scene::AcquirePlacementOrdinal()
{
	return m_impl->nextPlacementOrdinal++;
}

void Scene::FitView()
{
	m_impl->renderer.ResetCamera();
}

CADPRACTICE_CORE_NAMESPACE_END
