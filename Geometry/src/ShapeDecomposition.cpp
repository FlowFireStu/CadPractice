#include "ShapeDecomposition.h"

#include <NCollection_IndexedMap.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopTools_ShapeMapHasher.hxx>
#include <TopoDS_Iterator.hxx>
#include <TopoDS_Shape.hxx>

#include "Geometry/detail/OcctShapeAccess.h"

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

namespace
{
	/** @brief 顶层形状是否为项目支持的四种基本形状 */
	bool IsBasicShape(TopAbs_ShapeEnum type)
	{
		return type == TopAbs_VERTEX || type == TopAbs_EDGE || type == TopAbs_FACE || type == TopAbs_SOLID;
	}

	using ShapeSet = NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher>;

	/**
	 * @brief 把复合结构递归展开为四种基本形状
	 *
	 * 遇到点、边、面、体即保留，不再向下展开；
	 * 其余结构（复合体、壳、线框等）继续遍历其子形状。
	 */
	void CollectLeaves(const TopoDS_Shape& shape, std::vector<Shape>& shapes, ShapeSet& seen)
	{
		if (shape.IsNull())
			return;

		if (IsBasicShape(shape.ShapeType()))
		{
			const int before = seen.Extent();
			seen.Add(shape);

			if (seen.Extent() != before)
			{
				shapes.push_back(ShapeAccess::CreateShape(shape));
			}

			return;
		}

		for (TopoDS_Iterator it(shape); it.More(); it.Next())
		{
			CollectLeaves(it.Value(), shapes, seen);
		}
	}
}

std::vector<Shape> DecomposeShapes(const Shape& shape)
{
	return DecomposeShapes(std::vector<Shape>{ shape });
}

std::vector<Shape> DecomposeShapes(const std::vector<Shape>& shapes)
{
	std::vector<Shape> result;
	ShapeSet seen;

	for (const Shape& shape : shapes)
	{
		if (shape.IsEmpty())
			continue;

		CollectLeaves(ShapeAccess::GetOcctShape(shape), result, seen);
	}

	return result;
}

CADPRACTICE_GEOMETRY_NAMESPACE_END
