/*********************************************************************
 * @file UserInterfaceModule.h
 * @brief UserInterface 模块的命名空间与导出宏定义
 *********************************************************************/
#pragma once

// 跨平台导出宏
#ifdef _WIN32
#	ifdef CADPRACTICE_USERINTERFACE_BUILD
#		define CADPRACTICE_USERINTERFACE_API __declspec(dllexport)
#	else
#		define CADPRACTICE_USERINTERFACE_API __declspec(dllimport)
#	endif
#else
#	define CADPRACTICE_USERINTERFACE_API
#endif

// 命名空间宏，便于后续整体更改模块命名空间
#define CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN namespace UserInterface {
#define CADPRACTICE_USERINTERFACE_NAMESPACE_END }
#define CADPRACTICE_USERINTERFACE_NAMESPACE_USING using namespace UserInterface
