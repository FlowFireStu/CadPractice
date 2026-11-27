#include "Core/Scene.h"

#include <map>
#include <optional>
#include <utility>

#include "Entity.h"
#include "Render/Renderer.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

class Scene::Impl
{
public:
	explicit Impl(Render::Renderer& renderer);

	/**
	 * @brief 把选中项映射成渲染句柄，交给渲染器一次设完高亮
	 *
	 * 选中态与高亮由一次调用同步，不存在"选中了但没高亮"的中间态。
	 */
	void ApplyHighlight();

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

	/** @brief 实体记录表 */
	std::map<EntityId, EntityRecord> records;

	EntityId nextId = 1;

	/** @brief 只增不减，删除实体后不回退 */
	std::uint64_t nextPlacementOrdinal = 0;

	/** @brief 声明在 records 之后，因此析构时命令先于实体表销毁 */
	CommandStack commandStack;
};

Scene::Impl::Impl(Render::Renderer& renderer)
	: renderer(renderer)
{
}

void Scene::Impl::ApplyHighlight()
{
	std::vector<Render::RenderHandle> handles;

	for (const auto& entry : records)
	{
		if (entry.second.selected && entry.second.handle.has_value())
			handles.push_back(*entry.second.handle);
	}

	renderer.SetHighlighted(handles);
}

Scene::Scene(Render::Renderer& renderer)
	: m_impl(std::make_unique<Impl>(renderer))
{
}

Scene::~Scene()
{
	// 场景析构时先把自己的渲染对象全部摘除，渲染器引用此刻必然有效。
	for (auto& record : m_impl->records)
	{
		if (record.second.handle.has_value())
			m_impl->renderer.RemoveObject(*record.second.handle);
	}
}

CommandStack& Scene::GetCommandStack()
{
	return m_impl->commandStack;
}

EntityId Scene::AddShape(const Geometry::Shape& shape)
{
	const EntityId id = m_impl->nextId++;

	Impl::EntityRecord record;
	record.entity = std::make_unique<Entity>(shape);
	record.handle = m_impl->renderer.AddShape(shape);
	m_impl->records.emplace(id, std::move(record));

	return id;
}

void Scene::ReplaceEntity(EntityId id, std::unique_ptr<Entity> entity)
{
	if (entity == nullptr)
		return;

	Impl::EntityRecord record;
	record.entity = std::move(entity);
	if (record.entity->IsVisible())
	{
		record.handle = m_impl->renderer.AddShape(record.entity->GetShape());
	}

	TakeEntity(id);
	m_impl->records.emplace(id, std::move(record));
}

std::unique_ptr<Entity> Scene::TakeEntity(EntityId id)
{
	const auto it = m_impl->records.find(id);

	if (it == m_impl->records.end())
		return nullptr;

	std::unique_ptr<Entity> entity = std::move(it->second.entity);

	// 摘除 actor，但不改实体的显隐状态：撤销时按原意图恢复。
	if (it->second.handle.has_value())
	{
		m_impl->renderer.RemoveObject(*it->second.handle);
	}

	m_impl->records.erase(it);

	return entity;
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
	// 先全部取消选中，当前为单选；结构为多选留位，将来改为按修饰键累加
	for (auto& record : m_impl->records)
	{
		record.second.selected = false;
	}

	// 第一级：坐标 → 渲染句柄。渲染器内部线性扫自己的 actor 表。
	const std::optional<Render::RenderHandle> handle = m_impl->renderer.Pick(displayX, displayY);

	// 第二级：渲染句柄 → 实体标识。线性扫实体记录，比对挂载句柄。
	// 隐藏的实体没有句柄，天然不会被命中。
	if (handle.has_value())
	{
		for (auto& record : m_impl->records)
		{
			if (record.second.handle.has_value() && *record.second.handle == *handle)
			{
				record.second.selected = true;
				break;
			}
		}
	}

	m_impl->ApplyHighlight();
}

void Scene::ClearSelection()
{
	for (auto& record : m_impl->records)
	{
		record.second.selected = false;
	}

	m_impl->ApplyHighlight();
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

std::uint64_t Scene::AcquirePlacementOrdinal()
{
	return m_impl->nextPlacementOrdinal++;
}

void Scene::FitView()
{
	m_impl->renderer.ResetCamera();
}

CADPRACTICE_CORE_NAMESPACE_END
