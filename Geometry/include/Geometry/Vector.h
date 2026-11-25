/*********************************************************************
 * @file Vector.h
 * @brief 三维向量与位置位移运算
 *********************************************************************/
#pragma once

#include "Geometry/GeometryModule.h"
#include "Geometry/Point.h"

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

/**
 * @brief 三维向量
 *
 * 与 Point 的分工：Point 表达位置，Vector 表达位移。
 * 与 Direction 的分工：Vector 长度任意，Direction 必定是单位向量。
 */
class CADPRACTICE_GEOMETRY_API Vector
{
public:
	/** @brief 构造零向量 */
	Vector();

	/**
	 * @brief 由分量构造
	 * @param x X 分量
	 * @param y Y 分量
	 * @param z Z 分量
	 */
	Vector(double x, double y, double z);

	/**
	 * @brief 由两点构造，方向从 from 指向 to
	 * @param from 起点
	 * @param to 终点
	 */
	Vector(const Point& from, const Point& to);

	double X() const;
	double Y() const;
	double Z() const;

	/** @brief 取长度 */
	double Length() const;

	/** @brief 长度是否小到无法用于构造 */
	bool IsZero() const;

	/**
	 * @brief 点积
	 * @param other 另一个向量
	 */
	double Dot(const Vector& other) const;

	/**
	 * @brief 叉积
	 * @param other 另一个向量
	 * @return 与两个操作数都垂直的向量
	 */
	Vector Cross(const Vector& other) const;

	Vector operator+(const Vector& other) const;
	Vector operator-(const Vector& other) const;
	Vector operator-() const;
	Vector operator*(double scalar) const;

private:
	double m_x = 0.0;
	double m_y = 0.0;
	double m_z = 0.0;
};

/**
 * @brief 位置沿向量平移
 * @param origin 起始位置
 * @param delta 位移
 * @return 平移后的位置
 */
CADPRACTICE_GEOMETRY_API Point operator+(const Point& origin, const Vector& delta);

/**
 * @brief 位置沿反向向量平移
 * @param origin 起始位置
 * @param delta 位移
 * @return 平移后的位置
 */
CADPRACTICE_GEOMETRY_API Point operator-(const Point& origin, const Vector& delta);

CADPRACTICE_GEOMETRY_NAMESPACE_END
