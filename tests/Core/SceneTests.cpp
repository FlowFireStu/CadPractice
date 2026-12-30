#include <cmath>
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include <doctest/doctest.h>

#include "Core/AppSignals.h"
#include "Scene.h"
#include "Core/SceneEditor.h"
#include "Core/Signal.h"
#include "Geometry/Direction.h"
#include "Geometry/Placement.h"
#include "Geometry/Point.h"
#include "Geometry/PrimitiveFactory.h"
#include "Geometry/Shape.h"
#include "Render/RenderTarget.h"
#include "Render/Renderer.h"

namespace
{
	void CheckCounts(const Core::Scene& scene, const Render::Renderer& renderer, std::size_t expected, const std::string& what)
	{
		CHECK_MESSAGE(scene.GetEntityCount() == expected, (what + "：实体数应为 " + std::to_string(expected) + "，实为 " + std::to_string(scene.GetEntityCount())));
		CHECK_MESSAGE(renderer.GetObjectCount() == expected, (what + "：渲染对象数应为 " + std::to_string(expected) + "，实为 " + std::to_string(renderer.GetObjectCount())));
	}

	Geometry::Placement UnitPlacement()
	{
		const Geometry::Point origin{ 0.0, 0.0, 0.0 };
		const Geometry::Direction normal(0.0, 0.0, 1.0);
		const Geometry::Direction referenceAxis(1.0, 0.0, 0.0);

		return Geometry::Placement(origin, normal, referenceAxis);
	}

	Core::EntityId AddTestBox(Core::SceneEditor& editor, double offsetX = 0.0)
	{
		const Core::Point3D anchor{ offsetX, 0.0, 0.0 };
		const Core::Size3D size{ 100.0, 100.0, 100.0 };

		return editor.AddBox(anchor, size);
	}
}

TEST_CASE("Scene.CountsTrackThroughUndoRedo")
{
	Render::Renderer renderer;
	Core::AppSignals appSignals;
	Core::Scene scene(renderer, appSignals);
	Core::SceneEditor sceneEditor(scene, appSignals);

	CheckCounts(scene, renderer, 0, "初始状态");

	AddTestBox(sceneEditor);
	CheckCounts(scene, renderer, 1, "添加一个长方体后");

	sceneEditor.Undo();
	CheckCounts(scene, renderer, 0, "撤销后");

	sceneEditor.Redo();
	CheckCounts(scene, renderer, 1, "重做后");
}

TEST_CASE("Scene.TenRoundsSymmetric")
{
	Render::Renderer renderer;
	Core::AppSignals appSignals;
	Core::Scene scene(renderer, appSignals);
	Core::SceneEditor sceneEditor(scene, appSignals);

	for (int i = 0; i < 3; ++i)
	{
		AddTestBox(sceneEditor);
	}

	CheckCounts(scene, renderer, 3, "添加三个后");

	for (int round = 0; round < 10; ++round)
	{
		for (int i = 0; i < 3; ++i)
		{
			sceneEditor.Undo();
		}

		CheckCounts(scene, renderer, 0, "第 " + std::to_string(round) + " 轮撤销到底后");

		for (int i = 0; i < 3; ++i)
		{
			sceneEditor.Redo();
		}

		CheckCounts(scene, renderer, 3, "第 " + std::to_string(round) + " 轮重做到底后");
	}
}

TEST_CASE("Scene.UndoRestoresSameId")
{
	Render::Renderer renderer;
	Core::AppSignals appSignals;
	Core::Scene scene(renderer, appSignals);
	Core::SceneEditor sceneEditor(scene, appSignals);

	AddTestBox(sceneEditor);
	AddTestBox(sceneEditor);

	const std::vector<Core::EntityId> before = scene.GetEntityIds();
	REQUIRE(before.size() == 2);

	// 拾取需要窗口，改用清空。
	sceneEditor.RemoveAll();

	CHECK(scene.GetEntityCount() == 0);

	sceneEditor.Undo();

	const std::vector<Core::EntityId> after = scene.GetEntityIds();
	CHECK(after.size() == 2);
	CHECK(after == before);
	CheckCounts(scene, renderer, 2, "撤销删除后");
}

