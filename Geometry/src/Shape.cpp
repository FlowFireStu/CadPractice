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
	: m_impl(std::make_unique<Impl>())
{
}

Shape::Shape(const Shape& other)
	: m_impl(std::make_unique<Impl>(*other.m_impl))
{
}

Shape& Shape::operator=(const Shape& other)
{
	if (this != &other)
	{
		*m_impl = *other.m_impl;
	}

	return *this;
}

Shape::Shape(Shape&& other) noexcept
	: m_impl(std::move(other.m_impl))
{
	// 把源对象重建为有效的空形状：其 m_impl 始终有效，移动后继续查询不会崩溃。
	// 重建需要一次分配，而本函数为 noexcept，分配失败时进程终止——这是刻意接受的代价。
	other.m_impl = std::make_unique<Impl>();
}

Shape& Shape::operator=(Shape&& other) noexcept
{
	if (this != &other)
	{
		m_impl = std::move(other.m_impl);

		// 同移动构造：源对象重建为有效的空形状，不做"移动后不可再用"的约定。
		other.m_impl = std::make_unique<Impl>();
	}

	return *this;
}

Shape::~Shape() = default;

ShapeType Shape::GetType() const
{
	if (IsEmpty())
		return ShapeType::Unknown;

	return ToShapeType(m_impl->occtShape.ShapeType());
}

bool Shape::IsEmpty() const
{
	return m_impl->occtShape.IsNull();
}

Shape ShapeAccess::CreateShape(const TopoDS_Shape& occtShape)
{
	Shape shape;
	shape.m_impl->occtShape = occtShape;

	return shape;
}

const TopoDS_Shape& ShapeAccess::GetOcctShape(const Shape& shape)
{
	return shape.m_impl->occtShape;
}

CADPRACTICE_GEOMETRY_NAMESPACE_END
