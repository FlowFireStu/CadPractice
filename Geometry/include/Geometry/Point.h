/*********************************************************************
 * @file Point.h
 * @brief 三维位置，跨模块传递坐标用的契约类型
 *
 * 这是纯数值类型，不含任何几何引擎类型：坐标的表示方式由本项目决定，
 * 引擎坐标只在本模块实现内部转换。因此它不需要 PImpl，可以直接按值传递。
 *
 * 注意：它只表达"位置"，不表达"方向"。方向需要归一化等不变量，
 * 等真的有调用方时再单独定义。
 *********************************************************************/
#pragma once

#include "Geometry/GeometryModule.h"

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

/** @brief 三维位置 */
struct Point
{
	double x = 0.0;
	double y = 0.0;
	double z = 0.0;
};

CADPRACTICE_GEOMETRY_NAMESPACE_END
