/*********************************************************************
 * @file Scene.h
 * @brief 业务场景：持有业务实体、驱动渲染、通知状态变化
 *********************************************************************/
#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "Core/CoreModule.h"
#include "Core/EntityId.h"
#include "Core/EntitySummary.h"
#include "Core/SelectionMode.h"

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

/** @brief 业务场景：持有业务实体、驱动渲染、通知状态变化 */
class CADPRACTICE_CORE_API Scene
{
public:
	/**
	 * @brief 构造场景
	 * @param renderer 渲染器，场景只使用不拥有
	 * @param appSignals 业务信号，场景只使用不拥有
	 */
	Scene(Render::Renderer& renderer, AppSignals& appSignals);
	~Scene();

	Scene(const Scene&) = delete;
	Scene& operator=(const Scene&) = delete;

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
	 * @brief 按指定标识替换实体并挂载渲染
	 * @param id 原标识，已存在时先移除原有实体
	 * @param entity 实体，所有权转移给场景
	 * @return 被替换下来的旧实体；该标识原本不存在时为空
	 */
	std::unique_ptr<Entity> ReplaceEntity(EntityId id, std::unique_ptr<Entity> entity);

	/**
	 * @brief 批量替换实体并挂载渲染，只通知一次实体集合变化
	 * @param entities 标识与实体的配对，所有权转移给场景；空指针条目跳过
	 * @return 被替换下来的旧实体，按标识升序；原本不存在的标识不进入返回值
	 */
	std::map<EntityId, std::unique_ptr<Entity>> ReplaceEntities(std::map<EntityId, std::unique_ptr<Entity>> entities);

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

	/**
	 * @brief 按标识取实体
	 * @param id 实体标识
	 * @return 实体指针；标识不存在时为空。不得缓存，实体被移除或替换后即失效
	 */
	const Entity* GetEntity(EntityId id) const;

	/** @brief 取全部实体标识，按升序 */
	std::vector<EntityId> GetEntityIds() const;

	/** @brief 取当前实体数量 */
	std::size_t GetEntityCount() const;

	/**
	 * @brief 设置选择模式
	 * @param mode 选择模式，None 表示不响应选择
	 */
	void SetSelectionMode(SelectionMode mode);

	/** @brief 取当前选择模式 */
	SelectionMode GetSelectionMode() const;

	/**
	 * @brief 按屏幕坐标更新悬停目标
	 *
	 * 坐标为 display 坐标，原点在渲染视图左下角。
	 *
	 * @param displayX 显示坐标横轴，单位像素
	 * @param displayY 显示坐标纵轴，单位像素
	 */
	void HoverAt(double displayX, double displayY);

	/** @brief 清除悬停目标 */
	void ClearHover();

	/**
	 * @brief 按屏幕坐标选中实体，累加到已有选中项
	 *
	 * 坐标为 display 坐标，原点在渲染视图左下角
	 *
	 * @param displayX 显示坐标横轴，单位像素
	 * @param displayY 显示坐标纵轴，单位像素
	 */
	void SelectAt(double displayX, double displayY);

	/** @brief 清除选择 */
	void ClearSelection();

	/**
	 * @brief 取当前以整个实体为目标选中的实体标识，未选中为空
	 *
	 * 只选中了子形状的实体不计入；独立点/线/面被拾中时命中的就是它自身，属于整个实体。
	 */
	std::vector<EntityId> GetSelectedEntityIds() const;

	/**
	 * @brief 取当前以整个实体为目标选中的实体摘要，未选中为空
	 *
	 * 只选中了子形状的实体不计入；独立点/线/面被拾中时命中的就是它自身，属于整个实体。
	 * 与 GetSelectedEntityIds 是同一集合，附带类型名。
	 */
	std::vector<EntitySummary> GetSelectedEntitySummaries() const;

	/** @brief 让相机适配当前全部可见实体 */
	void FitView();

private:
	class Impl;
	std::unique_ptr<Impl> m_impl;
};

CADPRACTICE_CORE_NAMESPACE_END
