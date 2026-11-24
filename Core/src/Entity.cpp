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

void Entity::AttachTo(Render::Renderer& renderer)
{
	DetachFrom(renderer);

	handle = renderer.AddShape(shape);
}

void Entity::DetachFrom(Render::Renderer& renderer)
{
	if (!handle.has_value())
		return;

	renderer.RemoveObject(*handle);
	handle.reset();
}

bool Entity::IsAttached() const
{
	return handle.has_value();
}

CADPRACTICE_CORE_NAMESPACE_END
