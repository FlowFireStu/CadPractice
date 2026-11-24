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

	/**
	 * @brief 实体表
	 *
	 * 键是唯一真相，实体自身不含标识。实体经 unique_ptr 持有，因此
	 * 在场景与命令之间转移时不移动实体本身，地址恒定。
	 *
	 * 即便如此仍不要在场景里缓存 Entity 指针：TakeEntity 会让它被
	 * 销毁，缓存照样悬空。"按标识查"仍是唯一访问方式。
	 */
	std::map<EntityId, std::unique_ptr<Entity>> entities;

	EntityId nextId = 1;

	/**
	 * @brief 命令栈
	 *
	 * 声明在 entities 之后，因此析构时命令先于实体表销毁。
	 * 由此产生一条约束：命令的析构不得访问场景。
	 */
	CommandStack commandStack;
};

Scene::Impl::Impl(Render::Renderer& renderer)
	: renderer(renderer)
{
}

Scene::Scene(Render::Renderer& renderer)
	: pImpl(std::make_unique<Impl>(renderer))
{
}

Scene::~Scene() = default;

CommandStack& Scene::GetCommandStack()
{
	return pImpl->commandStack;
}

EntityId Scene::AddEntity(std::unique_ptr<Entity> entity)
{
	const EntityId id = pImpl->nextId++;

	entity->AttachToRenderer(pImpl->renderer);
	pImpl->entities.emplace(id, std::move(entity));

	return id;
}

void Scene::ReplaceEntity(EntityId id, std::unique_ptr<Entity> entity)
{
	if (entity == nullptr)
		return;

	// 先挂载再入表：此时 entity 还在手里，不必为取回指针再查一次容器。
	entity->AttachToRenderer(pImpl->renderer);

	const auto it = pImpl->entities.find(id);

	if (it != pImpl->entities.end())
	{
		it->second->DetachFromRenderer(pImpl->renderer);
		it->second = std::move(entity);
	}
	else
	{
		pImpl->entities.emplace(id, std::move(entity));
	}
}

std::unique_ptr<Entity> Scene::TakeEntity(EntityId id)
{
	const auto it = pImpl->entities.find(id);

	if (it == pImpl->entities.end())
		return nullptr;

	std::unique_ptr<Entity> entity = std::move(it->second);
	entity->DetachFromRenderer(pImpl->renderer);

	pImpl->entities.erase(it);

	return entity;
}

std::vector<EntityId> Scene::GetEntityIds() const
{
	std::vector<EntityId> ids;
	ids.reserve(pImpl->entities.size());

	for (const auto& entry : pImpl->entities)
	{
		ids.push_back(entry.first);
	}

	return ids;
}

std::size_t Scene::GetCount() const
{
	return pImpl->entities.size();
}

void Scene::FitView()
{
	pImpl->renderer.ResetCamera();
}

CADPRACTICE_CORE_NAMESPACE_END
