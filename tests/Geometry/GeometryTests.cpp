#include <cmath>
#include <utility>
#include <vector>

#include <doctest/doctest.h>

#include <BRepBndLib.hxx>
#include <BRepGProp.hxx>
#include <Bnd_Box.hxx>
#include <GProp_GProps.hxx>

#include "Geometry/Boolean.h"
#include "Geometry/Direction.h"
#include "Geometry/Placement.h"
#include "Geometry/Plane.h"
#include "Geometry/Point.h"
#include "Geometry/PrimitiveFactory.h"
#include "Geometry/Shape.h"
#include "Geometry/Transform.h"
#include "Geometry/Vector.h"
#include "Geometry/detail/OcctShapeAccess.h"

namespace
{
	Geometry::Placement UnitPlacement()
	{
		const Geometry::Point origin{ 0.0, 0.0, 0.0 };
		const Geometry::Direction normal(0.0, 0.0, 1.0);
		const Geometry::Direction referenceAxis(1.0, 0.0, 0.0);

		return Geometry::Placement(origin, normal, referenceAxis);
	}

	void CheckBounds(const Geometry::Shape& shape, double xmin, double ymin, double zmin, double xmax, double ymax, double zmax)
	{
		Bnd_Box box;
		BRepBndLib::Add(Geometry::ShapeAccess::GetOcctShape(shape), box);
		REQUIRE_MESSAGE(!box.IsVoid(), "非空形状应有包围盒");

		double x1 = 0.0;
		double y1 = 0.0;
		double z1 = 0.0;
		double x2 = 0.0;
		double y2 = 0.0;
		double z2 = 0.0;
		box.Get(x1, y1, z1, x2, y2, z2);

		CHECK_MESSAGE(std::abs(x1 - xmin) < 1e-6, "包围盒 xmin 应为 " << xmin << "，实为 " << x1);
		CHECK_MESSAGE(std::abs(y1 - ymin) < 1e-6, "包围盒 ymin 应为 " << ymin << "，实为 " << y1);
		CHECK_MESSAGE(std::abs(z1 - zmin) < 1e-6, "包围盒 zmin 应为 " << zmin << "，实为 " << z1);
		CHECK_MESSAGE(std::abs(x2 - xmax) < 1e-6, "包围盒 xmax 应为 " << xmax << "，实为 " << x2);
		CHECK_MESSAGE(std::abs(y2 - ymax) < 1e-6, "包围盒 ymax 应为 " << ymax << "，实为 " << y2);
		CHECK_MESSAGE(std::abs(z2 - zmax) < 1e-6, "包围盒 zmax 应为 " << zmax << "，实为 " << z2);
	}

	Geometry::Shape MakeBoxAt(double x, double y, double z, double sizeX, double sizeY, double sizeZ)
	{
		const Geometry::Point origin{ x, y, z };
		const Geometry::Direction normal(0.0, 0.0, 1.0);
		const Geometry::Direction referenceAxis(1.0, 0.0, 0.0);

		return Geometry::MakeBox(Geometry::Placement(origin, normal, referenceAxis), sizeX, sizeY, sizeZ);
	}

