#include "Geometry/Direction.h"

#include <cmath>

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

Direction::Direction() = default;

Direction::Direction(double x, double y, double z)
{
	const Vector vector(x, y, z);

	// 零向量无法归一化，保持为零，由 IsValid 报告
	if (vector.IsZero())
		return;

	const double length = vector.Length();

	this->x = x / length;
	this->y = y / length;
	this->z = z / length;
}

Direction::Direction(const Vector& vector)
	: Direction(vector.X(), vector.Y(), vector.Z())
{
}

double Direction::X() const
{
	return x;
}

double Direction::Y() const
{
	return y;
}

double Direction::Z() const
{
	return z;
}

bool Direction::IsValid() const
{
	return !Vector(x, y, z).IsZero();
}

Vector Direction::ToVector() const
{
	return Vector(x, y, z);
}

CADPRACTICE_GEOMETRY_NAMESPACE_END