TEST_CASE("Scene.ClearAllUndo")
{
	Render::Renderer renderer;
	Core::AppSignals appSignals;
	Core::Scene scene(renderer, appSignals);
	Core::SceneEditor sceneEditor(scene, appSignals);

	for (int i = 0; i < 4; ++i)
	{
		AddTestBox(sceneEditor);
	}

	const std::vector<Core::EntityId> before = scene.GetEntityIds();

	sceneEditor.RemoveAll();
	CheckCounts(scene, renderer, 0, "清空后");

	sceneEditor.Undo();
	CHECK(scene.GetEntityIds() == before);
	CheckCounts(scene, renderer, 4, "撤销清空后");
}

TEST_CASE("Scene.DestructionLeavesNoGhost")
{
	Render::Renderer renderer;

	{
		Core::AppSignals appSignals;
		Core::Scene scene(renderer, appSignals);
		Core::SceneEditor sceneEditor(scene, appSignals);

		for (int i = 0; i < 3; ++i)
		{
			AddTestBox(sceneEditor);
		}

		CheckCounts(scene, renderer, 3, "场景存活时");
	}

	CHECK_MESSAGE(renderer.GetObjectCount() == 0, ("场景销毁后渲染器不应有残留对象，实为 " + std::to_string(renderer.GetObjectCount())));
}

TEST_CASE("Scene.AllPrimitivesConstruct")
{
	Render::Renderer renderer;
	Core::AppSignals appSignals;
	Core::Scene scene(renderer, appSignals);
	Core::SceneEditor sceneEditor(scene, appSignals);

	AddTestBox(sceneEditor);
	sceneEditor.AddCylinder(Core::Point3D{}, 50.0, 100.0);
	sceneEditor.AddSphere(Core::Point3D{ 0.0, 0.0, 50.0 }, 50.0);

	CheckCounts(scene, renderer, 3, "三类图元各添加一次后");
}

TEST_CASE("Scene.LineAndRectangleConstruct")
{
	Render::Renderer renderer;
	Core::AppSignals appSignals;
	Core::Scene scene(renderer, appSignals);
	Core::SceneEditor sceneEditor(scene, appSignals);

	const Core::Point3D lineStart;
	const Core::Point3D lineEnd{ 100.0, 0.0, 0.0 };
	const Core::EntityId line = sceneEditor.AddLine(lineStart, lineEnd);

	const Core::Point3D rectangleAnchor{ 0.0, 200.0, 0.0 };
	const Core::EntityId rectangle = sceneEditor.AddRectangle(rectangleAnchor, 100.0, 50.0);
	CHECK_MESSAGE(line != 0, "独立线段应创建成功");
	CHECK_MESSAGE(rectangle != 0, "独立矩形应创建成功");
	CheckCounts(scene, renderer, 2, "添加独立线段与矩形后");

	CHECK_MESSAGE(sceneEditor.AddLine(Core::Point3D{}, Core::Point3D{}) == 0, "重合端点不应产生线段");
	CHECK_MESSAGE(sceneEditor.AddRectangle(Core::Point3D{}, 0.0, 100.0) == 0, "零尺寸不应产生矩形");
	CHECK_MESSAGE(sceneEditor.AddRectangle(Core::Point3D{}, 100.0, -1.0) == 0, "负尺寸不应产生矩形");
	CheckCounts(scene, renderer, 2, "退化线段与矩形被拒绝后");
}

TEST_CASE("Scene.CreationUsesCallerParameters")
{
	Render::Renderer renderer;
	Core::AppSignals appSignals;
	Core::Scene scene(renderer, appSignals);
	Core::SceneEditor sceneEditor(scene, appSignals);

	AddTestBox(sceneEditor);
	AddTestBox(sceneEditor);
	AddTestBox(sceneEditor);

	CheckCounts(scene, renderer, 3, "同位置重复创建三个长方体后");

	sceneEditor.RemoveAll();
	CHECK(scene.GetEntityCount() == 0);

	const Core::EntityId fresh = AddTestBox(sceneEditor, 500.0);
	CHECK_MESSAGE(fresh != 0, "清空后仍能新增");
	CHECK(scene.GetEntityCount() == 1);
}

