/*********************************************************************
 * @file Boolean.h
 * @brief 布尔运算：并、差、交
 *********************************************************************/
#pragma once

#include <vector>

#include "Geometry/GeometryModule.h"
#include "Geometry/Shape.h"

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

/**
 * @brief 求并：把一组形状合并为一个结果
 * @param objects 参与求并的形状，空列表或全为空形状时返回空列表
 * @return 结果形状列表，按基本形状展开
 */
CADPRACTICE_GEOMETRY_API std::vector<Shape> Fuse(const std::vector<Shape>& objects);

/**
 * @brief 求差：objects 组减去 tools 组
 * @param objects 被减的形状组，不可为空
 * @param tools 减去的形状组，不可为空
 * @return 结果形状列表；参数为空、运算失败或结果为空时返回空列表
 */
CADPRACTICE_GEOMETRY_API std::vector<Shape> Cut(const std::vector<Shape>& objects, const std::vector<Shape>& tools);

/**
 * @brief 求交：objects 组与 tools 组的公共部分
 * @param objects 参与求交的形状组，不可为空
 * @param tools 参与求交的形状组，不可为空
 * @return 结果形状列表；参数为空、运算失败或结果为空时返回空列表
 */
CADPRACTICE_GEOMETRY_API std::vector<Shape> Common(const std::vector<Shape>& objects, const std::vector<Shape>& tools);

CADPRACTICE_GEOMETRY_NAMESPACE_END
