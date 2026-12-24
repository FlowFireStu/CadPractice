/*********************************************************************
 * @file Transform.h
 * @brief 对已有形状做几何变换
 *********************************************************************/
#pragma once

#include "Geometry/Direction.h"
#include "Geometry/GeometryModule.h"
#include "Geometry/Plane.h"
#include "Geometry/Point.h"
#include "Geometry/Shape.h"
#include "Geometry/Vector.h"

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

/**
 * @brief 平移形状
 * @param shape 原形状，不修改
 * @param delta 世界坐标位移
 * @return 平移后的新形状；原形状为空或位移为零时返回原形状
 */
CADPRACTICE_GEOMETRY_API Shape Translate(const Shape& shape, const Vector& delta);

/**
 * @brief 旋转形状
 * @param shape 原形状，不修改
 * @param axisPoint 旋转轴上一点
 * @param axisDirection 旋转轴方向，不必是单位向量；零向量无效
 * @param angleRadians 旋转角度，单位为弧度，正向按右手定则
 * @return 旋转后的新形状；原形状为空、角度为零或轴方向无效时返回原形状
 */
CADPRACTICE_GEOMETRY_API Shape Rotate(const Shape& shape, const Point& axisPoint, const Direction& axisDirection, double angleRadians);

/**
 * @brief 镜像形状
 * @param shape 原形状，不修改
 * @param plane 镜像平面，法向无效时原样返回
 * @return 镜像后的新形状；原形状为空或平面无效时返回原形状
 */
CADPRACTICE_GEOMETRY_API Shape Mirror(const Shape& shape, const Plane& plane);

CADPRACTICE_GEOMETRY_NAMESPACE_END
