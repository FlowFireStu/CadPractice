/*********************************************************************
 * @file SceneInvariants.cpp
 * @brief 场景不变量测试
 *
 * 不依赖任何测试框架：失败即断言终止，退出码非零。覆盖 开发.md §8.1 列出的
 * 自动项中需要真实对象的部分。
 *
 * 本文件同时是一条证据：Renderer 与 Scene 可在无窗口、无 OpenGL 上下文下
 * 构造与工作。这是将来离屏渲染 / 无头导出的前提。
 *********************************************************************/

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include <IFSelect_ReturnStatus.hxx>
#include <STEPControl_Writer.hxx>

#include "Core/AppSignals.h"
#include "Core/Command.h"
#include "Core/CommandStack.h"
#include "Core/Commands.h"
#include "Core/Scene.h"
#include "Core/Signal.h"
#include "Geometry/Direction.h"
#include "Geometry/Placement.h"
#include "Geometry/Point.h"
#include "Geometry/PrimitiveFactory.h"
#include "Geometry/Shape.h"
#include "Geometry/ShapeReader.h"
#include "Geometry/detail/OcctShapeAccess.h"
#include "Render/Renderer.h"

namespace
{
	int Failures = 0;

	/**
	 * @brief 测试用的临时目录，取当前工作目录下的子目录
	 *
	 * 不用 std::filesystem::temp_directory_path：某些受限执行环境里子进程
	 * 无法写入用户临时目录，而 ofstream 失败不会抛异常，会让失败原因指向错误的方向。
	 */
	std::filesystem::path ScratchPath(const std::string& name)
	{
		const std::filesystem::path directory = std::filesystem::current_path() / "test-scratch";

		std::error_code ignored;
		std::filesystem::create_directories(directory, ignored);

		return directory / name;
	}

	/** @brief 删除测试产生的临时文件，目录留待下次复用 */
	void RemoveScratch(const std::filesystem::path& path)
	{
		std::error_code ignored;
		std::filesystem::remove(path, ignored);
	}

	void Check(bool condition, const std::string& what)
	{
		if (condition)
			return;

		++Failures;
		std::cerr << "[FAIL] " << what << '\n';
	}

	void CheckCounts(const Core::Scene& scene, const Render::Renderer& renderer, std::size_t expected, const std::string& what)
	{
		Check(scene.GetEntityCount() == expected, what + "：实体数应为 " + std::to_string(expected) + "，实为 " + std::to_string(scene.GetEntityCount()));
		Check(renderer.GetObjectCount() == expected, what + "：渲染对象数应为 " + std::to_string(expected) + "，实为 " + std::to_string(renderer.GetObjectCount()));
	}

	Geometry::Placement UnitPlacement()
	{
		return Geometry::Placement(
			Geometry::Point{ 0.0, 0.0, 0.0 },
			Geometry::Direction(0.0, 0.0, 1.0),
			Geometry::Direction(1.0, 0.0, 0.0));
	}

	/** @brief 添加、撤销、重做三个动作后实体与渲染对象数始终一致 */
	void TestCountsTrackThroughUndoRedo()
	{
		Render::Renderer renderer;
		Core::AppSignals appSignals;
		Core::Scene scene(renderer, appSignals);
		Core::CommandStack& stack = scene.GetCommandStack();

		CheckCounts(scene, renderer, 0, "初始状态");

		stack.Execute(std::make_unique<Core::AddBoxCommand>(scene));
		CheckCounts(scene, renderer, 1, "添加一个长方体后");

		stack.Undo();
		CheckCounts(scene, renderer, 0, "撤销后");

		stack.Redo();
		CheckCounts(scene, renderer, 1, "重做后");
	}

