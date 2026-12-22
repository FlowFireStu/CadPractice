#include "Geometry/Transform.h"

#include <BRepBuilderAPI_Transform.hxx>
#include <TopoDS_Shape.hxx>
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

CADPRACTICE_GEOMETRY_NAMESPACE_END
