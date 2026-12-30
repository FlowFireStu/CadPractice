#include "Geometry/Boolean.h"

#include <BRepAlgoAPI_Common.hxx>
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepAlgoAPI_Fuse.hxx>
#include <NCollection_List.hxx>
#include <TopoDS_Shape.hxx>

#include "Geometry/detail/OcctShapeAccess.h"
#include "ShapeDecomposition.h"

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

namespace
{
	void AppendShapes(const std::vector<Shape>& shapes, NCollection_List<TopoDS_Shape>& list)
	{
		for (const Shape& shape : shapes)
		{
			if (!shape.IsEmpty())
			{
				list.Append(ShapeAccess::GetOcctShape(shape));
			}
		}
	}

	std::vector<Shape> RunBoolean(BRepAlgoAPI_BooleanOperation* algorithm, const std::vector<Shape>& objects, const std::vector<Shape>& tools)
	{
		if (algorithm == nullptr)
			return {};

		NCollection_List<TopoDS_Shape> objectList;
		AppendShapes(objects, objectList);
		if (objectList.IsEmpty())
			return {};

		NCollection_List<TopoDS_Shape> toolList;
		AppendShapes(tools, toolList);
		if (toolList.IsEmpty())
			return {};

		algorithm->SetArguments(objectList);
		algorithm->SetTools(toolList);

		// 输入形状可能仍被场景持有，非破坏模式保证它们不被修改
		algorithm->SetNonDestructive(true);
		algorithm->Build();

		if (algorithm->HasErrors())
			return {};

		TopoDS_Shape resultShape = algorithm->Shape();
		return DecomposeShapes(ShapeAccess::CreateShape(resultShape));
	}
}

std::vector<Shape> Fuse(const std::vector<Shape>& objects)
{
	std::vector<Shape> nonEmpty;

	for (const Shape& shape : objects)
	{
		if (!shape.IsEmpty())
			nonEmpty.push_back(shape);
	}

	if (nonEmpty.empty())
		return {};

	if (nonEmpty.size() == 1)
		return DecomposeShapes(nonEmpty.front());

	// OCCT 的 FUSE 要求两组都非空：第一个形状作 Objects，其余作 Tools
	const std::vector<Shape> remaining(nonEmpty.begin() + 1, nonEmpty.end());
	BRepAlgoAPI_Fuse algorithm;
	return RunBoolean(&algorithm, { nonEmpty.front() }, remaining);
}

std::vector<Shape> Cut(const std::vector<Shape>& objects, const std::vector<Shape>& tools)
{
	BRepAlgoAPI_Cut algorithm;
	return RunBoolean(&algorithm, objects, tools);
}

std::vector<Shape> Common(const std::vector<Shape>& objects, const std::vector<Shape>& tools)
{
	BRepAlgoAPI_Common algorithm;
	return RunBoolean(&algorithm, objects, tools);
}

CADPRACTICE_GEOMETRY_NAMESPACE_END