	double TotalVolume(const std::vector<Geometry::Shape>& shapes)
	{
		double total = 0.0;

		for (const Geometry::Shape& shape : shapes)
		{
			GProp_GProps properties;
			BRepGProp::VolumeProperties(Geometry::ShapeAccess::GetOcctShape(shape), properties);
			total += properties.Mass();
		}

		return total;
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

	const Geometry::Point origin{ 0.0, 0.0, 0.0 };
	const Geometry::Direction normal(0.0, 0.0, 1.0);
	const Geometry::Direction parallelAxis(0.0, 0.0, 2.0);
	const Geometry::Placement invalid(origin, normal, parallelAxis);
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

TEST_CASE("Geometry.TranslateMovesShape")
{
	const Geometry::Shape box = Geometry::MakeBox(UnitPlacement(), 10.0, 10.0, 10.0);
	REQUIRE_MESSAGE(!box.IsEmpty(), "原形状应有效");

	const Geometry::Shape moved = Geometry::Translate(box, Geometry::Vector(5.0, 6.0, 7.0));
	REQUIRE_MESSAGE(!moved.IsEmpty(), "平移结果不应为空");
	CHECK_MESSAGE(moved.GetType() == Geometry::ShapeType::Solid, "平移后仍应为实体");

	CheckBounds(box, 0.0, 0.0, 0.0, 10.0, 10.0, 10.0);
	CheckBounds(moved, 5.0, 6.0, 7.0, 15.0, 16.0, 17.0);
}

TEST_CASE("Geometry.TranslateEmptyOrZero")
{
	const Geometry::Shape empty = Geometry::MakeBox(UnitPlacement(), 0.0, 10.0, 10.0);
	CHECK_MESSAGE(Geometry::Translate(empty, Geometry::Vector(1.0, 2.0, 3.0)).IsEmpty(), "空形状平移后仍为空");

	const Geometry::Shape box = Geometry::MakeBox(UnitPlacement(), 10.0, 10.0, 10.0);
	const Geometry::Shape same = Geometry::Translate(box, Geometry::Vector());
	CHECK_MESSAGE(!same.IsEmpty(), "零位移不应产生空形状");
	CheckBounds(same, 0.0, 0.0, 0.0, 10.0, 10.0, 10.0);
}

TEST_CASE("Geometry.RotateAroundArbitraryAxis")
{
	const double Pi = std::acos(-1.0);

	const Geometry::Shape originBox = Geometry::MakeBox(UnitPlacement(), 10.0, 10.0, 10.0);
	REQUIRE_MESSAGE(!originBox.IsEmpty(), "原形状应有效");

	const Geometry::Point origin{ 0.0, 0.0, 0.0 };
	const Geometry::Direction zAxis(0.0, 0.0, 1.0);
	const double quarterAngle = Pi / 2.0;

	// 绕原点、Z 轴转 90°：x∈[0,10]、y∈[0,10] 变为 x∈[-10,0]、y∈[0,10]
	const Geometry::Shape quarterTurn = Geometry::Rotate(originBox, origin, zAxis, quarterAngle);
	REQUIRE_MESSAGE(!quarterTurn.IsEmpty(), "旋转结果不应为空");
	CHECK_MESSAGE(quarterTurn.GetType() == Geometry::ShapeType::Solid, "旋转后仍应为实体");
	CheckBounds(originBox, 0.0, 0.0, 0.0, 10.0, 10.0, 10.0);
	CheckBounds(quarterTurn, -10.0, 0.0, 0.0, 0.0, 10.0, 10.0);

	// 轴心不在原点：绕 (5,0,0) 平行于 Z 的轴转 90°，绕轴心旋转而非绕原点
	const Geometry::Point offCenterOrigin{ 5.0, 0.0, 0.0 };
	const Geometry::Shape offCenter = Geometry::Rotate(originBox, offCenterOrigin, zAxis, quarterAngle);
	REQUIRE_MESSAGE(!offCenter.IsEmpty(), "绕轴心旋转的结果不应为空");
	CheckBounds(offCenter, -5.0, -5.0, 0.0, 5.0, 5.0, 10.0);

	// 斜轴：绕 (1,1,1) 方向转 120°，坐标循环置换 (x,y,z) → (z,x,y)
	const Geometry::Point shiftedOrigin{ 1.0, 0.0, 0.0 };
	const Geometry::Direction normal(0.0, 0.0, 1.0);
	const Geometry::Direction referenceAxis(1.0, 0.0, 0.0);
	const Geometry::Placement shiftedPlacement(shiftedOrigin, normal, referenceAxis);
	const Geometry::Shape shiftedBox = Geometry::MakeBox(shiftedPlacement, 1.0, 1.0, 1.0);
	REQUIRE_MESSAGE(!shiftedBox.IsEmpty(), "斜轴测试的原形状应有效");

	const Geometry::Direction skewAxis(2.0, 2.0, 2.0);
	const double skewAngle = 2.0 * Pi / 3.0;
	const Geometry::Shape tilted = Geometry::Rotate(shiftedBox, origin, skewAxis, skewAngle);
	REQUIRE_MESSAGE(!tilted.IsEmpty(), "绕斜轴旋转的结果不应为空");
	CheckBounds(shiftedBox, 1.0, 0.0, 0.0, 2.0, 1.0, 1.0);
	CheckBounds(tilted, 0.0, 1.0, 0.0, 1.0, 2.0, 1.0);
}

TEST_CASE("Geometry.RotateEmptyZeroOrInvalidAxis")
{
	const Geometry::Point origin{ 0.0, 0.0, 0.0 };
	const Geometry::Direction zAxis(0.0, 0.0, 1.0);
	const Geometry::Direction zeroAxis(0.0, 0.0, 0.0);
	const double angle = 1.0;

	const Geometry::Shape empty = Geometry::MakeBox(UnitPlacement(), 0.0, 10.0, 10.0);
	const Geometry::Shape emptyRotated = Geometry::Rotate(empty, origin, zAxis, angle);
	CHECK_MESSAGE(emptyRotated.IsEmpty(), "空形状旋转后仍为空");

	const Geometry::Shape box = Geometry::MakeBox(UnitPlacement(), 10.0, 10.0, 10.0);
	const Geometry::Shape same = Geometry::Rotate(box, origin, zAxis, 0.0);
	CHECK_MESSAGE(!same.IsEmpty(), "零角度不应产生空形状");
	CheckBounds(same, 0.0, 0.0, 0.0, 10.0, 10.0, 10.0);

	const Geometry::Shape invalidAxis = Geometry::Rotate(box, origin, zeroAxis, angle);
	CHECK_MESSAGE(!invalidAxis.IsEmpty(), "无效轴不应产生空形状");
	CheckBounds(invalidAxis, 0.0, 0.0, 0.0, 10.0, 10.0, 10.0);
}

TEST_CASE("Geometry.MirrorShape")
{
	const Geometry::Shape box = Geometry::MakeBox(UnitPlacement(), 10.0, 10.0, 10.0);
	REQUIRE_MESSAGE(!box.IsEmpty(), "原形状应有效");

	const Geometry::Point origin{ 0.0, 0.0, 0.0 };
	const Geometry::Direction xNormal(1.0, 0.0, 0.0);
	const Geometry::Plane yzPlane(origin, xNormal);

	// 关于 x=0 镜像：[0,10] 变为 [-10,0]
	const Geometry::Shape mirrored = Geometry::Mirror(box, yzPlane);
	REQUIRE_MESSAGE(!mirrored.IsEmpty(), "镜像结果不应为空");
	CHECK_MESSAGE(mirrored.GetType() == Geometry::ShapeType::Solid, "镜像后仍应为实体");
	CheckBounds(box, 0.0, 0.0, 0.0, 10.0, 10.0, 10.0);
	CheckBounds(mirrored, -10.0, 0.0, 0.0, 0.0, 10.0, 10.0);

	// 平面不过原点：关于 x=2 镜像，[0,10] 变为 [-6,4]
	const Geometry::Point offsetPoint{ 2.0, 0.0, 0.0 };
	const Geometry::Plane offsetPlane(offsetPoint, xNormal);
	const Geometry::Shape offsetMirror = Geometry::Mirror(box, offsetPlane);
	REQUIRE_MESSAGE(!offsetMirror.IsEmpty(), "不过原点的平面镜像结果不应为空");
	CheckBounds(offsetMirror, -6.0, 0.0, 0.0, 4.0, 10.0, 10.0);

	// 斜平面：过原点、法向 (1,1,0)，(x,y,z) → (-y,-x,z)；法向给非单位向量验证归一化
	const Geometry::Direction skewNormal(2.0, 2.0, 0.0);
	const Geometry::Plane skewPlane(origin, skewNormal);
	const Geometry::Shape skewMirror = Geometry::Mirror(box, skewPlane);
	REQUIRE_MESSAGE(!skewMirror.IsEmpty(), "斜平面镜像结果不应为空");
	CheckBounds(skewMirror, -10.0, -10.0, 0.0, 0.0, 0.0, 10.0);
}

TEST_CASE("Geometry.MirrorEmptyOrInvalidNormal")
{
	const Geometry::Point origin{ 0.0, 0.0, 0.0 };
	const Geometry::Direction xNormal(1.0, 0.0, 0.0);
	const Geometry::Direction zeroNormal(0.0, 0.0, 0.0);
	const Geometry::Plane validPlane(origin, xNormal);

	const Geometry::Shape empty = Geometry::MakeBox(UnitPlacement(), 0.0, 10.0, 10.0);
	const Geometry::Shape emptyMirrored = Geometry::Mirror(empty, validPlane);
	CHECK_MESSAGE(emptyMirrored.IsEmpty(), "空形状镜像后仍为空");

	const Geometry::Shape box = Geometry::MakeBox(UnitPlacement(), 10.0, 10.0, 10.0);
	const Geometry::Plane invalidPlane(origin, zeroNormal);
	CHECK_MESSAGE(!invalidPlane.IsValid(), "零法向的平面应为无效");
	const Geometry::Shape invalidMirror = Geometry::Mirror(box, invalidPlane);
	CHECK_MESSAGE(!invalidMirror.IsEmpty(), "零法向不应产生空形状");
	CheckBounds(invalidMirror, 0.0, 0.0, 0.0, 10.0, 10.0, 10.0);
}

TEST_CASE("Geometry.PlaneStoresOriginAndNormal")
{
	const Geometry::Point origin{ 1.0, 2.0, 3.0 };
	const Geometry::Direction normal(2.0, 0.0, 0.0);
	const Geometry::Plane plane(origin, normal);

	REQUIRE_MESSAGE(plane.IsValid(), "非零法向的平面应有效");
	CHECK(plane.Origin().x == 1.0);
	CHECK(plane.Origin().y == 2.0);
	CHECK(plane.Origin().z == 3.0);
	CHECK(plane.Normal().X() == 1.0);
	CHECK(plane.Normal().Y() == 0.0);
	CHECK(plane.Normal().Z() == 0.0);
}

TEST_CASE("Geometry.BooleanFuseCutCommon")
{
	const Geometry::Shape first = MakeBoxAt(0.0, 0.0, 0.0, 10.0, 10.0, 10.0);
	const Geometry::Shape second = MakeBoxAt(5.0, 5.0, 5.0, 10.0, 10.0, 10.0);
	REQUIRE_MESSAGE(!first.IsEmpty(), "第一个长方体应有效");
	REQUIRE_MESSAGE(!second.IsEmpty(), "第二个长方体应有效");

	const std::vector<Geometry::Shape> fused = Geometry::Fuse({ first, second });
	REQUIRE_MESSAGE(!fused.empty(), "重叠长方体求并应产生结果");
	CHECK_MESSAGE(fused.size() == 1, "重叠长方体求并应得到一个实体");
	CHECK_MESSAGE(fused.front().GetType() == Geometry::ShapeType::Solid, "求并结果应为实体");
	CHECK_MESSAGE(std::abs(TotalVolume(fused) - 1875.0) < 1e-6, "求并体积应为 1875");

	const std::vector<Geometry::Shape> cut = Geometry::Cut({ first }, { second });
	REQUIRE_MESSAGE(!cut.empty(), "求差应产生结果");
	CHECK_MESSAGE(cut.size() == 1, "求差应得到一个实体");
	CHECK_MESSAGE(cut.front().GetType() == Geometry::ShapeType::Solid, "求差结果应为实体");
	CHECK_MESSAGE(std::abs(TotalVolume(cut) - 875.0) < 1e-6, "求差体积应为 875");

	const std::vector<Geometry::Shape> common = Geometry::Common({ first }, { second });
	REQUIRE_MESSAGE(!common.empty(), "求交应产生结果");
	CHECK_MESSAGE(common.size() == 1, "求交应得到一个实体");
	CHECK_MESSAGE(common.front().GetType() == Geometry::ShapeType::Solid, "求交结果应为实体");
	CHECK_MESSAGE(std::abs(TotalVolume(common) - 125.0) < 1e-6, "求交体积应为 125");

	// 运算不修改输入形状
	CHECK_MESSAGE(std::abs(TotalVolume({ first }) - 1000.0) < 1e-6, "原形状不应被修改");
	CHECK_MESSAGE(std::abs(TotalVolume({ second }) - 1000.0) < 1e-6, "工具形状不应被修改");
}

TEST_CASE("Geometry.BooleanDisjointAndEmpty")
{
	const Geometry::Shape first = MakeBoxAt(0.0, 0.0, 0.0, 5.0, 5.0, 5.0);
	const Geometry::Shape second = MakeBoxAt(10.0, 0.0, 0.0, 5.0, 5.0, 5.0);
	const Geometry::Shape empty = Geometry::MakeBox(UnitPlacement(), 0.0, 5.0, 5.0);

	CHECK_MESSAGE(Geometry::Common({ first }, { second }).empty(), "不相交求交应为空列表");
	CHECK_MESSAGE(Geometry::Fuse({}).empty(), "空输入求并应为空列表");
	CHECK_MESSAGE(Geometry::Cut({ first }, {}).empty(), "无工具的求差应为空列表");
	CHECK_MESSAGE(Geometry::Common({}, { second }).empty(), "空对象的求交应为空列表");

	const std::vector<Geometry::Shape> disjointFused = Geometry::Fuse({ first, second });
	REQUIRE_MESSAGE(disjointFused.size() == 2, "不相交求并应得到两个实体");
	CHECK_MESSAGE(disjointFused[0].GetType() == Geometry::ShapeType::Solid, "求并结果应为实体");
	CHECK_MESSAGE(disjointFused[1].GetType() == Geometry::ShapeType::Solid, "求并结果应为实体");
	CHECK_MESSAGE(std::abs(TotalVolume(disjointFused) - 250.0) < 1e-6, "不相交求并体积应为 250");

	const std::vector<Geometry::Shape> skippedEmpty = Geometry::Fuse({ empty, first });
	REQUIRE_MESSAGE(skippedEmpty.size() == 1, "空形状应被跳过");
	CHECK_MESSAGE(std::abs(TotalVolume(skippedEmpty) - 125.0) < 1e-6, "跳过空形状后体积应为 125");
}

TEST_CASE("Geometry.BooleanGroups")
{
	const Geometry::Shape first = MakeBoxAt(0.0, 0.0, 0.0, 10.0, 10.0, 10.0);
	const Geometry::Shape second = MakeBoxAt(5.0, 5.0, 5.0, 10.0, 10.0, 10.0);
	const Geometry::Shape tool = MakeBoxAt(10.0, 10.0, 10.0, 5.0, 5.0, 5.0);

	// tool 完全在 second 内、与 first 只有边界接触：按组求交应得到 tool
	const std::vector<Geometry::Shape> common = Geometry::Common({ first, second }, { tool });
	REQUIRE_MESSAGE(!common.empty(), "多目标求交应产生结果");
	CHECK_MESSAGE(std::abs(TotalVolume(common) - 125.0) < 1e-6, "按组求交体积应为 125");

	// 两个工具从 first 的两角各切去 5^3
	const Geometry::Shape toolA = MakeBoxAt(0.0, 0.0, 0.0, 5.0, 5.0, 5.0);
	const Geometry::Shape toolB = MakeBoxAt(5.0, 5.0, 5.0, 5.0, 5.0, 5.0);
	const std::vector<Geometry::Shape> cut = Geometry::Cut({ first }, { toolA, toolB });
	REQUIRE_MESSAGE(!cut.empty(), "多工具求差应产生结果");
	CHECK_MESSAGE(std::abs(TotalVolume(cut) - 750.0) < 1e-6, "多工具求差体积应为 750");
}