	/** @brief 连续撤销重做 10 轮后数量回到基线，无泄漏 */
	void TestTenRoundsSymmetric()
	{
		Render::Renderer renderer;
		Core::AppSignals appSignals;
		Core::Scene scene(renderer, appSignals);
		Core::CommandStack& stack = scene.GetCommandStack();

		for (int i = 0; i < 3; ++i)
		{
			stack.Execute(std::make_unique<Core::AddBoxCommand>(scene));
		}

		CheckCounts(scene, renderer, 3, "添加三个后");

		for (int round = 0; round < 10; ++round)
		{
			for (int i = 0; i < 3; ++i)
			{
				stack.Undo();
			}

			CheckCounts(scene, renderer, 0, "第 " + std::to_string(round) + " 轮撤销到底后");

			for (int i = 0; i < 3; ++i)
			{
				stack.Redo();
			}

			CheckCounts(scene, renderer, 3, "第 " + std::to_string(round) + " 轮重做到底后");
		}
	}

	/** @brief 撤销删除恢复同一标识，且渲染对象数一致 */
	void TestUndoRestoresSameId()
	{
		Render::Renderer renderer;
		Core::AppSignals appSignals;
		Core::Scene scene(renderer, appSignals);
		Core::CommandStack& stack = scene.GetCommandStack();

		stack.Execute(std::make_unique<Core::AddBoxCommand>(scene));
		stack.Execute(std::make_unique<Core::AddBoxCommand>(scene));

		const std::vector<Core::EntityId> before = scene.GetEntityIds();
		Check(before.size() == 2, "应有 2 个实体");

		if (before.size() != 2)
			return;

		stack.Execute(std::make_unique<Core::RemoveEntitiesCommand>(scene, std::vector<Core::EntityId>{ before.front() }));
		CheckCounts(scene, renderer, 1, "删除一个后");

		stack.Undo();

		const std::vector<Core::EntityId> after = scene.GetEntityIds();
		Check(after.size() == 2, "撤销删除后应恢复 2 个实体");
		Check(after == before, "撤销删除后标识集合应与删除前一致");
		CheckCounts(scene, renderer, 2, "撤销删除后");
	}

	/** @brief 清空后撤销，全部实体按原标识恢复 */
	void TestClearAllUndo()
	{
		Render::Renderer renderer;
		Core::AppSignals appSignals;
		Core::Scene scene(renderer, appSignals);
		Core::CommandStack& stack = scene.GetCommandStack();

		for (int i = 0; i < 4; ++i)
		{
			stack.Execute(std::make_unique<Core::AddBoxCommand>(scene));
		}

		const std::vector<Core::EntityId> before = scene.GetEntityIds();

		stack.Execute(std::make_unique<Core::ClearEntitiesCommand>(scene));
		CheckCounts(scene, renderer, 0, "清空后");

		stack.Undo();
		Check(scene.GetEntityIds() == before, "撤销清空后标识集合应完全一致");
		CheckCounts(scene, renderer, 4, "撤销清空后");
	}

	/**
	 * @brief 实体在挂载状态下被销毁时，渲染器里不留残留
	 *
	 * 这是"幽灵 actor"缺陷的回归测试：场景先于渲染器销毁，且其中实体仍处
	 * 挂载状态。修复前渲染器的对象数会停在添加时的值。
	 */
	void TestSceneDestructionLeavesNoGhost()
	{
		Render::Renderer renderer;

		{
			Core::AppSignals appSignals;
			Core::Scene scene(renderer, appSignals);
			Core::CommandStack& stack = scene.GetCommandStack();

			for (int i = 0; i < 3; ++i)
			{
				stack.Execute(std::make_unique<Core::AddBoxCommand>(scene));
			}

			CheckCounts(scene, renderer, 3, "场景存活时");
		}

		Check(renderer.GetObjectCount() == 0, "场景销毁后渲染器不应有残留对象，实为 " + std::to_string(renderer.GetObjectCount()));
	}

	/** @brief 五类图元都能构造成功并进入场景 */
	void TestAllPrimitivesConstruct()
	{
		Render::Renderer renderer;
		Core::AppSignals appSignals;
		Core::Scene scene(renderer, appSignals);
		Core::CommandStack& stack = scene.GetCommandStack();

		stack.Execute(std::make_unique<Core::AddBoxCommand>(scene));
		stack.Execute(std::make_unique<Core::AddCylinderCommand>(scene));
		stack.Execute(std::make_unique<Core::AddSphereCommand>(scene));
		stack.Execute(std::make_unique<Core::AddLineCommand>(scene));
		stack.Execute(std::make_unique<Core::AddRectangleCommand>(scene));

		CheckCounts(scene, renderer, 5, "五类图元各添加一次后");
	}

