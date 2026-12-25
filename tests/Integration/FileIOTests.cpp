#include <cstddef>
#include <filesystem>
#include <fstream>
#include <process.h>
#include <string>
#include <system_error>
#include <vector>

#include <doctest/doctest.h>
#include <BRep_Builder.hxx>
#include <IFSelect_ReturnStatus.hxx>
#include <STEPControl_Writer.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS_Compound.hxx>
#include <TopoDS_Shape.hxx>

#include "Core/AppSignals.h"
#include "Core/Scene.h"
#include "Core/SceneEditor.h"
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
	void CheckCounts(const Core::Scene& scene, const Render::Renderer& renderer, std::size_t expected, const std::string& what)
	{
		CHECK_MESSAGE(scene.GetEntityCount() == expected, (what + "：实体数应为 " + std::to_string(expected) + "，实为 " + std::to_string(scene.GetEntityCount())));
		CHECK_MESSAGE(renderer.GetObjectCount() == expected, (what + "：渲染对象数应为 " + std::to_string(expected) + "，实为 " + std::to_string(renderer.GetObjectCount())));
	}

	class TempDir
	{
	public:
		explicit TempDir(const std::string& name)
			: m_path(std::filesystem::current_path() / "test-scratch" / (name + "-" + std::to_string(_getpid())))
		{
			std::error_code error;
			std::filesystem::create_directories(m_path, error);
			REQUIRE_MESSAGE(!error, ("创建测试临时目录失败：" + m_path.string() + "：" + error.message()));
		}

		TempDir(const TempDir&) = delete;
		TempDir& operator=(const TempDir&) = delete;

		~TempDir()
		{
			std::error_code ignored;
			std::filesystem::remove_all(m_path, ignored);
			// 父目录为空时一并删除
			std::filesystem::remove(m_path.parent_path(), ignored);
		}

		std::filesystem::path File(const std::string& name) const
		{
			return m_path / name;
		}

	private:
		std::filesystem::path m_path;
	};

	Geometry::Placement UnitPlacement()
	{
		const Geometry::Point origin{ 0.0, 0.0, 0.0 };
		const Geometry::Direction normal(0.0, 0.0, 1.0);
		const Geometry::Direction referenceAxis(1.0, 0.0, 0.0);

		return Geometry::Placement(origin, normal, referenceAxis);
	}
}

TEST_CASE("FileIO.ReadMissingFile")
{
	const TempDir dir("FileIO.ReadMissingFile");
	const std::filesystem::path missing = dir.File("no-such-file.step");

	const Geometry::ReadResult result = Geometry::ReadShapeFile(missing.string());

	CHECK_MESSAGE(result.status == Geometry::ReadStatus::FileNotFound, "不存在的文件应报 FileNotFound");
	CHECK_MESSAGE(result.shapes.empty(), "失败时不应有形状");
}

TEST_CASE("FileIO.ReadUnsupportedExtension")
{
	const TempDir dir("FileIO.ReadUnsupportedExtension");
	const std::filesystem::path path = dir.File("unsupported.txt");

	{
		std::ofstream file(path);
		file << "not a cad file\n";
		file.close();
		REQUIRE_MESSAGE(file.good(), ("写入测试文件失败：" + path.string()));
	}

	const Geometry::ReadResult result = Geometry::ReadShapeFile(path.string());

	CHECK_MESSAGE(result.status == Geometry::ReadStatus::UnsupportedFormat, "未知扩展名应报 UnsupportedFormat");
}

TEST_CASE("FileIO.ReadCorruptFile")
{
	const TempDir dir("FileIO.ReadCorruptFile");
	const std::filesystem::path path = dir.File("corrupt.step");

	{
		std::ofstream file(path);
		file << "ISO-10303-21;\nHEADER;\nENDSEC;\nDATA;\n#1 = BOGUS_ENTITY(1,2,3);\nENDSEC;\nEND-ISO-10303-21;\n";
		file.close();
		REQUIRE_MESSAGE(file.good(), ("写入测试文件失败：" + path.string()));
	}

	const Geometry::ReadResult result = Geometry::ReadShapeFile(path.string());

	CHECK_MESSAGE(result.status == Geometry::ReadStatus::ParseFailed, "损坏文件应报 ParseFailed");
	CHECK_MESSAGE(result.shapes.empty(), "损坏文件不应产出形状");
}

