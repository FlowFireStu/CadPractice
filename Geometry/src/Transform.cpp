#include "Geometry/Transform.h"

#include <BRepBuilderAPI_Transform.hxx>
#include <TopoDS_Shape.hxx>
#include <gp_Ax1.hxx>
#include <gp_Ax2.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>
#include <gp_Trsf.hxx>
#include <gp_Vec.hxx>

#include "Geometry/detail/OcctShapeAccess.h"

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

Shape Translate(const Shape& shape, const Vector& delta)
{
	if (shape.IsEmpty() || delta.IsZero())
		return shape;

	gp_Trsf transform;
	transform.SetTranslation(gp_Vec(delta.X(), delta.Y(), delta.Z()));

	const TopoDS_Shape& source = ShapeAccess::GetOcctShape(shape);
	BRepBuilderAPI_Transform builder(source, transform, false);
	if (!builder.IsDone())
		return ShapeAccess::CreateShape(TopoDS_Shape());

	return ShapeAccess::CreateShape(builder.Shape());
}

Shape Rotate(const Shape& shape, const Point& axisPoint, const Direction& axisDirection, double angleRadians)
{
	if (shape.IsEmpty() || angleRadians == 0.0 || !axisDirection.IsValid())
		return shape;

	gp_Pnt point(axisPoint.x, axisPoint.y, axisPoint.z);
	gp_Dir dir(axisDirection.X(), axisDirection.Y(), axisDirection.Z());
	gp_Trsf transform;
	transform.SetRotation(gp_Ax1(point, dir), angleRadians);

	const TopoDS_Shape& source = ShapeAccess::GetOcctShape(shape);
	BRepBuilderAPI_Transform builder(source, transform, false);
	if (!builder.IsDone())
		return ShapeAccess::CreateShape(TopoDS_Shape());

	return ShapeAccess::CreateShape(builder.Shape());
}

Shape Mirror(const Shape& shape, const Plane& plane)
{
	if (shape.IsEmpty() || !plane.IsValid())
		return shape;

	const Point& origin = plane.Origin();
	const Direction& normal = plane.Normal();
	const gp_Pnt point(origin.x, origin.y, origin.z);
	const gp_Dir direction(normal.X(), normal.Y(), normal.Z());
	const gp_Ax2 frame(point, direction);

	gp_Trsf transform;
	transform.SetMirror(frame);

	const TopoDS_Shape& source = ShapeAccess::GetOcctShape(shape);
	BRepBuilderAPI_Transform builder(source, transform, false);
	if (!builder.IsDone())
		return ShapeAccess::CreateShape(TopoDS_Shape());

	return ShapeAccess::CreateShape(builder.Shape());
}

CADPRACTICE_GEOMETRY_NAMESPACE_END
