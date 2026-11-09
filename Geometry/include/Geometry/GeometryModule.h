/*********************************************************************
 * @file GeometryModule.h
 * @brief Geometry 模块的命名空间与导出宏定义
 *********************************************************************/
#pragma once

// 跨平台导出宏
#ifdef _WIN32
#	ifdef CADPRACTICE_GEOMETRY_BUILD
#		define CADPRACTICE_GEOMETRY_API __declspec(dllexport)
#	else
#		define CADPRACTICE_GEOMETRY_API __declspec(dllimport)
#	endif
#else
#	define CADPRACTICE_GEOMETRY_API
#endif

// 命名空间宏，便于后续整体更改模块命名空间
#define CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN namespace Geometry {
#define CADPRACTICE_GEOMETRY_NAMESPACE_END }
#define CADPRACTICE_GEOMETRY_NAMESPACE_USING using namespace Geometry