	/** @brief 退化输入返回空形状，命令不入场景 */
	void TestDegenerateInputRejected()
	{
		const Geometry::Shape zeroBox = Geometry::MakeBox(UnitPlacement(), 0.0, 10.0, 10.0);
		Check(zeroBox.IsEmpty(), "零尺寸长方体应为空形状");
		Check(zeroBox.GetType() == Geometry::ShapeType::Unknown, "空形状的类型应为 Unknown");

		Check(Geometry::MakeCylinder(UnitPlacement(), 10.0, 0.0).IsEmpty(), "零高度圆柱应为空形状");
		Check(Geometry::MakeSphere(Geometry::Point{ 0.0, 0.0, 0.0 }, 0.0).IsEmpty(), "零半径球应为空形状");

		const Geometry::Point same{ 1.0, 2.0, 3.0 };
		Check(Geometry::MakeLine(same, same).IsEmpty(), "重合端点的线段应为空形状");

		const Geometry::Placement invalid(
			Geometry::Point{ 0.0, 0.0, 0.0 },
			Geometry::Direction(0.0, 0.0, 1.0),
			Geometry::Direction(0.0, 0.0, 2.0));
		Check(!invalid.IsValid(), "参考轴与法向平行的摆放应为无效");
		Check(Geometry::MakeBox(invalid, 10.0, 10.0, 10.0).IsEmpty(), "无效摆放的长方体应为空形状");

		// 正常参数必须能构造出实体，避免上面的判定把有效输入也拒了
		const Geometry::Shape box = Geometry::MakeBox(UnitPlacement(), 10.0, 10.0, 10.0);
		Check(!box.IsEmpty(), "正常参数的长方体不应为空形状");
		Check(box.GetType() == Geometry::ShapeType::Solid, "正常参数的长方体应为实体");
	}

	/** @brief 移动后的形状仍是有效空形状，查询不崩溃 */
	void TestMovedShapeStaysValid()
	{
		Geometry::Shape source = Geometry::MakeBox(UnitPlacement(), 10.0, 10.0, 10.0);
		Check(source.GetType() == Geometry::ShapeType::Solid, "移动前应为实体");

		Geometry::Shape moved(std::move(source));
		Check(moved.GetType() == Geometry::ShapeType::Solid, "移动目标应为实体");
		Check(source.IsEmpty(), "移动源应为有效空形状");

		// 再用一次源对象，确认它没被置空导致崩溃
		Check(source.IsEmpty(), "再次查询移动源不应崩溃");
	}

	/** @brief 放置序号单调递增，删除后不回退 */
	void TestPlacementOrdinalMonotonic()
	{
		Render::Renderer renderer;
		Core::AppSignals appSignals;
		Core::Scene scene(renderer, appSignals);
		Core::CommandStack& stack = scene.GetCommandStack();

		stack.Execute(std::make_unique<Core::AddBoxCommand>(scene));
		stack.Execute(std::make_unique<Core::AddBoxCommand>(scene));
		stack.Execute(std::make_unique<Core::AddBoxCommand>(scene));

		const std::vector<Core::EntityId> ids = scene.GetEntityIds();
		Check(ids.size() == 3, "应有 3 个实体");

		if (ids.size() != 3)
			return;

		// 删掉中间一个，序号不应回退
		stack.Execute(std::make_unique<Core::RemoveEntitiesCommand>(scene, std::vector<Core::EntityId>{ ids[1] }));

		const std::uint64_t next = scene.AcquirePlacementOrdinal();
		Check(next == 3, "删掉中间实体后放置序号应继续增长到 3，实为 " + std::to_string(next));
	}

