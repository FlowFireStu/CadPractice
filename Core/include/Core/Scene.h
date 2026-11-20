/*********************************************************************
 * @file Scene.h
 * @brief 业务场景，持有业务实体并驱动渲染，但不认识渲染引擎
 *
 * 场景是业务实体的权威持有者：形状由本对象按值保存，其生命周期与
 * 场景一致，不依赖渲染侧是否持有它。这条保证是后续多几何、文件读写、
 * 拾取与撤销栈的前提。
 *********************************************************************/
#pragma once

#include <cstddef>
#include <memory>

#include "Core/CoreModule.h"
#include "Core/EntityId.h"

namespace Render
{
class Renderer;
}

CADPRACTICE_CORE_NAMESPACE_BEGIN

/** @brief 场景，持有业务实体并驱动渲染 */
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
	 * @brief 造一个默认尺寸与位置的长方体，加入场景并交给渲染器
	 *
	 * 尺寸与摆放规则由业务层决定，调用方只表达"要一个长方体"，
	 * 不需要也不应该知道几何参数。
	 *
	 * @return 新建实体的标识，由场景铸造，单调递增、永不复用
	 */
	EntityId AddDefaultBox();

	/**
	 * @brief 从场景移除业务实体
	 * @param id 实体标识
	 * @return 标识存在并已移除为 true；标识无效为 false
	 */
	bool RemoveEntity(EntityId id);

	/** @brief 移除本场景登记的全部业务实体 */
	void ClearEntities();

	/**
	 * @brief 取业务实体数量
	 * @return 当前持有的实体个数
	 */
	std::size_t GetEntityCount() const;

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
