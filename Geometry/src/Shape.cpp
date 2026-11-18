#include "Geometry/Shape.h"

#include <TopAbs_ShapeEnum.hxx>
#include <TopoDS_Shape.hxx>

#include "Geometry/OcctShapeAccess.h"

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

namespace
{
/**
 * @brief 把引擎的形状枚举映射为本项目的形状类型
 * @param shapeEnum 引擎形状枚举
 * @return 本项目的形状类型
 */
ShapeType ToShapeType(TopAbs_ShapeEnum shapeEnum)
{
	switch (shapeEnum)
	{
	case TopAbs_COMPOUND:
		return ShapeType::Compound;
	case TopAbs_COMPSOLID:
		return ShapeType::CompSolid;
	case TopAbs_SOLID:
		return ShapeType::Solid;
	case TopAbs_SHELL:
		return ShapeType::Shell;
	case TopAbs_FACE:
		return ShapeType::Face;
	case TopAbs_WIRE:
		return ShapeType::Wire;
	case TopAbs_EDGE:
		return ShapeType::Edge;
	case TopAbs_VERTEX:
		return ShapeType::Vertex;
	default:
		return ShapeType::Unknown;
	}
}
}

class Shape::Impl
{
public:
	TopoDS_Shape occtShape;
};

Shape::Shape()
	: pImpl(std::make_unique<Impl>())
{
}

Shape::Shape(const Shape& other)
	: pImpl(std::make_unique<Impl>(*other.pImpl))
{
}

Shape& Shape::operator=(const Shape& other)
{
	if (this != &other)
	{
		*pImpl = *other.pImpl;
	}

	return *this;
}

Shape::Shape(Shape&&) noexcept = default;

Shape& Shape::operator=(Shape&&) noexcept = default;

Shape::~Shape() = default;

ShapeType Shape::GetType() const
{
	if (pImpl->occtShape.IsNull())
		return ShapeType::Unknown;

	return ToShapeType(pImpl->occtShape.ShapeType());
}

Shape ShapeAccess::CreateShape(const TopoDS_Shape& occtShape)
{
	Shape shape;
	shape.pImpl->occtShape = occtShape;

	return shape;
}

const TopoDS_Shape& ShapeAccess::GetOcctShape(const Shape& shape)
{
	return shape.pImpl->occtShape;
}

CADPRACTICE_GEOMETRY_NAMESPACE_END
