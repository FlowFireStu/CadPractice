#include "Geometry/ShapeFactory.h"

#include <BRepPrimAPI_MakeBox.hxx>

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

Shape MakeBox(double sizeX, double sizeY, double sizeZ)
{
	BRepPrimAPI_MakeBox makeBox(sizeX, sizeY, sizeZ);
	return Shape(makeBox.Shape());
}

CADPRACTICE_GEOMETRY_NAMESPACE_END