TEST_CASE("Scene.DegenerateCreationRejected")
{
	Render::Renderer renderer;
	Core::AppSignals appSignals;
	Core::Scene scene(renderer, appSignals);
	Core::SceneEditor sceneEditor(scene, appSignals);

	const Core::Point3D origin;
	const Core::Size3D zeroSize{ 0.0, 100.0, 100.0 };
	const Core::Size3D negativeSize{ -10.0, 100.0, 100.0 };

	CHECK_MESSAGE(sceneEditor.AddBox(origin, zeroSize) == 0, "零尺寸长方体应返回空标识");
	CHECK_MESSAGE(sceneEditor.AddBox(origin, negativeSize) == 0, "负尺寸长方体应返回空标识");
	CHECK_MESSAGE(sceneEditor.AddCylinder(origin, 0.0, 100.0) == 0, "零半径圆柱应返回空标识");
	CHECK_MESSAGE(sceneEditor.AddCylinder(origin, 50.0, 0.0) == 0, "零高度圆柱应返回空标识");
	CHECK_MESSAGE(sceneEditor.AddSphere(origin, 0.0) == 0, "零半径球应返回空标识");
	CHECK_MESSAGE(sceneEditor.AddSphere(origin, -5.0) == 0, "负半径球应返回空标识");

	CheckCounts(scene, renderer, 0, "全部退化参数之后");

	CHECK_MESSAGE(!sceneEditor.CanUndo(), "退化参数不应产生撤销步");
}

TEST_CASE("Scene.SignalsFireOnRealChangesOnly")
{
	Render::Renderer renderer;
	Core::AppSignals appSignals;
	Core::Scene scene(renderer, appSignals);
	Core::SceneEditor sceneEditor(scene, appSignals);

	int entityChanges = 0;
	int selectionChanges = 0;
	int undoChanges = 0;

	appSignals.entitiesChanged.Connect([&entityChanges] { ++entityChanges; });
	appSignals.selectionChanged.Connect([&selectionChanges] { ++selectionChanges; });
	appSignals.undoStateChanged.Connect([&undoChanges] { ++undoChanges; });

	scene.ClearSelection();
	CHECK_MESSAGE(selectionChanges == 0, "无选中时清空选择不应发选中信号");

	AddTestBox(sceneEditor);
	CHECK_MESSAGE(entityChanges == 1, ("添加一个实体应发一次实体变化信号，实为 " + std::to_string(entityChanges)));
	CHECK_MESSAGE(undoChanges == 1, ("执行一条命令应发一次撤销状态信号，实为 " + std::to_string(undoChanges)));

	// 拾取需要窗口，只验证批量接口的信号次数。
	for (int i = 0; i < 3; ++i)
	{
		AddTestBox(sceneEditor);
	}

	CHECK_MESSAGE(entityChanges == 4, ("再添加三个应累计四次实体变化信号，实为 " + std::to_string(entityChanges)));

	const std::vector<Core::EntityId> ids = scene.GetEntityIds();
	REQUIRE(ids.size() == 4);

	const int before = entityChanges;
	sceneEditor.RemoveAll();
	CHECK_MESSAGE(entityChanges == before + 1, ("批量删除只应发一次实体变化信号，实为 " + std::to_string(entityChanges - before)));
	CHECK(scene.GetEntityCount() == 0);

	const int beforeUndo = entityChanges;
	sceneEditor.Undo();
	CHECK_MESSAGE(entityChanges == beforeUndo + 1, ("批量回填只应发一次实体变化信号，实为 " + std::to_string(entityChanges - beforeUndo)));
	CHECK(scene.GetEntityIds() == ids);

	const Core::Signal::ConnectionId id = appSignals.entitiesChanged.Connect([&entityChanges] { ++entityChanges; });
	appSignals.entitiesChanged.Disconnect(id);

	const int beforeDetached = entityChanges;
	AddTestBox(sceneEditor);
	CHECK_MESSAGE(entityChanges == beforeDetached + 1, "断开后不该重复计数");
}

TEST_CASE("Scene.NoOpCommandNotPushed")
{
	Render::Renderer renderer;
	Core::AppSignals appSignals;
	Core::Scene scene(renderer, appSignals);
	Core::SceneEditor sceneEditor(scene, appSignals);

	AddTestBox(sceneEditor);

	sceneEditor.Undo();
	CHECK(!sceneEditor.CanUndo());
	CHECK(sceneEditor.CanRedo());

	sceneEditor.RemoveAll();
	CHECK(!sceneEditor.CanUndo());
	CHECK(sceneEditor.CanRedo());

	sceneEditor.Redo();
	CHECK(scene.GetEntityCount() == 1);

	sceneEditor.RemoveAll();
	CHECK(scene.GetEntityCount() == 0);

	sceneEditor.RemoveAll();

	sceneEditor.Undo();
	CHECK(scene.GetEntityCount() == 1);
}