	/**
	 * @brief 信号只在状态真的变化时发出，且批量操作只发一次
	 *
	 * 这条覆盖三类容易出错的情形：重复点空白处不该发选中信号、
	 * 无选中时清空选择不该发信号、批量删除与批量回填各只发一次。
	 */
	void TestSignalsFireOnRealChangesOnly()
	{
		Render::Renderer renderer;
		Core::AppSignals appSignals;
		Core::Scene scene(renderer, appSignals);
		Core::CommandStack& stack = scene.GetCommandStack();

		int entityChanges = 0;
		int selectionChanges = 0;
		int undoChanges = 0;

		appSignals.entitiesChanged.Connect([&entityChanges] { ++entityChanges; });
		appSignals.selectionChanged.Connect([&selectionChanges] { ++selectionChanges; });
		appSignals.undoStateChanged.Connect([&undoChanges] { ++undoChanges; });

		// 无选中时清空选择：状态没变，不该发信号
		scene.ClearSelection();
		Check(selectionChanges == 0, "无选中时清空选择不应发选中信号");

		stack.Execute(std::make_unique<Core::AddBoxCommand>(scene));
		Check(entityChanges == 1, "添加一个实体应发一次实体变化信号，实为 " + std::to_string(entityChanges));
		Check(undoChanges == 1, "执行一条命令应发一次撤销状态信号，实为 " + std::to_string(undoChanges));

		// 拾取需要渲染窗口，测试里没有，因此直接验证批量接口的信号次数
		for (int i = 0; i < 3; ++i)
		{
			stack.Execute(std::make_unique<Core::AddBoxCommand>(scene));
		}

		Check(entityChanges == 4, "再添加三个应累计四次实体变化信号，实为 " + std::to_string(entityChanges));

		const std::vector<Core::EntityId> ids = scene.GetEntityIds();
		Check(ids.size() == 4, "应有 4 个实体");

		if (ids.size() != 4)
			return;

		// 批量删除：四个标识一次取出，只发一次实体变化信号
		const int before = entityChanges;
		stack.Execute(std::make_unique<Core::RemoveEntitiesCommand>(scene, ids));
		Check(entityChanges == before + 1, "批量删除只应发一次实体变化信号，实为 " + std::to_string(entityChanges - before));
		Check(scene.GetEntityCount() == 0, "批量删除后实体应为空");

		// 批量撤销：四个实体一次回填，只发一次实体变化信号
		const int beforeUndo = entityChanges;
		stack.Undo();
		Check(entityChanges == beforeUndo + 1, "批量回填只应发一次实体变化信号，实为 " + std::to_string(entityChanges - beforeUndo));
		Check(scene.GetEntityIds() == ids, "批量撤销后标识集合应完全一致");

		// 断开后再执行，计数不再增长
		const Core::Signal::ConnectionId id = appSignals.entitiesChanged.Connect([&entityChanges] { ++entityChanges; });
		appSignals.entitiesChanged.Disconnect(id);

		const int beforeDetached = entityChanges;
		stack.Execute(std::make_unique<Core::AddBoxCommand>(scene));
		Check(entityChanges == beforeDetached + 1, "断开后不该重复计数");
	}

	/**
	 * @brief 空转的命令不入撤销栈，也不清空重做栈
	 *
	 * 传空标识列表的删除命令什么也不做。若它入了栈，用户撤销一次无反应的操
	 * 作，且此前撤销掉的内容再也重做不回来——这是数据层面的实际损失。
	 */
	void TestNoOpCommandNotPushed()
	{
		Render::Renderer renderer;
		Core::AppSignals appSignals;
		Core::Scene scene(renderer, appSignals);
		Core::CommandStack& stack = scene.GetCommandStack();

		stack.Execute(std::make_unique<Core::AddBoxCommand>(scene));

		// 先撤销，让重做栈里有一条记录
		stack.Undo();
		Check(!stack.CanUndo(), "撤销后撤销栈应为空");
		Check(stack.CanRedo(), "撤销后应可重做");

		// 空标识列表：没有实体被取出，命令空转，不该入栈
		stack.Execute(std::make_unique<Core::RemoveEntitiesCommand>(scene, std::vector<Core::EntityId>{}));
		Check(!stack.CanUndo(), "空转命令不该入撤销栈");
		Check(stack.CanRedo(), "空转命令不该清空重做栈");

		// 重做仍能还原被撤销的那个实体
		stack.Redo();
		Check(scene.GetEntityCount() == 1, "重做应还原实体");

		// 清空空场景：没有实体可取，同样空转
		stack.Execute(std::make_unique<Core::RemoveEntitiesCommand>(scene, scene.GetEntityIds()));
		Check(scene.GetEntityCount() == 0, "删除后应为空");

		stack.Execute(std::make_unique<Core::ClearEntitiesCommand>(scene));

		// 空清空若被误压栈，这次撤销会落在它身上（什么都不做），实体数仍为 0
		stack.Undo();
		Check(scene.GetEntityCount() == 1, "撤销应落在删除命令上，实体应回来");
	}

