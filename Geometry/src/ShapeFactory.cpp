#include "Geometry/ShapeFactory.h"

#include <BRepPrimAPI_MakeBox.hxx>
#include <gp_Pnt.hxx>

#include "Geometry/detail/OcctShapeAccess.h"

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

Shape MakeBox(const Point& corner, double sizeX, double sizeY, double sizeZ)
{
	BRepPrimAPI_MakeBox makeBox(gp_Pnt(corner.x, corner.y, corner.z), sizeX, sizeY, sizeZ);
	return ShapeAccess::CreateShape(makeBox.Shape());
}

CADPRACTICE_GEOMETRY_NAMESPACE_END
