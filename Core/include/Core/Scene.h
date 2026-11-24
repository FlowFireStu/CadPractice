/*********************************************************************
 * @file Scene.h
 * @brief 业务场景：持有业务实体、驱动渲染、管理操作历史
 *
 * 场景是业务实体的权威持有者。实体按 std::unique_ptr 持有，因此实体
 * 在场景与命令之间转移时只转移指针，不移动实体本身。
 *
 * 场景不认识任何引擎类型：形状以 Geometry::Shape 表达，渲染经
 * Render::Renderer 的公共接口完成。公共头里没有第三方类型，连前置
 * 声明都没有。
 *
 * 实体标识由场景铸造，新实体单调递增分配、永不复用旧标识；撤销回填
 * 复用被移除实体的原标识。因为 nextId 只增不减，回填的标识恒小于
 * nextId，新实体在结构上不可能撞上历史标识。
 *********************************************************************/
#pragma once

#include <cstddef>
#include <memory>
#include <vector>

#include "Core/CommandStack.h"
#include "Core/CoreModule.h"
#include "Core/EntityId.h"

namespace Render
{
class Renderer;
}

CADPRACTICE_CORE_NAMESPACE_BEGIN

class Entity;

/** @brief 业务场景 */
class CADPRACTICE_CORE_API Scene
{
public:
	/**
	 * @brief 构造场景
	 * @param renderer 由上层装配好的渲染器，场景只使用不拥有
	 */
	explicit Scene(Render::Renderer& renderer);
	~Scene();

	Scene(const Scene&) = delete;
	Scene& operator=(const Scene&) = delete;

	/**
	 * @brief 取本场景的命令栈
	 *
	 * 命令栈的生命周期与本场景一致：场景析构时历史记录一并销毁。
	 *
	 * @return 命令栈引用，寿命与本对象一致
	 */
	CommandStack& GetCommandStack();

	/**
	 * @brief 把实体加入场景并挂载渲染
	 *
	 * 标识由场景铸造。加入后实体处于挂载状态。
	 *
	 * @param entity 实体，所有权转移给场景
	 * @return 新实体的标识
	 */
	EntityId AddEntity(std::unique_ptr<Entity> entity);

	/**
	 * @brief 按指定标识放回实体并挂载渲染
	 *
	 * 用于撤销回填：标识保持不变，因此外部对它的引用继续有效。
	 * 标识已存在时先移除原有实体。
	 *
	 * @param id 实体标识，应为被移除过的原标识
	 * @param entity 实体，所有权转移给场景
	 */
	void ReplaceEntity(EntityId id, std::unique_ptr<Entity> entity);

	/**
	 * @brief 从场景取出实体并摘除渲染
	 * @param id 实体标识
	 * @return 实体，所有权交给调用方；标识不存在时为空指针
	 */
	std::unique_ptr<Entity> TakeEntity(EntityId id);

	/**
	 * @brief 取当前全部实体标识
	 * @return 标识列表，按标识升序
	 */
	std::vector<EntityId> GetEntityIds() const;

	/**
	 * @brief 取业务实体数量
	 * @return 当前持有的实体个数
	 */
	std::size_t GetCount() const;

	/**
	 * @brief 让相机适配当前全部可见实体
	 *
	 * 视图取景是"场景内容变了之后该做什么"的业务决策，因此由场景承担，
	 * 窗口层不必为此直接操作渲染器。
	 */
	void FitView();

private:
	class Impl;
	std::unique_ptr<Impl> pImpl;
};

CADPRACTICE_CORE_NAMESPACE_END