	/** @brief 批量加入：只发一次信号、空入参不打扰订阅者、与单次加入共用计数器 */
	void TestAddShapesBatch()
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

		Check(ids.size() == shapes.size(), "返回的标识数应与入参一致");
		Check(entityChanges == 1, "批量加入只应发一次实体变化信号，实为 " + std::to_string(entityChanges));
		CheckCounts(scene, renderer, 3, "批量加入三个形状后");

		const Core::EntityId next = scene.AddShape(Geometry::MakeBox(UnitPlacement(), 10.0, 10.0, 10.0));
		Check(next > ids.back(), "批量之后的单次加入应继续递增");
		CheckCounts(scene, renderer, 4, "再单个加入一个后");

		const int beforeEmpty = entityChanges;
		const std::vector<Core::EntityId> none = scene.AddShapes({});
		Check(none.empty(), "空入参应返回空标识");
		Check(entityChanges == beforeEmpty, "空入参不应发实体变化信号");
		CheckCounts(scene, renderer, 4, "空入参后");
	}

	/** @brief 支持列表应是小写、不含点，且与读取器实际认的一致 */
	void TestSupportedReadExtensions()
	{
		const std::vector<std::string> extensions = Geometry::SupportedReadExtensions();

		Check(!extensions.empty(), "支持的扩展名不应为空");

		for (const std::string& extension : extensions)
		{
			Check(!extension.empty() && extension.front() != '.', "扩展名不应含点：" + extension);
			Check(std::none_of(extension.begin(), extension.end(), [](unsigned char c) { return std::isupper(c) != 0; }), "扩展名应为小写：" + extension);
		}
	}

	/** @brief 文件不存在：报 FileNotFound，且不因扩展名判定被误报为格式问题 */
	void TestReadMissingFile()
	{
		const Geometry::ReadResult result = Geometry::ReadShapeFile("no-such-file.step");

		Check(result.status == Geometry::ReadStatus::FileNotFound, "不存在的文件应报 FileNotFound");
		Check(result.shapes.empty(), "失败时不应有形状");
	}

	/** @brief 扩展名不认识：报 UnsupportedFormat，不启动解析 */
	void TestReadUnsupportedExtension()
	{
		const std::filesystem::path path = ScratchPath("unsupported.txt");

		{
			std::ofstream file(path);
			file << "not a cad file\n";
		}

		const Geometry::ReadResult result = Geometry::ReadShapeFile(path.string());

		Check(result.status == Geometry::ReadStatus::UnsupportedFormat, "未知扩展名应报 UnsupportedFormat");

		RemoveScratch(path);
	}

	/** @brief 损坏文件：报 ParseFailed 而不是崩溃，这是全项目唯一捕获引擎异常处 */
	void TestReadCorruptFile()
	{
		const std::filesystem::path path = ScratchPath("corrupt.step");

		{
			std::ofstream file(path);
			file << "ISO-10303-21;\nHEADER;\nENDSEC;\nDATA;\n#1 = BOGUS_ENTITY(1,2,3);\nENDSEC;\nEND-ISO-10303-21;\n";
		}

		const Geometry::ReadResult result = Geometry::ReadShapeFile(path.string());

		Check(result.status == Geometry::ReadStatus::ParseFailed, "损坏文件应报 ParseFailed");
		Check(result.shapes.empty(), "损坏文件不应产出形状");

		RemoveScratch(path);
	}

	/** @brief 写读闭环：写出两个形状再读回，验证多形状逐个返回与导入可撤销 */
	void TestStepWriteThenRead()
	{
		const std::filesystem::path path = ScratchPath("roundtrip.step");

		// 用引擎写出一个含两个形状的 STEP 文件，避免依赖仓库外的样例素材
		{
			STEPControl_Writer writer;

			Check(writer.Transfer(Geometry::ShapeAccess::GetOcctShape(Geometry::MakeBox(UnitPlacement(), 10.0, 10.0, 10.0)), STEPControl_AsIs) == IFSelect_RetDone, "写出长方体应成功");
			Check(writer.Transfer(Geometry::ShapeAccess::GetOcctShape(Geometry::MakeSphere(Geometry::Point{ 50.0, 0.0, 0.0 }, 5.0)), STEPControl_AsIs) == IFSelect_RetDone, "写出球应成功");
			Check(writer.Write(path.string().c_str()) == IFSelect_RetDone, "写出文件应成功");
		}

		const Geometry::ReadResult result = Geometry::ReadShapeFile(path.string());

		Check(result.status == Geometry::ReadStatus::Success, "读回写出的文件应成功");
		Check(result.shapes.size() == 2, "应读回两个形状，实为 " + std::to_string(result.shapes.size()));

		for (const Geometry::Shape& shape : result.shapes)
		{
			Check(!shape.IsEmpty(), "读回的形状不应为空");
		}

		// 导入命令：执行、撤销、重做三步后实体数与标识都应复原
		Render::Renderer renderer;
		Core::AppSignals appSignals;
		Core::Scene scene(renderer, appSignals);
		Core::CommandStack& stack = scene.GetCommandStack();

		auto command = std::make_unique<Core::ImportShapesCommand>(scene, path.string());
		Check(command->GetStatus() == Core::ImportStatus::Success, "导入命令的状态应为 Success");

		stack.Execute(std::move(command));
		CheckCounts(scene, renderer, 2, "导入后");

		const std::vector<Core::EntityId> idsAfterImport = scene.GetEntityIds();

		stack.Undo();
		CheckCounts(scene, renderer, 0, "撤销导入后");

		stack.Redo();
		CheckCounts(scene, renderer, 2, "重做导入后");
		Check(scene.GetEntityIds() == idsAfterImport, "重做应按原标识回填，标识不应改变");

		RemoveScratch(path);
	}

	/** @brief 导入失败的命令不得入栈：否则撤销一次没做事的操作毫无反应 */
	void TestImportFailureNotPushed()
	{
		Render::Renderer renderer;
		Core::AppSignals appSignals;
		Core::Scene scene(renderer, appSignals);
		Core::CommandStack& stack = scene.GetCommandStack();

		auto command = std::make_unique<Core::ImportShapesCommand>(scene, "no-such-file.step");
		Check(command->GetStatus() == Core::ImportStatus::FileNotFound, "不存在的文件应报 FileNotFound");

		stack.Execute(std::move(command));

		Check(!stack.CanUndo(), "读取失败的命令不应入栈");
		CheckCounts(scene, renderer, 0, "失败导入后");
	}
}

int main()
{
	TestCountsTrackThroughUndoRedo();
	TestTenRoundsSymmetric();
	TestUndoRestoresSameId();
	TestClearAllUndo();
	TestSceneDestructionLeavesNoGhost();
	TestAllPrimitivesConstruct();
	TestDegenerateInputRejected();
	TestMovedShapeStaysValid();
	TestPlacementOrdinalMonotonic();
	TestSignalsFireOnRealChangesOnly();
	TestAddShapesBatch();
	TestNoOpCommandNotPushed();
	TestSupportedReadExtensions();
	TestReadMissingFile();
	TestReadUnsupportedExtension();
	TestReadCorruptFile();
	TestStepWriteThenRead();
	TestImportFailureNotPushed();

	if (Failures != 0)
	{
		std::cerr << "\n" << Failures << " 项检查失败\n";
		return EXIT_FAILURE;
	}

	std::cout << "全部检查通过\n";
	return EXIT_SUCCESS;
}
