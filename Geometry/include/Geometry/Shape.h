/*********************************************************************
 * @file Shape.h
 * @brief 几何形状的对外句柄，公共接口不对上层暴露任何几何引擎类型
 *
 * 上层只能通过 ShapeFactory 取得句柄，句柄的构造被限制在 Geometry 内部，
 * 因此包含本头文件的模块无需知道底层用的是哪个几何引擎。
 *
 * 不同图元不通过继承区分：底层几何引擎本身就以「单一形状句柄 + 类型枚举」
 * 表达点/线/面，此处沿用同一模型，形状是可按值复制与传递的轻量句柄。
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
	Unknown     //!< 未知
};

/** @brief 几何形状句柄 */
class CADPRACTICE_GEOMETRY_API Shape
{
	friend struct ShapeAccess;

public:
	~Shape();

	Shape(const Shape& other);
	Shape& operator=(const Shape& other);

	/**
	 * @brief 移动构造
	 * @param other 源对象，移动后保留为有效的空形状
	 */
	Shape(Shape&& other) noexcept;

	/**
	 * @brief 移动赋值
	 * @param other 源对象，移动后保留为有效的空形状
	 * @return 自身引用
	 */
	Shape& operator=(Shape&& other) noexcept;

	/**
	 * @brief 取形状类型
	 * @return 形状类型
	 */
	ShapeType GetType() const;

private:
	Shape();

	class Impl;
	std::unique_ptr<Impl> pImpl;
};

CADPRACTICE_GEOMETRY_NAMESPACE_END