TEST_CASE("Scene.AddShapesBatch")
{
	Render::Renderer renderer;
	Core::AppSignals appSignals;
	Core::Scene scene(renderer, appSignals);

	int entityChanges = 0;
	appSignals.entitiesChanged.Connect([&entityChanges] { ++entityChanges; });

	const std::vector<Geometry::Shape> shapes{
		Geometry::MakeBox(UnitPlacement(), 10.0, 10.0, 10.0),
		Geometry::MakeSphere(Geometry::Point{ 0.0, 0.0, 0.0 }, 5.0),
		Geometry::MakeCylinder(UnitPlacement(), 3.0, 8.0),
	};

	const std::vector<Core::EntityId> ids = scene.AddShapes(shapes);

	REQUIRE(ids.size() == shapes.size());
	CHECK_MESSAGE(entityChanges == 1, ("批量加入只应发一次实体变化信号，实为 " + std::to_string(entityChanges)));
	CheckCounts(scene, renderer, 3, "批量加入三个形状后");

	const Core::EntityId next = scene.AddShape(Geometry::MakeBox(UnitPlacement(), 10.0, 10.0, 10.0));
	CHECK(next > ids.back());
	CheckCounts(scene, renderer, 4, "再单个加入一个后");

	const int beforeEmpty = entityChanges;
	const std::vector<Core::EntityId> none = scene.AddShapes({});
	CHECK(none.empty());
	CHECK(entityChanges == beforeEmpty);
	CheckCounts(scene, renderer, 4, "空入参后");
}

TEST_CASE("Render.RenderTargetIsUniqueKey")
{
	const Render::RenderTarget whole{ Render::RenderHandle{ 1 }, std::nullopt };
	const Render::RenderTarget face{ Render::RenderHandle{ 1 }, Render::SubShapeId{ 7 } };
	const Render::RenderTarget otherHandle{ Render::RenderHandle{ 2 }, std::nullopt };

	CHECK(whole == Render::RenderTarget{ Render::RenderHandle{ 1 }, std::nullopt });
	CHECK(!(whole == face));
	CHECK(whole < face);
	CHECK(face < otherHandle);

	std::map<Render::RenderTarget, int> levels;
	levels[whole] = 1;
	levels[face] = 2;
	levels[whole] = 3;
	CHECK(levels.size() == 2);
	CHECK(levels.at(whole) == 3);
}

TEST_CASE("Scene.TranslateEntitiesUndoRedo")
{
	Render::Renderer renderer;
	Core::AppSignals appSignals;
	Core::Scene scene(renderer, appSignals);
	Core::SceneEditor sceneEditor(scene, appSignals);

	const Core::EntityId first = AddTestBox(sceneEditor, 0.0);
	const Core::EntityId second = AddTestBox(sceneEditor, 200.0);
	REQUIRE(first != 0);
	REQUIRE(second != 0);

	const Core::Entity* firstBefore = scene.GetEntity(first);
	const Core::Entity* secondBefore = scene.GetEntity(second);
	REQUIRE(firstBefore != nullptr);
	REQUIRE(secondBefore != nullptr);

	int entityChanges = 0;
	appSignals.entitiesChanged.Connect([&entityChanges] { ++entityChanges; });

	const Core::Vector3D offset{ 10.0, 20.0, 30.0 };
	sceneEditor.TranslateEntities({ first, second }, offset);

	const Core::Entity* firstAfter = scene.GetEntity(first);
	const Core::Entity* secondAfter = scene.GetEntity(second);
	CHECK(scene.GetEntityIds() == std::vector<Core::EntityId>{ first, second });
	REQUIRE(firstAfter != nullptr);
	REQUIRE(secondAfter != nullptr);
	CHECK_MESSAGE(firstAfter != firstBefore, "平移应替换为新实体");
	CHECK_MESSAGE(secondAfter != secondBefore, "平移应替换为新实体");
	CHECK_MESSAGE(entityChanges == 1, ("批量平移只应发一次实体变化信号，实为 " + std::to_string(entityChanges)));
	CheckCounts(scene, renderer, 2, "平移后");

	sceneEditor.Undo();
	CHECK_MESSAGE(scene.GetEntity(first) == firstBefore, "撤销应恢复原实体");
	CHECK_MESSAGE(scene.GetEntity(second) == secondBefore, "撤销应恢复原实体");
	CheckCounts(scene, renderer, 2, "撤销平移后");

	sceneEditor.Redo();
	CHECK_MESSAGE(scene.GetEntity(first) == firstAfter, "重做应恢复平移后的实体");
	CHECK_MESSAGE(scene.GetEntity(second) == secondAfter, "重做应恢复平移后的实体");
	CheckCounts(scene, renderer, 2, "重做平移后");
}

