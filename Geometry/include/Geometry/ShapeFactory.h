/*********************************************************************
 * @file ShapeFactory.h
 * @brief 几何图元生成入口
 *********************************************************************/
#pragma once

#include "Geometry/GeometryModule.h"
#include "Geometry/Shape.h"

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

/**
 * @brief 生成一个以原点为角点的长方体
 * @param sizeX X 方向尺寸
 * @param sizeY Y 方向尺寸
 * @param sizeZ Z 方向尺寸
 * @return 生成的长方体
 */
CADPRACTICE_GEOMETRY_API Shape MakeBox(double sizeX, double sizeY, double sizeZ);

CADPRACTICE_GEOMETRY_NAMESPACE_END
