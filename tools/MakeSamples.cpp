/*********************************************************************
 * @file MakeSamples.cpp
 * @brief 生成测试用的几何文件，仅供人工验收使用
 *
 * 用引擎的写入器造几个 STEP / IGES 样例，避免依赖外部素材。
 * 该程序不属于产品，不参与 ctest。
 *********************************************************************/

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include <BRepAlgoAPI_Fuse.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>
#include <IFSelect_ReturnStatus.hxx>
#include <IGESControl_Writer.hxx>
#include <STEPControl_Writer.hxx>
#include <TopoDS_Shape.hxx>
#include <gp_Ax2.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>

namespace
{
	/** @brief 写出 STEP 文件，成功时打印一行 */
	bool WriteStep(const TopoDS_Shape& shape, const std::string& path)
	{
		STEPControl_Writer writer;

		if (writer.Transfer(shape, STEPControl_AsIs) != IFSelect_RetDone)
		{
			std::cerr << "转写失败：" << path << '\n';

			return false;
		}

		if (writer.Write(path.c_str()) != IFSelect_RetDone)
		{
			std::cerr << "写出失败：" << path << '\n';

			return false;
		}

		std::cout << "已生成 " << path << '\n';

		return true;
	}

	/** @brief 写出 IGES 文件 */
	bool WriteIges(const TopoDS_Shape& shape, const std::string& path)
	{
		IGESControl_Writer writer;

		if (!writer.AddShape(shape))
		{
			std::cerr << "添加形状失败：" << path << '\n';

			return false;
		}

		writer.ComputeModel();

		if (!writer.Write(path.c_str()))
		{
			std::cerr << "写出失败：" << path << '\n';

			return false;
		}

		std::cout << "已生成 " << path << '\n';

		return true;
	}

	/** @brief 按位置放一个长方体 */
	TopoDS_Shape BoxAt(double x, double y, double z, double size)
	{
		const gp_Pnt origin(x, y, z);
		const gp_Dir normal(0.0, 0.0, 1.0);
		const gp_Dir referenceAxis(1.0, 0.0, 0.0);
		const gp_Ax2 frame(origin, normal, referenceAxis);

		return BRepPrimAPI_MakeBox(frame, size, size, size).Shape();
	}
}

int main(int argc, char** argv)
{
	const std::string directory = argc > 1 ? argv[1] : ".";

	// 1. 单个长方体：最短路径，验证基本读入
	const TopoDS_Shape box = BoxAt(0.0, 0.0, 0.0, 100.0);
	WriteStep(box, directory + "/sample-box.step");

	// 2. 三个分开的实体：验证"一个文件产生多个形状"
	{
		STEPControl_Writer writer;

		const TopoDS_Shape firstBox = BoxAt(0.0, 0.0, 0.0, 100.0);
		const TopoDS_Shape secondBox = BoxAt(200.0, 0.0, 0.0, 100.0);
		const TopoDS_Shape thirdBox = BoxAt(400.0, 0.0, 0.0, 100.0);
		writer.Transfer(firstBox, STEPControl_AsIs);
		writer.Transfer(secondBox, STEPControl_AsIs);
		writer.Transfer(thirdBox, STEPControl_AsIs);
		writer.Write((directory + "/sample-three-boxes.step").c_str());

		std::cout << "已生成 " << directory << "/sample-three-boxes.step\n";
	}

	// 3. 多种图元混合：长方体 + 圆柱 + 球
	{
		STEPControl_Writer writer;

		const TopoDS_Shape mixedBox = BoxAt(0.0, 0.0, 0.0, 100.0);
		writer.Transfer(mixedBox, STEPControl_AsIs);

		const gp_Pnt cylinderOrigin(200.0, 0.0, 0.0);
		const gp_Dir zDirection(0.0, 0.0, 1.0);
		const gp_Ax2 cylinderFrame(cylinderOrigin, zDirection);
		BRepPrimAPI_MakeCylinder cylinder(cylinderFrame, 40.0, 100.0);
		writer.Transfer(cylinder.Shape(), STEPControl_AsIs);

		const gp_Pnt sphereCenter(400.0, 0.0, 50.0);
		BRepPrimAPI_MakeSphere sphere(sphereCenter, 50.0);
		writer.Transfer(sphere.Shape(), STEPControl_AsIs);
		writer.Write((directory + "/sample-mixed.step").c_str());

		std::cout << "已生成 " << directory << "/sample-mixed.step\n";
	}

	// 4. 布尔结果：两个长方体并成一个复合体，验证复合体的读入
	{
		const TopoDS_Shape firstBox = BoxAt(0.0, 0.0, 0.0, 100.0);
		const TopoDS_Shape secondBox = BoxAt(50.0, 0.0, 0.0, 100.0);
		BRepAlgoAPI_Fuse fuse(firstBox, secondBox);
		const TopoDS_Shape fused = fuse.Shape();

		WriteStep(fused, directory + "/sample-fused.step");
	}

	// 5. IGES 格式：验证另一种读取器
	{
		const gp_Pnt cylinderOrigin(0.0, 0.0, 0.0);
		const gp_Dir zDirection(0.0, 0.0, 1.0);
		const gp_Ax2 cylinderFrame(cylinderOrigin, zDirection);
		BRepPrimAPI_MakeCylinder cylinder(cylinderFrame, 30.0, 80.0);

		WriteIges(cylinder.Shape(), directory + "/sample-cylinder.iges");
	}

	// 6. 坏文件：内容损坏，验证失败提示
	{
		const std::string path = directory + "/sample-corrupt.step";

		if (FILE* file = nullptr; fopen_s(&file, path.c_str(), "wb") == 0 && file != nullptr)
		{
			const char* broken = "ISO-10303-21;\nHEADER;\nENDSEC;\nDATA;\n#1 = NOT_A_REAL_ENTITY(1,2,3);\nENDSEC;\nEND-ISO-10303-21;\n";

			fputs(broken, file);
			fclose(file);

			std::cout << "已生成 " << path << "（故意损坏）\n";
		}
	}

	// 7. 非几何文件：验证"格式不支持"提示
	{
		const std::string path = directory + "/sample-not-geometry.txt";

		if (FILE* file = nullptr; fopen_s(&file, path.c_str(), "wb") == 0 && file != nullptr)
		{
			fputs("this is not a cad file\n", file);
			fclose(file);

			std::cout << "已生成 " << path << "（非几何文件）\n";
		}
	}

	return EXIT_SUCCESS;
}