TEST_CASE("Scene.TranslateNoOpNotPushed")
{
	Render::Renderer renderer;
	Core::AppSignals appSignals;
	Core::Scene scene(renderer, appSignals);
	Core::SceneEditor sceneEditor(scene, appSignals);

	const Core::EntityId id = AddTestBox(sceneEditor);
	REQUIRE(id != 0);

	const Core::Entity* before = scene.GetEntity(id);
	REQUIRE(before != nullptr);

	sceneEditor.TranslateEntities({ id }, Core::Vector3D{});
	CHECK_MESSAGE(scene.GetEntity(id) == before, "零位移不应替换实体");

	const Core::Vector3D offset{ 1.0, 0.0, 0.0 };
	sceneEditor.TranslateEntities({ 999999 }, offset);
	CHECK_MESSAGE(scene.GetEntity(id) == before, "不存在的标识不应影响现有实体");

	sceneEditor.Undo();
	CHECK_MESSAGE(scene.GetEntityCount() == 0, "空转平移不应入撤销栈，撤销一次应回到添加前");
}

TEST_CASE("Scene.RotateEntitiesUndoRedo")
{
	Render::Renderer renderer;
	Core::AppSignals appSignals;
	Core::Scene scene(renderer, appSignals);
	Core::SceneEditor sceneEditor(scene, appSignals);

	const Core::EntityId first = AddTestBox(sceneEditor, 0.0);
	const Core::EntityId second = AddTestBox(sceneEditor, 200.0);
	REQUIRE(first != 0);
	REQUIRE(second != 0);

	const Core::Entity* firstBefore = scene.GetEntity(first);
	const Core::Entity* secondBefore = scene.GetEntity(second);
	REQUIRE(firstBefore != nullptr);
	REQUIRE(secondBefore != nullptr);

	int entityChanges = 0;
	appSignals.entitiesChanged.Connect([&entityChanges] { ++entityChanges; });

	const Core::Point3D axisPoint{ 0.0, 0.0, 0.0 };
	const Core::Vector3D axisDirection{ 0.0, 0.0, 1.0 };
	const double quarterTurn = std::acos(-1.0) / 2.0;
	const Core::Rotation3D rotation{ axisPoint, axisDirection, quarterTurn };
	sceneEditor.RotateEntities({ first, second }, rotation);

	const Core::Entity* firstAfter = scene.GetEntity(first);
	const Core::Entity* secondAfter = scene.GetEntity(second);
	CHECK(scene.GetEntityIds() == std::vector<Core::EntityId>{ first, second });
	REQUIRE(firstAfter != nullptr);
	REQUIRE(secondAfter != nullptr);
	CHECK_MESSAGE(firstAfter != firstBefore, "旋转应替换为新实体");
	CHECK_MESSAGE(secondAfter != secondBefore, "旋转应替换为新实体");
	CHECK_MESSAGE(entityChanges == 1, ("批量旋转只应发一次实体变化信号，实为 " + std::to_string(entityChanges)));
	CheckCounts(scene, renderer, 2, "旋转后");

	sceneEditor.Undo();
	CHECK_MESSAGE(scene.GetEntity(first) == firstBefore, "撤销应恢复原实体");
	CHECK_MESSAGE(scene.GetEntity(second) == secondBefore, "撤销应恢复原实体");
	CheckCounts(scene, renderer, 2, "撤销旋转后");

	sceneEditor.Redo();
	CHECK_MESSAGE(scene.GetEntity(first) == firstAfter, "重做应恢复旋转后的实体");
	CHECK_MESSAGE(scene.GetEntity(second) == secondAfter, "重做应恢复旋转后的实体");
	CheckCounts(scene, renderer, 2, "重做旋转后");
}

