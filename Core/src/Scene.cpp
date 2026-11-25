#include "Core/Scene.h"

#include <map>
#include <utility>

#include "Entity.h"
#include "Render/Renderer.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

class Scene::Impl
{
public:
	explicit Impl(Render::Renderer& renderer);

	Render::Renderer& renderer;

	/** @brief 实体表，键是标识的唯一真相 */
	std::map<EntityId, std::unique_ptr<Entity>> entities;

	EntityId nextId = 1;

	/** @brief 只增不减，删除实体后不回退 */
	std::uint64_t nextPlacementOrdinal = 0;

	/** @brief 声明在 entities 之后，因此析构时命令先于实体表销毁 */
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

Scene::~Scene() = default;

CommandStack& Scene::GetCommandStack()
{
	return m_impl->commandStack;
}

EntityId Scene::AddEntity(std::unique_ptr<Entity> entity)
{
	const EntityId id = m_impl->nextId++;

	entity->AttachToRenderer(m_impl->renderer);
	m_impl->entities.emplace(id, std::move(entity));

	return id;
}

void Scene::ReplaceEntity(EntityId id, std::unique_ptr<Entity> entity)
{
	if (entity == nullptr)
		return;

	// 先挂载再入表，此时 entity 还在手里
	entity->AttachToRenderer(m_impl->renderer);

	const auto it = m_impl->entities.find(id);

	if (it != m_impl->entities.end())
	{
		it->second->DetachFromRenderer(m_impl->renderer);
		it->second = std::move(entity);
	}
	else
	{
		m_impl->entities.emplace(id, std::move(entity));
	}
}

std::unique_ptr<Entity> Scene::TakeEntity(EntityId id)
{
	const auto it = m_impl->entities.find(id);

	if (it == m_impl->entities.end())
		return nullptr;

	std::unique_ptr<Entity> entity = std::move(it->second);
	entity->DetachFromRenderer(m_impl->renderer);

	m_impl->entities.erase(it);

	return entity;
}

std::vector<EntityId> Scene::GetEntityIds() const
{
	std::vector<EntityId> ids;
	ids.reserve(m_impl->entities.size());

	for (const auto& entry : m_impl->entities)
	{
		ids.push_back(entry.first);
	}

	return ids;
}

std::size_t Scene::GetCount() const
{
	return m_impl->entities.size();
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
