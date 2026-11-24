#include "Geometry/Shape.h"

#include <utility>

#include <TopAbs_ShapeEnum.hxx>
#include <TopoDS_Shape.hxx>

#include "Geometry/detail/OcctShapeAccess.h"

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

Shape::Shape(Shape&& other) noexcept
	: pImpl(std::move(other.pImpl))
{
	// 把源对象重建为有效的空形状：其 pImpl 始终有效，移动后继续查询不会崩溃。
	// 重建需要一次分配，而本函数为 noexcept，分配失败时进程终止——这是刻意接受的代价。
	other.pImpl = std::make_unique<Impl>();
}

Shape& Shape::operator=(Shape&& other) noexcept
{
	if (this != &other)
	{
		pImpl = std::move(other.pImpl);

		// 同移动构造：源对象重建为有效的空形状，不做"移动后不可再用"的约定。
		other.pImpl = std::make_unique<Impl>();
	}

	return *this;
}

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