TEST_CASE("Scene.RotateNoOpNotPushed")
{
	Render::Renderer renderer;
	Core::AppSignals appSignals;
	Core::Scene scene(renderer, appSignals);
	Core::SceneEditor sceneEditor(scene, appSignals);

	const Core::EntityId id = AddTestBox(sceneEditor);
	REQUIRE(id != 0);

	const Core::Entity* before = scene.GetEntity(id);
	REQUIRE(before != nullptr);

	const Core::Point3D origin;
	const Core::Vector3D zAxis{ 0.0, 0.0, 1.0 };
	const Core::Vector3D zeroAxis;

	const Core::Rotation3D zeroAngle{ origin, zAxis, 0.0 };
	sceneEditor.RotateEntities({ id }, zeroAngle);
	CHECK_MESSAGE(scene.GetEntity(id) == before, "零角度不应替换实体");

	const Core::Rotation3D zeroDirection{ origin, zeroAxis, 1.0 };
	sceneEditor.RotateEntities({ id }, zeroDirection);
	CHECK_MESSAGE(scene.GetEntity(id) == before, "零轴方向不应替换实体");

	const Core::Rotation3D rotation{ origin, zAxis, 1.0 };
	sceneEditor.RotateEntities({ 999999 }, rotation);
	CHECK_MESSAGE(scene.GetEntity(id) == before, "不存在的标识不应影响现有实体");

	sceneEditor.Undo();
	CHECK_MESSAGE(scene.GetEntityCount() == 0, "空转旋转不应入撤销栈，撤销一次应回到添加前");
}

TEST_CASE("Scene.MirrorEntitiesUndoRedo")
{
	Render::Renderer renderer;
	Core::AppSignals appSignals;
	Core::Scene scene(renderer, appSignals);
	Core::SceneEditor sceneEditor(scene, appSignals);

	const Core::EntityId first = AddTestBox(sceneEditor, 0.0);
	const Core::EntityId second = AddTestBox(sceneEditor, 200.0);
	REQUIRE(first != 0);
	REQUIRE(second != 0);

	const Core::Entity* firstBefore = scene.GetEntity(first);
	const Core::Entity* secondBefore = scene.GetEntity(second);
	REQUIRE(firstBefore != nullptr);
	REQUIRE(secondBefore != nullptr);

	int entityChanges = 0;
	appSignals.entitiesChanged.Connect([&entityChanges] { ++entityChanges; });

	const Core::Point3D planePoint{ 0.0, 0.0, 0.0 };
	const Core::Vector3D planeNormal{ 1.0, 0.0, 0.0 };
	const Core::Plane3D mirrorPlane{ planePoint, planeNormal };
	sceneEditor.MirrorEntities({ first, second }, mirrorPlane);

	const Core::Entity* firstAfter = scene.GetEntity(first);
	const Core::Entity* secondAfter = scene.GetEntity(second);
	CHECK(scene.GetEntityIds() == std::vector<Core::EntityId>{ first, second });
	REQUIRE(firstAfter != nullptr);
	REQUIRE(secondAfter != nullptr);
	CHECK_MESSAGE(firstAfter != firstBefore, "镜像应替换为新实体");
	CHECK_MESSAGE(secondAfter != secondBefore, "镜像应替换为新实体");
	CHECK_MESSAGE(entityChanges == 1, ("批量镜像只应发一次实体变化信号，实为 " + std::to_string(entityChanges)));
	CheckCounts(scene, renderer, 2, "镜像后");

	sceneEditor.Undo();
	CHECK_MESSAGE(scene.GetEntity(first) == firstBefore, "撤销应恢复原实体");
	CHECK_MESSAGE(scene.GetEntity(second) == secondBefore, "撤销应恢复原实体");
	CheckCounts(scene, renderer, 2, "撤销镜像后");

	sceneEditor.Redo();
	CHECK_MESSAGE(scene.GetEntity(first) == firstAfter, "重做应恢复镜像后的实体");
	CHECK_MESSAGE(scene.GetEntity(second) == secondAfter, "重做应恢复镜像后的实体");
	CheckCounts(scene, renderer, 2, "重做镜像后");
}

