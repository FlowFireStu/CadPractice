/*********************************************************************
 * @file Scene.h
 * @brief 业务场景：持有业务实体、驱动渲染、管理操作历史
 *********************************************************************/
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

#include "Core/CommandStack.h"
#include "Core/CoreModule.h"
#include "Core/EntityId.h"

namespace Geometry
{
class Shape;
}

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
	 * @param renderer 渲染器，场景只使用不拥有
	 */
	explicit Scene(Render::Renderer& renderer);
	~Scene();

	Scene(const Scene&) = delete;
	Scene& operator=(const Scene&) = delete;

	/** @brief 取命令栈，寿命与本场景一致 */
	CommandStack& GetCommandStack();

	/**
	 * @brief 加入形状并挂载渲染
	 * @param shape 几何形状，由场景包装成实体并持有
	 * @return 由场景铸造的新标识
	 */
	EntityId AddShape(const Geometry::Shape& shape);

	/**
	 * @brief 按指定标识放回实体并挂载渲染，用于撤销回填
	 * @param id 原标识，已存在时先移除原有实体
	 * @param entity 实体，所有权转移给场景
	 */
	void ReplaceEntity(EntityId id, std::unique_ptr<Entity> entity);

	/**
	 * @brief 取出实体并摘除渲染
	 * @param id 实体标识
	 * @return 实体；标识不存在时为空
	 */
	std::unique_ptr<Entity> TakeEntity(EntityId id);

	/** @brief 取全部实体标识，按升序 */
	std::vector<EntityId> GetEntityIds() const;

	/** @brief 取当前实体数量 */
	std::size_t GetEntityCount() const;

	/**
	 * @brief 按屏幕坐标选中实体，未命中则清除选择
	 *
	 * 坐标为 display 坐标，原点在渲染视图左下角。
	 * 选中态是瞬时交互状态，不进撤销历史。
	 *
	 * @param displayX 显示坐标横轴，单位像素
	 * @param displayY 显示坐标纵轴，单位像素
	 */
	void SelectAt(double displayX, double displayY);

	/** @brief 清除选择 */
	void ClearSelection();

	/** @brief 取当前选中的实体标识，未选中为空 */
	std::vector<EntityId> GetSelectedEntityIds() const;

	/**
	 * @brief 铸造一个放置序号，供业务层推算新实体的摆放位置
	 *
	 * 单调递增、永不复用。与实体标识用途不同：标识表达身份，序号只用于摆放。
	 *
	 * @return 本次分配到的序号，从 0 开始
	 */
	std::uint64_t AcquirePlacementOrdinal();

	/** @brief 让相机适配当前全部可见实体 */
	void FitView();

private:
	class Impl;
	std::unique_ptr<Impl> m_impl;
};

CADPRACTICE_CORE_NAMESPACE_END
