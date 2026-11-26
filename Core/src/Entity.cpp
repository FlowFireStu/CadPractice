#include "Entity.h"

#include <utility>

CADPRACTICE_CORE_NAMESPACE_BEGIN

Entity::Entity(Geometry::Shape shape)
	: m_shape(std::move(shape))
{
}

const Geometry::Shape& Entity::GetShape() const
{
	return m_shape;
}

bool Entity::IsVisible() const
{
	return m_visible;
}

void Entity::SetVisible(bool visible)
{
	m_visible = visible;
}

CADPRACTICE_CORE_NAMESPACE_END
