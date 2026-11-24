/*********************************************************************
 * @file PrimitiveFactory.h
 * @brief 几何图元构造入口
 *********************************************************************/
#pragma once

#include "Geometry/Direction.h"
#include "Geometry/GeometryModule.h"
#include "Geometry/Placement.h"
#include "Geometry/Point.h"
#include "Geometry/Shape.h"

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

/**
 * @brief 生成一个长方体
 * @param placement 摆放，位置为最小角点，尺寸沿其 X/Y/Z 轴
 * @param sizeX 沿 X 轴的尺寸
 * @param sizeY 沿 Y 轴的尺寸
 * @param sizeZ 沿 Z 轴的尺寸
 * @return 长方体；参数退化时为空形状
 */
CADPRACTICE_GEOMETRY_API Shape MakeBox(const Placement& placement, double sizeX, double sizeY, double sizeZ);

/**
 * @brief 生成一个圆柱
 * @param placement 摆放，位置为底面圆心，轴向沿其 Z 轴
 * @param radius 底面半径
 * @param height 高度
 * @return 圆柱；参数退化时为空形状
 */
CADPRACTICE_GEOMETRY_API Shape MakeCylinder(const Placement& placement, double radius, double height);

/**
 * @brief 生成一个球
 * @param center 球心
 * @param radius 半径
 * @return 球；参数退化时为空形状
 */
CADPRACTICE_GEOMETRY_API Shape MakeSphere(const Point& center, double radius);

/**
 * @brief 生成一条线段
 * @param from 起点
 * @param to 终点
 * @return 线段；两点重合时为空形状
 */
CADPRACTICE_GEOMETRY_API Shape MakeLine(const Point& from, const Point& to);

/**
 * @brief 生成一个矩形
 * @param placement 摆放，位置为最小角点，矩形位于其 XY 平面内
 * @param sizeX 沿 X 轴的尺寸
 * @param sizeY 沿 Y 轴的尺寸
 * @return 矩形；参数退化时为空形状
 */
CADPRACTICE_GEOMETRY_API Shape MakeRectangle(const Placement& placement, double sizeX, double sizeY);

CADPRACTICE_GEOMETRY_NAMESPACE_END