TEST_CASE("Scene.MirrorNoOpNotPushed")
{
	Render::Renderer renderer;
	Core::AppSignals appSignals;
	Core::Scene scene(renderer, appSignals);
	Core::SceneEditor sceneEditor(scene, appSignals);

	const Core::EntityId id = AddTestBox(sceneEditor);
	REQUIRE(id != 0);

	const Core::Entity* before = scene.GetEntity(id);
	REQUIRE(before != nullptr);

	const Core::Point3D origin;
	const Core::Vector3D xAxis{ 1.0, 0.0, 0.0 };
	const Core::Vector3D zeroNormal;
	const Core::Plane3D invalidPlane{ origin, zeroNormal };
	sceneEditor.MirrorEntities({ id }, invalidPlane);
	CHECK_MESSAGE(scene.GetEntity(id) == before, "零法向不应替换实体");

	const Core::Plane3D mirrorPlane{ origin, xAxis };
	sceneEditor.MirrorEntities({ 999999 }, mirrorPlane);
	CHECK_MESSAGE(scene.GetEntity(id) == before, "不存在的标识不应影响现有实体");

	sceneEditor.Undo();
	CHECK_MESSAGE(scene.GetEntityCount() == 0, "空转镜像不应入撤销栈，撤销一次应回到添加前");
}

TEST_CASE("Scene.FuseEntitiesAddsResultAndReplacesTargets")
{
	Render::Renderer renderer;
	Core::AppSignals appSignals;
	Core::Scene scene(renderer, appSignals);
	Core::SceneEditor sceneEditor(scene, appSignals);

	const Core::EntityId first = AddTestBox(sceneEditor, 0.0);
	const Core::EntityId second = AddTestBox(sceneEditor, 50.0);
	REQUIRE(first != 0);
	REQUIRE(second != 0);
	const std::vector<Core::EntityId> original{ first, second };

	const bool applied = sceneEditor.FuseEntities({ first, second });
	REQUIRE_MESSAGE(applied, "重叠长方体求并应成功");
	CheckCounts(scene, renderer, 1, "求并后");

	const std::vector<Core::EntityId> resultIds = scene.GetEntityIds();
	REQUIRE(resultIds.size() == 1);
	const Core::EntityId resultId = resultIds.front();
	CHECK(resultId != first);
	CHECK(resultId != second);

	sceneEditor.Undo();
	CHECK_MESSAGE(scene.GetEntityCount() == 3, "第一次撤销应恢复目标、保留结果");
	CHECK(scene.GetEntity(first) != nullptr);
	CHECK(scene.GetEntity(second) != nullptr);

	sceneEditor.Undo();
	CHECK_MESSAGE(scene.GetEntityIds() == original, "第二次撤销应移除结果并恢复原场景");
	CheckCounts(scene, renderer, 2, "撤销求并后");

	sceneEditor.Redo();
	CHECK(scene.GetEntityCount() == 3);
	sceneEditor.Redo();
	CHECK_MESSAGE(scene.GetEntityIds() == resultIds, "重做求并后应只剩结果且标识不变");
	CheckCounts(scene, renderer, 1, "重做求并后");
}

TEST_CASE("Scene.CutEntitiesKeepOptions")
{
	Render::Renderer renderer;
	Core::AppSignals appSignals;
	Core::Scene scene(renderer, appSignals);
	Core::SceneEditor sceneEditor(scene, appSignals);

	const Core::EntityId target = AddTestBox(sceneEditor, 0.0);
	const Core::EntityId tool = AddTestBox(sceneEditor, 50.0);
	REQUIRE(target != 0);
	REQUIRE(tool != 0);
	const std::vector<Core::EntityId> original{ target, tool };

	REQUIRE_MESSAGE(sceneEditor.CutEntities({ target }, { tool }, true), "保留工具的求差应成功");
	CheckCounts(scene, renderer, 2, "保留工具的求差后");
	CHECK_MESSAGE(scene.GetEntity(target) == nullptr, "目标应被替换");
	CHECK_MESSAGE(scene.GetEntity(tool) != nullptr, "工具应保留");

	sceneEditor.Undo();
	sceneEditor.Undo();
	CHECK_MESSAGE(scene.GetEntityIds() == original, "两步撤销应恢复原场景");
	CheckCounts(scene, renderer, 2, "撤销求差后");

	REQUIRE_MESSAGE(sceneEditor.CutEntities({ target }, { tool }, false), "不保留工具的求差应成功");
	CheckCounts(scene, renderer, 1, "不保留工具的求差后");
	CHECK_MESSAGE(scene.GetEntity(target) == nullptr, "目标应被替换");
	CHECK_MESSAGE(scene.GetEntity(tool) == nullptr, "工具应被移除");

	sceneEditor.Undo();
	sceneEditor.Undo();
	CHECK_MESSAGE(scene.GetEntityIds() == original, "两步撤销应恢复原场景");
}

