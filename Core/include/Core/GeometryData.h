/*********************************************************************
 * @file GeometryData.h
 * @brief 跨层传递的几何数据，只装数据、不含行为
 *********************************************************************/
#pragma once

#include "Core/CoreModule.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

/** @brief 三维坐标 */
struct Point3D
{
	double x = 0.0;
	double y = 0.0;
	double z = 0.0;
};

/** @brief 三维尺寸 */
struct Size3D
{
	double x = 0.0;
	double y = 0.0;
	double z = 0.0;
};

/** @brief 三维矢量 */
struct Vector3D
{
	double x = 0.0;
	double y = 0.0;
	double z = 0.0;
};

/** @brief 三维旋转参数，角度单位为弧度 */
struct Rotation3D
{
	Point3D axisPoint;
	Vector3D axisDirection;
	double angleRadians = 0.0;
};

/** @brief 三维平面：平面上一点与法向 */
struct Plane3D
{
	Point3D point;
	Vector3D normal;
};

CADPRACTICE_CORE_NAMESPACE_END
