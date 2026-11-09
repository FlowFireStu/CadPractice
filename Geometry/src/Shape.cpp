#include "Geometry/Shape.h"

#include <TopoDS_Shape.hxx>

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

class Shape::Impl
{
public:
	TopoDS_Shape occtShape;
};

Shape::Shape(const TopoDS_Shape& occtShape)
	: pImpl(std::make_unique<Impl>())
{
	pImpl->occtShape = occtShape;
}

Shape::~Shape() = default;

Shape::Shape(Shape&&) noexcept = default;

Shape& Shape::operator=(Shape&&) noexcept = default;

const TopoDS_Shape& Shape::GetOcctShape() const
{
	return pImpl->occtShape;
}

CADPRACTICE_GEOMETRY_NAMESPACE_END
