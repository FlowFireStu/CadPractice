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
	 * @brief 实体记录：业务状态与它在渲染器里的挂载绑成一条
	 *
	 * 两者放在同一结构里，结构上不可能不同步。Entity 只管业务状态，
	 * handle 由 Scene 维护——这是状态到表现的唯一转换点。
	 */
	struct EntityRecord
	{
		std::unique_ptr<Entity> entity;
		std::optional<Render::RenderHandle> handle;  //!< 有值 = 当前已挂载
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
		m_impl->renderer.RemoveObject(*it->second.handle);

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

std::uint64_t Scene::AcquirePlacementOrdinal()
{
	return m_impl->nextPlacementOrdinal++;
}

void Scene::FitView()
{
	m_impl->renderer.ResetCamera();
}

CADPRACTICE_CORE_NAMESPACE_END
