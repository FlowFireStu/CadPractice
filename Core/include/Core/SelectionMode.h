/*********************************************************************
 * @file SelectionMode.h
 * @brief 选择模式，业务层的选择粒度
 *********************************************************************/
#pragma once

#include "Core/CoreModule.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

/**
 * @brief 选择模式
 *
 * 描述"用户此刻想选中什么粒度"，与拾取实现无关。
 * 同一时刻只能处于一种模式：`None` 表示不响应选择。
 */
enum class SelectionMode
{
	None,   //!< 未开启选择
	Vertex, //!< 选点
	Edge,   //!< 选线
	Face,   //!< 选面
	Solid   //!< 选体
};

CADPRACTICE_CORE_NAMESPACE_END
