/*********************************************************************
 * @file Scene.h
 * @brief 业务场景，持有业务对象并驱动渲染，但不认识渲染引擎
 *
 * 场景是业务对象的权威持有者：形状由本对象按值保存，其生命周期与
 * 场景一致，不依赖渲染侧是否持有它。这条保证是后续多几何、文件读写、
 * 拾取与撤销栈的前提。
 *********************************************************************/
#pragma once

#include <cstddef>
#include <memory>

#include "Core/CoreModule.h"
#include "Core/ItemId.h"

namespace Render
{
class Renderer;
}

CADPRACTICE_CORE_NAMESPACE_BEGIN

/** @brief 场景，持有业务对象并驱动渲染 */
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
	 * @brief 造一个以原点为角点的长方体，加入场景并交给渲染器
	 * @param sizeX X 方向尺寸
	 * @param sizeY Y 方向尺寸
	 * @param sizeZ Z 方向尺寸
	 * @return 新建业务对象的标识
	 */
	ItemId AddBox(double sizeX, double sizeY, double sizeZ);

	/**
	 * @brief 从场景移除业务对象
	 * @param id 业务对象标识
	 * @return 标识存在并已移除为 true；标识无效为 false
	 */
	bool RemoveItem(ItemId id);

	/** @brief 移除全部业务对象 */
	void ClearItems();

	/**
	 * @brief 取业务对象数量
	 * @return 当前持有的业务对象个数
	 */
	std::size_t GetItemCount() const;

	/**
	 * @brief 判断业务对象是否存在
	 * @param id 业务对象标识
	 * @return 存在为 true
	 */
	bool ContainsItem(ItemId id) const;

private:
	class Impl;
	std::unique_ptr<Impl> pImpl;
};

CADPRACTICE_CORE_NAMESPACE_END
