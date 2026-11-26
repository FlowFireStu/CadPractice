/*********************************************************************
 * @file Entity.h
 * @brief 场景内的业务实体：只持有业务状态，不关心如何显示
 *********************************************************************/
#pragma once

#include "Core/CoreModule.h"
#include "Geometry/Shape.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

/** @brief 场景内的业务实体，持有形状与各种状态 */
class Entity
{
public:
	/**
	 * @brief 构造实体，初始为显示状态
	 * @param shape 几何形状
	 */
	explicit Entity(Geometry::Shape shape);
	~Entity() = default;

	Entity(const Entity&) = delete;
	Entity& operator=(const Entity&) = delete;
	Entity(Entity&&) = delete;
	Entity& operator=(Entity&&) = delete;

	const Geometry::Shape& GetShape() const;

	/** @brief 取显隐状态 */
	bool IsVisible() const;

	/** @brief 设置显隐状态 */
	void SetVisible(bool visible);

private:
	Geometry::Shape m_shape;
	bool m_visible = true;
};

CADPRACTICE_CORE_NAMESPACE_END
