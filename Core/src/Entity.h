/*********************************************************************
 * @file Entity.h
 * @brief 场景内的业务实体：几何形状与它的渲染挂载状态
 *
 * 本类不含实体标识。标识是容器（Scene）的键，由容器负责分配与保存；
 * 实体自身不知道自己的身份，因此不存在"标识与键不一致"的可能。
 *
 * 形状与句柄放在同一个对象里，因此两者不可能不同步：挂载与卸载都是
 * 本类的方法，状态变化集中在一处。
 *
 * 本类不可拷贝、不可移动：它只经由 std::unique_ptr 持有，地址恒定，
 * 因此"被移动后的对象"这一类状态不存在。拷贝也不允许——两个对象同时
 * 声称挂着同一个渲染句柄，销毁时会重复摘除。
 *********************************************************************/
#pragma once

#include <optional>

#include "Core/CoreModule.h"
#include "Geometry/Shape.h"
#include "Render/RenderHandle.h"

namespace Render
{
class Renderer;
}

CADPRACTICE_CORE_NAMESPACE_BEGIN

/** @brief 场景内的业务实体 */
class Entity
{
public:
	/**
	 * @brief 构造实体，初始处于未挂载状态
	 * @param shape 几何形状，按值持有
	 */
	explicit Entity(Geometry::Shape shape);
	~Entity() = default;

	Entity(const Entity&) = delete;
	Entity& operator=(const Entity&) = delete;
	Entity(Entity&&) = delete;
	Entity& operator=(Entity&&) = delete;

	/**
	 * @brief 取几何形状
	 * @return 形状引用，寿命与本对象一致
	 */
	const Geometry::Shape& GetShape() const;

	/**
	 * @brief 挂载到渲染器；已挂载则先摘除再重新挂载
	 * @param renderer 渲染器，本对象只使用不拥有
	 */
	void AttachToRenderer(Render::Renderer& renderer);

	/**
	 * @brief 从渲染器摘除；未挂载时什么也不做
	 * @param renderer 渲染器，本对象只使用不拥有
	 */
	void DetachFromRenderer(Render::Renderer& renderer);

	/**
	 * @brief 是否处于挂载状态
	 * @return 已挂载为 true
	 */
	bool IsAttachedToRenderer() const;

private:
	Geometry::Shape shape;
	std::optional<Render::RenderHandle> handle;
};

CADPRACTICE_CORE_NAMESPACE_END