TEST_CASE("Scene.CommonEntitiesKeepAllOneUndo")
{
	Render::Renderer renderer;
	Core::AppSignals appSignals;
	Core::Scene scene(renderer, appSignals);
	Core::SceneEditor sceneEditor(scene, appSignals);

	const Core::EntityId target = AddTestBox(sceneEditor, 0.0);
	const Core::EntityId tool = AddTestBox(sceneEditor, 50.0);
	REQUIRE(target != 0);
	REQUIRE(tool != 0);
	const std::vector<Core::EntityId> original{ target, tool };

	REQUIRE_MESSAGE(sceneEditor.CommonEntities({ target }, { tool }, true, true), "保留双方的求交应成功");
	CheckCounts(scene, renderer, 3, "保留双方的求交后");
	CHECK(scene.GetEntity(target) != nullptr);
	CHECK(scene.GetEntity(tool) != nullptr);

	const std::vector<Core::EntityId> afterCommon = scene.GetEntityIds();
	REQUIRE(afterCommon.size() == 3);

	sceneEditor.Undo();
	CHECK_MESSAGE(scene.GetEntityIds() == original, "保留双方时一步撤销应只移除结果");
	CheckCounts(scene, renderer, 2, "撤销求交后");

	sceneEditor.Redo();
	CHECK(scene.GetEntityIds() == afterCommon);
}

TEST_CASE("Scene.BooleanEmptyOrInvalidNoChange")
{
	Render::Renderer renderer;
	Core::AppSignals appSignals;
	Core::Scene scene(renderer, appSignals);
	Core::SceneEditor sceneEditor(scene, appSignals);

	const Core::EntityId first = AddTestBox(sceneEditor, 0.0);
	const Core::EntityId second = AddTestBox(sceneEditor, 500.0);
	REQUIRE(first != 0);
	REQUIRE(second != 0);

	CHECK_MESSAGE(!sceneEditor.CommonEntities({ first }, { second }, false, false), "不相交求交应失败");
	CHECK_MESSAGE(!sceneEditor.FuseEntities({ first }), "单目标求并应失败");
	CHECK_MESSAGE(!sceneEditor.CutEntities({ first }, {}, false), "无工具求差应失败");
	CHECK_MESSAGE(!sceneEditor.CommonEntities({ first }, { first }, true, true), "同一实体同时作目标与工具应失败");

	CHECK(scene.GetEntity(first) != nullptr);
	CHECK(scene.GetEntity(second) != nullptr);
	CheckCounts(scene, renderer, 2, "空结果或非法请求后");

	sceneEditor.Undo();
	sceneEditor.Undo();
	CHECK_MESSAGE(scene.GetEntityCount() == 0, "失败请求不应入撤销栈");
}

TEST_CASE("Scene.BooleanMultipleGroups")
{
	Render::Renderer renderer;
	Core::AppSignals appSignals;
	Core::Scene scene(renderer, appSignals);
	Core::SceneEditor sceneEditor(scene, appSignals);

	const Core::EntityId first = AddTestBox(sceneEditor, 0.0);
	const Core::EntityId second = AddTestBox(sceneEditor, 30.0);
	const Core::EntityId third = AddTestBox(sceneEditor, 60.0);
	REQUIRE(first != 0);
	REQUIRE(second != 0);
	REQUIRE(third != 0);

	REQUIRE_MESSAGE(sceneEditor.FuseEntities({ first, second, third }), "三目标求并应成功");
	CheckCounts(scene, renderer, 1, "三目标求并后");

	sceneEditor.Undo();
	sceneEditor.Undo();
	CHECK(scene.GetEntityIds() == std::vector<Core::EntityId>{ first, second, third });

	REQUIRE_MESSAGE(sceneEditor.CutEntities({ first }, { second, third }, false), "多工具求差应成功");
	CheckCounts(scene, renderer, 1, "多工具求差后");

	sceneEditor.Undo();
	sceneEditor.Undo();
	CHECK(scene.GetEntityIds() == std::vector<Core::EntityId>{ first, second, third });
}
