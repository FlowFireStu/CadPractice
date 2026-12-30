/*********************************************************************
 * @file ShapeDecomposition.h
 * @brief 把复合结构展开为基本形状
 *********************************************************************/
#pragma once

#include <vector>

#include "Geometry/GeometryModule.h"
#include "Geometry/Shape.h"

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

/**
 * @brief 把形状展开为基本形状
 *
 * 点、边、面、体保留，复合体、壳、线框等结构继续遍历其子形状；
 * 同一个底层子形状只取一次。
 *
 * @param shape 待展开的形状，空形状返回空列表
 * @return 基本形状列表
 */
CADPRACTICE_GEOMETRY_API std::vector<Shape> DecomposeShapes(const Shape& shape);

/**
 * @brief 批量展开形状并去重
 *
 * 规则同单形状版本，去重范围覆盖全部输入。
 *
 * @param shapes 待展开的形状列表，空形状跳过
 * @return 基本形状列表
 */
CADPRACTICE_GEOMETRY_API std::vector<Shape> DecomposeShapes(const std::vector<Shape>& shapes);

CADPRACTICE_GEOMETRY_NAMESPACE_END
