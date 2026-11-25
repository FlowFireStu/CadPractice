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

	m_x = x / length;
	m_y = y / length;
	m_z = z / length;
}

Direction::Direction(const Vector& vector)
	: Direction(vector.X(), vector.Y(), vector.Z())
{
}

double Direction::X() const
{
	return m_x;
}

double Direction::Y() const
{
	return m_y;
}

double Direction::Z() const
{
	return m_z;
}

bool Direction::IsValid() const
{
	return !Vector(m_x, m_y, m_z).IsZero();
}

Vector Direction::ToVector() const
{
	return Vector(m_x, m_y, m_z);
}

CADPRACTICE_GEOMETRY_NAMESPACE_END
