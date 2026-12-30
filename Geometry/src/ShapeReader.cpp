#include "Geometry/ShapeReader.h"

#include <cctype>
#include <filesystem>
#include <memory>
#include <system_error>

#include <IFSelect_ReturnStatus.hxx>
#include <IGESControl_Reader.hxx>
#include <STEPControl_Reader.hxx>
#include <Standard_Failure.hxx>
#include <TopoDS_Shape.hxx>
#include <XSControl_Reader.hxx>

#include "Geometry/detail/OcctShapeAccess.h"
#include "ShapeDecomposition.h"

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

namespace
{
	/** @brief 按扩展名分派读取器；扩展名不认识时返回 false */
	bool IsStepExtension(const std::string& extension)
	{
		return extension == "step" || extension == "stp";
	}

	bool IsIgesExtension(const std::string& extension)
	{
		return extension == "iges" || extension == "igs";
	}

	std::string ToLowerExtension(const std::filesystem::path& path)
	{
		std::string extension = path.extension().string();

		if (!extension.empty() && extension.front() == '.')
		{
			extension.erase(extension.begin());
		}

		std::transform(
			extension.begin(),
			extension.end(),
			extension.begin(),
			[](unsigned char c) { return static_cast<char>(std::tolower(c)); });

		return extension;
	}

	/**
	 * @brief 从已读入的读取器逐个取出顶层根并展开
	 *
	 * 一个文件可含多个顶层根；根统一交给 DecomposeShapes 展开并去重。
	 * 引擎的 Shape(num) 从 1 开始编号。
	 */
	std::vector<Shape> CollectShapes(const XSControl_Reader& reader)
	{
		std::vector<Shape> roots;
		const int count = reader.NbShapes();

		for (int index = 1; index <= count; ++index)
		{
			const TopoDS_Shape& root = reader.Shape(index);

			if (root.IsNull())
				continue;

			roots.push_back(ShapeAccess::CreateShape(root));
		}

		return DecomposeShapes(roots);
	}

	/**
	 * @brief 用具体读取器读文件并取出形状
	 *
	 * 引擎在文件损坏或版本不支持时会抛异常，而本项目不用异常做常规分支，
	 * 因此这里是全项目唯一捕获引擎异常的地方：转成状态码交给调用方。
	 * 不要因为"项目不用异常"就删掉这段 catch，否则坏文件会直接终止进程。
	 */
	template <typename Reader>
	ReadResult ReadWith(const std::string& path)
	{
		try
		{
			Reader reader;

			if (reader.ReadFile(path.c_str()) != IFSelect_RetDone)
				return ReadResult{ReadStatus::ParseFailed, {}};

			if (reader.TransferRoots() <= 0)
				return ReadResult{ReadStatus::ParseFailed, {}};

			std::vector<Shape> shapes = CollectShapes(reader);

			// 读入成功但没有任何形状，等于一次什么都没做的导入，按失败上报
			if (shapes.empty())
				return ReadResult{ReadStatus::ParseFailed, {}};

			return ReadResult{ReadStatus::Success, std::move(shapes)};
		}
		catch (const Standard_Failure&)
		{
			return ReadResult{ReadStatus::ParseFailed, {}};
		}
	}
}

ReadResult ReadShapeFile(const std::string& path)
{
	// 判定顺序：存在性 → 扩展名 → 解析。前两关不过时不启动引擎解析。
	std::error_code error;

	if (!std::filesystem::is_regular_file(std::filesystem::path(path), error))
		return ReadResult{ReadStatus::FileNotFound, {}};

	const std::string extension = ToLowerExtension(path);

	if (IsStepExtension(extension))
		return ReadWith<STEPControl_Reader>(path);

	if (IsIgesExtension(extension))
		return ReadWith<IGESControl_Reader>(path);

	return ReadResult{ReadStatus::UnsupportedFormat, {}};
}

CADPRACTICE_GEOMETRY_NAMESPACE_END
