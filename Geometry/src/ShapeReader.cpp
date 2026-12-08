#include "Geometry/ShapeReader.h"

#include <algorithm>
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

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

namespace
{
	/** @brief 支持的扩展名，读取器分派与对外列表共用这一份 */
	const std::vector<std::string>& ReadExtensions()
	{
		static const std::vector<std::string> extensions{"step", "stp", "iges", "igs"};

		return extensions;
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

	bool IsStepExtension(const std::string& extension)
	{
		return extension == "step" || extension == "stp";
	}

	/**
	 * @brief 从已读入的读取器逐个取出顶层根
	 *
	 * 一个文件可含多个顶层根，逐个返回才能让文件里的多个形状各自成为实体。
	 * 引擎的 Shape(num) 从 1 开始编号。
	 */
	std::vector<Shape> CollectShapes(const XSControl_Reader& reader)
	{
		std::vector<Shape> shapes;
		const int count = reader.NbShapes();

		for (int index = 1; index <= count; ++index)
		{
			const TopoDS_Shape& root = reader.Shape(index);

			if (root.IsNull())
				continue;

			shapes.push_back(ShapeAccess::CreateShape(root));
		}

		return shapes;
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
	const std::vector<std::string> supportedExtensions = SupportedReadExtensions();

	if (std::find(supportedExtensions.begin(), supportedExtensions.end(), extension) == supportedExtensions.end())
		return ReadResult{ReadStatus::UnsupportedFormat, {}};

	if (IsStepExtension(extension))
		return ReadWith<STEPControl_Reader>(path);

	return ReadWith<IGESControl_Reader>(path);
}

std::vector<std::string> SupportedReadExtensions()
{
	return ReadExtensions();
}

CADPRACTICE_GEOMETRY_NAMESPACE_END
