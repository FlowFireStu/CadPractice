#include "Entity.h"

#include <utility>

#include "Render/Renderer.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

Entity::Entity(Geometry::Shape shape)
	: m_shape(std::move(shape))
{
}

const Geometry::Shape& Entity::GetShape() const
{
	return m_shape;
}

void Entity::AttachToRenderer(Render::Renderer& renderer)
{
	DetachFromRenderer(renderer);

	m_handle = renderer.AddShape(m_shape);
}

void Entity::DetachFromRenderer(Render::Renderer& renderer)
{
	if (!m_handle.has_value())
		return;

	renderer.RemoveObject(*m_handle);
	m_handle.reset();
}

bool Entity::IsAttachedToRenderer() const
{
	return m_handle.has_value();
}

CADPRACTICE_CORE_NAMESPACE_END
