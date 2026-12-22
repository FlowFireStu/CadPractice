/*********************************************************************
 * @file Transform.h
 * @brief 对已有形状做几何变换
 *********************************************************************/
#pragma once

#include "Geometry/GeometryModule.h"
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

CADPRACTICE_GEOMETRY_NAMESPACE_END
