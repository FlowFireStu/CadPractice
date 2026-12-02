/*********************************************************************
 * @file Scene.h
 * @brief 业务场景：持有业务实体、驱动渲染、管理操作历史
 *********************************************************************/
#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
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

class AppSignals;
class Entity;

/**
 * @brief 实体摘要，供上层组织显示文本
 *
 * 只含业务词汇，不含几何或渲染类型：上层不需要认识引擎也能描述一个实体。
 */
struct EntitySummary
{
	EntityId id = 0;
	std::string typeName;  //!< 图元类型名，由形状的拓扑类型映射而来
};

/** @brief 业务场景 */
class CADPRACTICE_CORE_API Scene
{
public:
	/**
	 * @brief 构造场景
	 * @param renderer 渲染器，场景只使用不拥有
	 * @param appSignals 业务信号，场景只使用不拥有，寿命由组装根保证
	 */
	Scene(Render::Renderer& renderer, AppSignals& appSignals);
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
	 * @brief 批量加入形状并挂载渲染
	 * @param shapes 几何形状列表
	 * @return 新标识，与入参同序，调用方按位置即可回溯每个形状的去向
	 */
	std::vector<EntityId> AddShapes(const std::vector<Geometry::Shape>& shapes);

	/**
	 * @brief 按指定标识放回实体并挂载渲染，用于撤销回填
	 * @param id 原标识，已存在时先移除原有实体
	 * @param entity 实体，所有权转移给场景
	 */
	void ReplaceEntity(EntityId id, std::unique_ptr<Entity> entity);

	/**
	 * @brief 批量放回实体并挂载渲染，只通知一次实体集合变化，用于批量撤销
	 * @param entities 标识与实体的配对，所有权转移给场景
	 */
	void ReplaceEntities(std::map<EntityId, std::unique_ptr<Entity>> entities);

	/**
	 * @brief 取出实体并摘除渲染
	 * @param id 实体标识
	 * @return 实体；标识不存在时为空
	 */
	std::unique_ptr<Entity> TakeEntity(EntityId id);

	/**
	 * @brief 批量取出实体并摘除渲染，只通知一次实体集合变化
	 * @param ids 实体标识，顺序无关；不存在的与重复的均忽略
	 * @return 标识与实体的配对，按标识升序
	 */
	std::map<EntityId, std::unique_ptr<Entity>> TakeEntities(const std::vector<EntityId>& ids);

	/** @brief 取全部实体标识，按升序 */
	std::vector<EntityId> GetEntityIds() const;

	/** @brief 取当前实体数量 */
	std::size_t GetEntityCount() const;

	/**
	 * @brief 按屏幕坐标选中实体，累加到已有选中项
	 *
	 * 坐标为 display 坐标，原点在渲染视图左下角。
	 * 未命中任何实体时不清除已有选中——清除选中由 ClearSelection 负责。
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
	 * @brief 取当前选中实体的摘要，未选中为空
	 *
	 * 与 GetSelectedEntityIds 同源，供上层拼装状态栏文本，避免上层为此接触几何类型。
	 */
	std::vector<EntitySummary> GetSelectedEntities() const;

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
