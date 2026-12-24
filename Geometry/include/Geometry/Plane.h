/*********************************************************************
 * @file Plane.h
 * @brief 三维平面：平面上一点与法向
 *********************************************************************/
#pragma once

#include "Geometry/Direction.h"
#include "Geometry/GeometryModule.h"
#include "Geometry/Point.h"

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

/**
 * @brief 三维平面：平面上一点与法向
 *
 * 法向由 Direction 归一化。零方向产生无效对象，由 IsValid() 报告。
 */
class CADPRACTICE_GEOMETRY_API Plane
{
public:
	/**
	 * @brief 构造平面
	 * @param origin 平面上一点
	 * @param normal 平面法向，不必是单位向量；零向量无效
	 */
	Plane(const Point& origin, const Direction& normal);

	/** @brief 取平面上一点 */
	const Point& Origin() const;

	/** @brief 取平面法向，单位向量 */
	const Direction& Normal() const;

	/** @brief 法向是否可用 */
	bool IsValid() const;

private:
	Point m_origin;
	Direction m_normal;
};

CADPRACTICE_GEOMETRY_NAMESPACE_END
