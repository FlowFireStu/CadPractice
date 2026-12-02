/*********************************************************************
 * @file Shape.h
 * @brief 几何形状句柄，公共接口不暴露几何引擎类型
 *********************************************************************/
#pragma once

#include <memory>

#include "Geometry/GeometryModule.h"

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

/** @brief 几何形状类型 */
enum class ShapeType
{
	Compound,   //!< 复合体
	CompSolid,  //!< 复合实体
	Solid,      //!< 实体
	Shell,      //!< 壳
	Face,       //!< 面
	Wire,       //!< 线框
	Edge,       //!< 边
	Vertex,     //!< 顶点
	Unknown     //!< 未知：引擎返回了未映射的枚举值
};

/**
 * @brief 几何形状句柄
 *
 * 只能经工厂构造。拷贝只增加引擎的引用计数，不复制几何数据，
 * 因此可按值传递与保存。
 *
 * 移动后源对象被重建为空形状，继续使用不会崩溃。
 */
class CADPRACTICE_GEOMETRY_API Shape
{
	friend struct ShapeAccess;

public:
	~Shape();

	Shape(const Shape& other);
	Shape& operator=(const Shape& other);
	Shape(Shape&& other) noexcept;
	Shape& operator=(Shape&& other) noexcept;

	/** @brief 是否为空形状 */
	bool IsEmpty() const;

	/** @brief 取形状类型；空形状返回 Unknown */
	ShapeType GetType() const;

private:
	Shape();

	class Impl;
	std::unique_ptr<Impl> m_impl;
};

CADPRACTICE_GEOMETRY_NAMESPACE_END
