#include "Geometry/Placement.h"

#include "Geometry/Vector.h"

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

namespace
{
	/** @brief 叉积小于此值时，两轴近乎平行，朝向不可靠 */
	constexpr double MinSine = 1.0e-9;
}

Placement::Placement(const Point& position, const Direction& normal, const Direction& referenceAxis)
	: position(position)
	, zDirection(normal)
{
	if (!normal.IsValid() || !referenceAxis.IsValid())
		return;

	const Vector n = normal.ToVector();
	const Vector r = referenceAxis.ToVector();

	// 参考轴投影到垂直于法向的平面上
	const Vector projected = r - n * r.Dot(n);

	if (projected.IsZero())
		return;

	const Direction axisX(projected);
	const Vector cross = n.Cross(axisX.ToVector());

	if (cross.Length() <= MinSine)
		return;

	const Direction axisY(cross);

	if (!axisY.IsValid())
		return;

	xDirection = axisX;
	yDirection = axisY;
	valid = true;
}

const Point& Placement::Position() const
{
	return position;
}

const Direction& Placement::XDirection() const
{
	return xDirection;
}

const Direction& Placement::YDirection() const
{
	return yDirection;
}

const Direction& Placement::ZDirection() const
{
	return zDirection;
}

bool Placement::IsValid() const
{
	return valid;
}

CADPRACTICE_GEOMETRY_NAMESPACE_END
