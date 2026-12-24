#include "Geometry/Plane.h"

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

Plane::Plane(const Point& origin, const Direction& normal)
	: m_origin(origin)
	, m_normal(normal)
{
}

const Point& Plane::Origin() const
{
	return m_origin;
}

const Direction& Plane::Normal() const
{
	return m_normal;
}

bool Plane::IsValid() const
{
	return m_normal.IsValid();
}

CADPRACTICE_GEOMETRY_NAMESPACE_END
