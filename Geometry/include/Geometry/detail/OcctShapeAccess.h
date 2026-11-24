/*********************************************************************
 * @file detail/OcctShapeAccess.h
 * @brief 几何引擎访问入口，供下游模块在自身实现内部取用底层 OCCT 形状
 *
 * 本头文件不属于 Geometry 的稳定公共接口：它会把第三方类型带到编译边界上，
 * 只有确实需要与几何引擎直接打交道的模块才应包含它。放在 detail/ 下正是
 * 为了让包含语句本身就能看出"这是受控泄漏点"。
 *********************************************************************/
#pragma once

#include "Geometry/GeometryModule.h"
#include "Geometry/Shape.h"

class TopoDS_Shape;

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

/** @brief 几何引擎访问入口 */
struct CADPRACTICE_GEOMETRY_API ShapeAccess
{
	/**
	 * @brief 由引擎形状创建句柄
	 * @param occtShape OCCT 形状
	 * @return 新句柄
	 */
	static Shape CreateShape(const TopoDS_Shape& occtShape);

	/**
	 * @brief 取句柄内部的引擎形状
	 * @param shape 形状句柄
	 * @return OCCT 形状引用，生命周期与 shape 一致
	 */
	static const TopoDS_Shape& GetOcctShape(const Shape& shape);
};

CADPRACTICE_GEOMETRY_NAMESPACE_END
