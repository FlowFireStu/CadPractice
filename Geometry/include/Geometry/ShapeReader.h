/*********************************************************************
 * @file ShapeReader.h
 * @brief 从文件读入几何形状，公共接口不暴露几何引擎类型
 *********************************************************************/
#pragma once

#include <string>
#include <vector>

#include "Geometry/GeometryModule.h"
#include "Geometry/Shape.h"

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

/** @brief 文件读取结果的状态 */
enum class ReadStatus
{
	Success,           //!< 读入成功，shapes 非空
	FileNotFound,      //!< 文件不存在或不可读
	UnsupportedFormat, //!< 扩展名不在支持范围内
	ParseFailed        //!< 引擎解析失败，或读入后没有任何顶层形状
};

/** @brief 文件读取结果 */
struct ReadResult
{
	ReadStatus status = ReadStatus::ParseFailed;

	//! 读入的形状，仅在 status 为 Success 时有值
	std::vector<Shape> shapes;
};

/**
 * @brief 读入一个几何文件，按扩展名选择读取器
 *
 * 判定顺序为存在性、扩展名、解析：前两关不过时不启动引擎解析。
 * 文件内的顶层根逐个返回，一个文件因此可产生多个形状。
 *
 * @param path 文件路径
 * @return 读取结果，失败时 shapes 为空
 */
CADPRACTICE_GEOMETRY_API ReadResult ReadShapeFile(const std::string& path);

/**
 * @brief 取支持读入的扩展名，均为小写、不含点
 *
 * 供调用方拼装文件对话框的过滤器，使格式列表只有一个出处。
 *
 * @return 扩展名列表
 */
CADPRACTICE_GEOMETRY_API std::vector<std::string> SupportedReadExtensions();

CADPRACTICE_GEOMETRY_NAMESPACE_END
