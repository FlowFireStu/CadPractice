/*********************************************************************
 * @file ControllerModule.h
 * @brief Controller 模块的命名空间与导出宏定义
 *********************************************************************/
#pragma once

// 跨平台导出宏
#ifdef _WIN32
#	ifdef CADPRACTICE_CONTROLLER_BUILD
#		define CADPRACTICE_CONTROLLER_API __declspec(dllexport)
#	else
#		define CADPRACTICE_CONTROLLER_API __declspec(dllimport)
#	endif
#else
#	define CADPRACTICE_CONTROLLER_API
#endif

// 命名空间宏，便于后续整体更改模块命名空间
#define CADPRACTICE_CONTROLLER_NAMESPACE_BEGIN namespace Controller {
#define CADPRACTICE_CONTROLLER_NAMESPACE_END }
#define CADPRACTICE_CONTROLLER_NAMESPACE_USING using namespace Controller
