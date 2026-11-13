#include "Geometry/Shape.h"

#include <TopoDS_Shape.hxx>

#include "Geometry/OcctShapeAccess.h"

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

class Shape::Impl
{
public:
	TopoDS_Shape occtShape;
};

Shape::Shape()
	: pImpl(std::make_unique<Impl>())
{
}

Shape::~Shape() = default;

Shape::Shape(Shape&&) noexcept = default;

Shape& Shape::operator=(Shape&&) noexcept = default;

Shape ShapeAccess::Create(const TopoDS_Shape& occtShape)
{
	Shape shape;
	shape.pImpl->occtShape = occtShape;

	return shape;
}

const TopoDS_Shape& ShapeAccess::Get(const Shape& shape)
{
	return shape.pImpl->occtShape;
}

CADPRACTICE_GEOMETRY_NAMESPACE_END
