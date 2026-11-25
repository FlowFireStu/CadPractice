/*********************************************************************
 * @file Placement.h
 * @brief 三维摆放：位置与朝向
 *********************************************************************/
#pragma once

#include "Geometry/Direction.h"
#include "Geometry/GeometryModule.h"
#include "Geometry/Point.h"

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

/**
 * @brief 三维摆放：位置 + 正交朝向
 *
 * 由位置、法向与面内参考轴确定。构造时把参考轴正交化，因此传入的参考轴
 * 不必与法向垂直。
 *
 * 退化输入（法向为零、参考轴为零、参考轴与法向平行）产生无效对象，
 * 由 IsValid() 报告。
 */
class CADPRACTICE_GEOMETRY_API Placement
{
public:
	/**
	 * @brief 构造摆放
	 * @param position 位置
	 * @param normal 法向，即 Z 轴方向
	 * @param referenceAxis 面内参考轴，决定绕法向的旋转
	 */
	Placement(const Point& position, const Direction& normal, const Direction& referenceAxis);

	const Point& Position() const;

	/** @brief 取 X 轴方向，与法向垂直的单位向量 */
	const Direction& XDirection() const;

	/** @brief 取 Y 轴方向 */
	const Direction& YDirection() const;

	/** @brief 取 Z 轴方向，即法向 */
	const Direction& ZDirection() const;

	/** @brief 三根轴是否都可用 */
	bool IsValid() const;

private:
	Point m_position;
	Direction m_xDirection;
	Direction m_yDirection;
	Direction m_zDirection;
	bool m_valid = false;
};

CADPRACTICE_GEOMETRY_NAMESPACE_END
