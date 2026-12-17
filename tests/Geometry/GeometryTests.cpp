#include <utility>

#include <doctest/doctest.h>

#include "Geometry/Direction.h"
#include "Geometry/Placement.h"
#include "Geometry/Point.h"
#include "Geometry/PrimitiveFactory.h"
#include "Geometry/Shape.h"

namespace
{
	Geometry::Placement UnitPlacement()
	{
		return Geometry::Placement(
			Geometry::Point{ 0.0, 0.0, 0.0 },
			Geometry::Direction(0.0, 0.0, 1.0),
			Geometry::Direction(1.0, 0.0, 0.0));
	}
}

TEST_CASE("Geometry.DegenerateInputRejected")
{
	const Geometry::Shape zeroBox = Geometry::MakeBox(UnitPlacement(), 0.0, 10.0, 10.0);
	CHECK_MESSAGE(zeroBox.IsEmpty(), "零尺寸长方体应为空形状");
	CHECK_MESSAGE(zeroBox.GetType() == Geometry::ShapeType::Unknown, "空形状的类型应为 Unknown");

	CHECK_MESSAGE(Geometry::MakeCylinder(UnitPlacement(), 10.0, 0.0).IsEmpty(), "零高度圆柱应为空形状");
	CHECK_MESSAGE(Geometry::MakeSphere(Geometry::Point{ 0.0, 0.0, 0.0 }, 0.0).IsEmpty(), "零半径球应为空形状");

	const Geometry::Point same{ 1.0, 2.0, 3.0 };
	CHECK_MESSAGE(Geometry::MakeLine(same, same).IsEmpty(), "重合端点的线段应为空形状");

	const Geometry::Placement invalid(
		Geometry::Point{ 0.0, 0.0, 0.0 },
		Geometry::Direction(0.0, 0.0, 1.0),
		Geometry::Direction(0.0, 0.0, 2.0));
	CHECK_MESSAGE(!invalid.IsValid(), "参考轴与法向平行的摆放应为无效");
	CHECK_MESSAGE(Geometry::MakeBox(invalid, 10.0, 10.0, 10.0).IsEmpty(), "无效摆放的长方体应为空形状");

	const Geometry::Shape box = Geometry::MakeBox(UnitPlacement(), 10.0, 10.0, 10.0);
	CHECK_MESSAGE(!box.IsEmpty(), "正常参数的长方体不应为空形状");
	CHECK_MESSAGE(box.GetType() == Geometry::ShapeType::Solid, "正常参数的长方体应为实体");
}

TEST_CASE("Geometry.MovedShapeStaysValid")
{
	Geometry::Shape source = Geometry::MakeBox(UnitPlacement(), 10.0, 10.0, 10.0);
	REQUIRE_MESSAGE(source.GetType() == Geometry::ShapeType::Solid, "移动前应为实体");

	Geometry::Shape moved(std::move(source));
	CHECK_MESSAGE(moved.GetType() == Geometry::ShapeType::Solid, "移动目标应为实体");
	CHECK_MESSAGE(source.IsEmpty(), "移动源应为有效空形状");

	// 再次查询移动源，确认置空后仍可安全调用
	CHECK_MESSAGE(source.IsEmpty(), "再次查询移动源不应崩溃");
}
