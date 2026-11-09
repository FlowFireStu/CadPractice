/*********************************************************************
 * @file Shape.h
 * @brief 几何形状的对外句柄，内部以 PImpl 封装 OCCT 的 TopoDS_Shape
 *********************************************************************/
#pragma once

#include <memory>

#include "Geometry/GeometryModule.h"

class TopoDS_Shape;

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

/** @brief 几何形状句柄 */
class CADPRACTICE_GEOMETRY_API Shape
{
public:
	explicit Shape(const TopoDS_Shape& occtShape);
	~Shape();

	Shape(const Shape&) = delete;
	Shape& operator=(const Shape&) = delete;
	Shape(Shape&&) noexcept;
	Shape& operator=(Shape&&) noexcept;

	/**
	 * @brief 取内部 OCCT 形状
	 * @return OCCT 形状引用，生命周期与本对象一致
	 */
	const TopoDS_Shape& GetOcctShape() const;

private:
	class Impl;

private:
	std::unique_ptr<Impl> pImpl;
};

CADPRACTICE_GEOMETRY_NAMESPACE_END