TEST_CASE("FileIO.StepWriteThenRead")
{
	const TempDir dir("FileIO.StepWriteThenRead");
	const std::filesystem::path path = dir.File("roundtrip.step");

	{
		STEPControl_Writer writer;

		const Geometry::Shape box = Geometry::MakeBox(UnitPlacement(), 10.0, 10.0, 10.0);
		const TopoDS_Shape& boxShape = Geometry::ShapeAccess::GetOcctShape(box);
		const IFSelect_ReturnStatus boxStatus = writer.Transfer(boxShape, STEPControl_AsIs);
		CHECK_MESSAGE(boxStatus == IFSelect_RetDone, "写出长方体应成功");

		const Geometry::Point sphereCenter{ 50.0, 0.0, 0.0 };
		const Geometry::Shape sphere = Geometry::MakeSphere(sphereCenter, 5.0);
		const TopoDS_Shape& sphereShape = Geometry::ShapeAccess::GetOcctShape(sphere);
		const IFSelect_ReturnStatus sphereStatus = writer.Transfer(sphereShape, STEPControl_AsIs);
		CHECK_MESSAGE(sphereStatus == IFSelect_RetDone, "写出球应成功");
		CHECK_MESSAGE(writer.Write(path.string().c_str()) == IFSelect_RetDone, "写出文件应成功");
	}

	const Geometry::ReadResult result = Geometry::ReadShapeFile(path.string());

	REQUIRE_MESSAGE(result.status == Geometry::ReadStatus::Success, "读回写出的文件应成功");
	REQUIRE_MESSAGE(result.shapes.size() == 2, ("应读回两个形状，实为 " + std::to_string(result.shapes.size())));

	for (const Geometry::Shape& shape : result.shapes)
	{
		CHECK_MESSAGE(!shape.IsEmpty(), "读回的形状不应为空");
	}

	Render::Renderer renderer;
	Core::AppSignals appSignals;
	Core::Scene scene(renderer, appSignals);
	Core::SceneEditor sceneEditor(scene, appSignals);

	REQUIRE(sceneEditor.ImportShapes(path.string()) == Core::ImportStatus::Success);
	CheckCounts(scene, renderer, 2, "导入后");

	const std::vector<Core::EntityId> idsAfterImport = scene.GetEntityIds();

	sceneEditor.Undo();
	CheckCounts(scene, renderer, 0, "撤销导入后");

	sceneEditor.Redo();
	CheckCounts(scene, renderer, 2, "重做导入后");
	CHECK(scene.GetEntityIds() == idsAfterImport);
}

TEST_CASE("FileIO.ImportFailureNotPushed")
{
	Render::Renderer renderer;
	Core::AppSignals appSignals;
	Core::Scene scene(renderer, appSignals);
	Core::SceneEditor sceneEditor(scene, appSignals);

	const TempDir dir("FileIO.ImportFailureNotPushed");
	const std::filesystem::path missing = dir.File("no-such-file.step");

	CHECK(sceneEditor.ImportShapes(missing.string()) == Core::ImportStatus::FileNotFound);

	CHECK(!sceneEditor.CanUndo());
	CheckCounts(scene, renderer, 0, "失败导入后");
}

TEST_CASE("FileIO.CompoundFlattenedToSolids")
{
	const TempDir dir("FileIO.CompoundFlattenedToSolids");
	const std::filesystem::path path = dir.File("compound.step");

	{
		STEPControl_Writer writer;

		const Geometry::Shape box = Geometry::MakeBox(UnitPlacement(), 10.0, 10.0, 10.0);
		const Geometry::Shape sphere = Geometry::MakeSphere(Geometry::Point{ 50.0, 0.0, 0.0 }, 5.0);

		TopoDS_Compound compound;
		BRep_Builder builder;
		builder.MakeCompound(compound);
		builder.Add(compound, Geometry::ShapeAccess::GetOcctShape(box));
		builder.Add(compound, Geometry::ShapeAccess::GetOcctShape(sphere));

		REQUIRE_MESSAGE(writer.Transfer(compound, STEPControl_AsIs) == IFSelect_RetDone, "写出复合体应成功");
		REQUIRE_MESSAGE(writer.Write(path.string().c_str()) == IFSelect_RetDone, "写出文件应成功");
	}

	const Geometry::ReadResult result = Geometry::ReadShapeFile(path.string());

	REQUIRE_MESSAGE(result.status == Geometry::ReadStatus::Success, "读回复合体应成功");
	REQUIRE_MESSAGE(result.shapes.size() == 2, ("复合体应展开为两个体，实为 " + std::to_string(result.shapes.size())));

	for (const Geometry::Shape& shape : result.shapes)
	{
		CHECK_MESSAGE(shape.GetType() == Geometry::ShapeType::Solid, "复合体展开后的形状应为体");
	}
}

TEST_CASE("FileIO.ShellFlattenedToFaces")
{
	const TempDir dir("FileIO.ShellFlattenedToFaces");
	const std::filesystem::path path = dir.File("shell.step");

	{
		STEPControl_Writer writer;

		const Geometry::Shape box = Geometry::MakeBox(UnitPlacement(), 10.0, 10.0, 10.0);
		TopExp_Explorer explorer(Geometry::ShapeAccess::GetOcctShape(box), TopAbs_SHELL);
		REQUIRE_MESSAGE(explorer.More(), "长方体应包含一个壳");

		REQUIRE_MESSAGE(writer.Transfer(explorer.Current(), STEPControl_AsIs) == IFSelect_RetDone, "写出壳应成功");
		REQUIRE_MESSAGE(writer.Write(path.string().c_str()) == IFSelect_RetDone, "写出文件应成功");
	}

	const Geometry::ReadResult result = Geometry::ReadShapeFile(path.string());

	REQUIRE_MESSAGE(result.status == Geometry::ReadStatus::Success, "读回壳应成功");
	REQUIRE_MESSAGE(result.shapes.size() == 6, ("壳应展开为六个面，实为 " + std::to_string(result.shapes.size())));

	for (const Geometry::Shape& shape : result.shapes)
	{
		CHECK_MESSAGE(shape.GetType() == Geometry::ShapeType::Face, "壳展开后的形状应为面");
	}
}
