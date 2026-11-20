/*********************************************************************
 * @file ShapeFactory.h
 * @brief 几何图元生成入口
 *********************************************************************/
#pragma once

#include "Geometry/GeometryModule.h"
#include "Geometry/Point.h"
#include "Geometry/Shape.h"

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

/**
 * @brief 生成一个以给定位置为角点的长方体
 * @param corner 最小角点位置
 * @param sizeX X 方向尺寸
 * @param sizeY Y 方向尺寸
 * @param sizeZ Z 方向尺寸
 * @return 生成的长方体
 */
CADPRACTICE_GEOMETRY_API Shape MakeBox(const Point& corner, double sizeX, double sizeY, double sizeZ);

CADPRACTICE_GEOMETRY_NAMESPACE_END
