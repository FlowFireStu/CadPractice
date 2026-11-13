/*********************************************************************
 * @file Shape.h
 * @brief 几何形状的对外句柄，公共接口不对上层暴露任何几何引擎类型
 *
 * 上层只能通过 ShapeFactory 取得句柄，句柄的构造被限制在 Geometry 内部，
 * 因此包含本头文件的模块无需知道底层用的是哪个几何引擎。
 *********************************************************************/
#pragma once

#include <memory>

#include "Geometry/GeometryModule.h"

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

/** @brief 几何形状句柄 */
class CADPRACTICE_GEOMETRY_API Shape
{
	friend struct ShapeAccess;

public:
	~Shape();

	Shape(const Shape&) = delete;
	Shape& operator=(const Shape&) = delete;
	Shape(Shape&&) noexcept;
	Shape& operator=(Shape&&) noexcept;

private:
	Shape();

private:
	class Impl;

private:
	std::unique_ptr<Impl> pImpl;
};

CADPRACTICE_GEOMETRY_NAMESPACE_END
