#include "Entity.h"

#include <utility>

#include "Render/Renderer.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

Entity::Entity(Geometry::Shape shape)
	: shape(std::move(shape))
{
}

const Geometry::Shape& Entity::GetShape() const
{
	return shape;
}

void Entity::AttachToRenderer(Render::Renderer& renderer)
{
	DetachFromRenderer(renderer);

	handle = renderer.AddShape(shape);
}

void Entity::DetachFromRenderer(Render::Renderer& renderer)
{
	if (!handle.has_value())
		return;

	renderer.RemoveObject(*handle);
	handle.reset();
}

bool Entity::IsAttachedToRenderer() const
{
	return handle.has_value();
}

CADPRACTICE_CORE_NAMESPACE_END
