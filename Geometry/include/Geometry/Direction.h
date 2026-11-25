/*********************************************************************
 * @file Direction.h
 * @brief 三维单位方向
 *********************************************************************/
#pragma once

#include "Geometry/GeometryModule.h"
#include "Geometry/Vector.h"

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

/**
 * @brief 三维单位方向
 *
 * 构造时归一化，因此对象只要有效，长度必定为 1。
 * 零向量无法归一化，此类对象由 IsValid() 报告为无效。
 */
class CADPRACTICE_GEOMETRY_API Direction
{
public:
	/** @brief 构造零方向，IsValid() 为 false */
	Direction();

	/**
	 * @brief 由分量构造，构造时归一化
	 * @param x X 分量
	 * @param y Y 分量
	 * @param z Z 分量
	 */
	Direction(double x, double y, double z);

	/**
	 * @brief 由向量构造，取其方向
	 * @param vector 任意长度的向量
	 */
	explicit Direction(const Vector& vector);

	double X() const;
	double Y() const;
	double Z() const;

	/** @brief 是否为单位向量 */
	bool IsValid() const;

	/** @brief 转成向量 */
	Vector ToVector() const;

private:
	double m_x = 0.0;
	double m_y = 0.0;
	double m_z = 0.0;
};

CADPRACTICE_GEOMETRY_NAMESPACE_END
