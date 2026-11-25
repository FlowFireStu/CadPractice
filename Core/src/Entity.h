/*********************************************************************
 * @file Entity.h
 * @brief 场景内的业务实体：几何形状与渲染挂载状态
 *
 * 不含实体标识，标识是容器的键。不可拷贝、不可移动，只经 unique_ptr 持有。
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
	 * @brief 构造实体，初始未挂载
	 * @param shape 几何形状
	 */
	explicit Entity(Geometry::Shape shape);
	~Entity() = default;

	Entity(const Entity&) = delete;
	Entity& operator=(const Entity&) = delete;
	Entity(Entity&&) = delete;
	Entity& operator=(Entity&&) = delete;

	const Geometry::Shape& GetShape() const;

	/** @brief 挂载到渲染器，已挂载则先摘除 */
	void AttachToRenderer(Render::Renderer& renderer);

	/** @brief 从渲染器摘除，未挂载时无操作 */
	void DetachFromRenderer(Render::Renderer& renderer);

	bool IsAttachedToRenderer() const;

private:
	Geometry::Shape m_shape;
	std::optional<Render::RenderHandle> m_handle;
};

CADPRACTICE_CORE_NAMESPACE_END
