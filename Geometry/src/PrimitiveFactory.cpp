#include "Geometry/PrimitiveFactory.h"

#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>
#include <Precision.hxx>
#include <TopoDS_Shape.hxx>
#include <gp_Ax2.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>

#include "Geometry/Vector.h"
#include "Geometry/detail/OcctShapeAccess.h"

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

namespace
{
	gp_Pnt ToGpPnt(const Point& point)
	{
		return gp_Pnt(point.x, point.y, point.z);
	}

	gp_Dir ToGpDir(const Direction& direction)
	{
		return gp_Dir(direction.X(), direction.Y(), direction.Z());
	}

	/** @brief Placement 保证三轴正交，gp_Ax2 不会因平行轴抛异常 */
	gp_Ax2 ToGpAx2(const Placement& placement)
	{
		const gp_Pnt origin = ToGpPnt(placement.Position());
		const gp_Dir zDirection = ToGpDir(placement.ZDirection());
		const gp_Dir xDirection = ToGpDir(placement.XDirection());

		return gp_Ax2(origin, zDirection, xDirection);
	}

	/** @brief 引擎对退化输入会抛异常，因此先自行判定并返回空形状 */
	Shape EmptyShape()
	{
		return ShapeAccess::CreateShape(TopoDS_Shape());
	}

	bool IsUsableSize(double value)
	{
		return value > Precision::Confusion();
	}
}

Shape MakeBox(const Placement& placement, double sizeX, double sizeY, double sizeZ)
{
	if (!placement.IsValid() || !IsUsableSize(sizeX) || !IsUsableSize(sizeY) || !IsUsableSize(sizeZ))
		return EmptyShape();

	const gp_Ax2 frame = ToGpAx2(placement);
	BRepPrimAPI_MakeBox makeBox(frame, sizeX, sizeY, sizeZ);
	return ShapeAccess::CreateShape(makeBox.Shape());
}

Shape MakeCylinder(const Placement& placement, double radius, double height)
{
	if (!placement.IsValid() || !IsUsableSize(radius) || !IsUsableSize(height))
		return EmptyShape();

	const gp_Ax2 frame = ToGpAx2(placement);
	BRepPrimAPI_MakeCylinder makeCylinder(frame, radius, height);
	return ShapeAccess::CreateShape(makeCylinder.Shape());
}

Shape MakeSphere(const Point& center, double radius)
{
	if (!IsUsableSize(radius))
		return EmptyShape();

	BRepPrimAPI_MakeSphere makeSphere(ToGpPnt(center), radius);
	return ShapeAccess::CreateShape(makeSphere.Shape());
}

Shape MakeLine(const Point& from, const Point& to)
{
	const gp_Pnt start = ToGpPnt(from);
	const gp_Pnt end = ToGpPnt(to);

	if (Vector(from, to).IsZero())
		return EmptyShape();

	BRepBuilderAPI_MakeEdge makeEdge(start, end);
	return ShapeAccess::CreateShape(makeEdge.Shape());
}

Shape MakeRectangle(const Placement& placement, double sizeX, double sizeY)
{
	if (!placement.IsValid() || !IsUsableSize(sizeX) || !IsUsableSize(sizeY))
		return EmptyShape();

	// 在摆放的 XY 平面内算出四个角点
	const Point& origin = placement.Position();
	const Vector offsetX = placement.XDirection().ToVector() * sizeX;
	const Vector offsetY = placement.YDirection().ToVector() * sizeY;

	BRepBuilderAPI_MakePolygon polygon;
	polygon.Add(ToGpPnt(origin));
	polygon.Add(ToGpPnt(origin + offsetX));
	polygon.Add(ToGpPnt(origin + offsetX + offsetY));
	polygon.Add(ToGpPnt(origin + offsetY));
	polygon.Close();

	BRepBuilderAPI_MakeFace makeFace(polygon.Wire());
	return ShapeAccess::CreateShape(makeFace.Shape());
}

CADPRACTICE_GEOMETRY_NAMESPACE_END
