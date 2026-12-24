#include "Geometry/Vector.h"

#include <cmath>

CADPRACTICE_GEOMETRY_NAMESPACE_BEGIN

namespace
{
	/** @brief 长度小于此值即视为零向量 */
	constexpr double MinLength = 1.0e-12;
}

Vector::Vector() = default;

Vector::Vector(double x, double y, double z)
	: m_x(x)
	, m_y(y)
	, m_z(z)
{
}

Vector::Vector(const Point& from, const Point& to)
	: m_x(to.x - from.x)
	, m_y(to.y - from.y)
	, m_z(to.z - from.z)
{
}

double Vector::X() const
{
	return m_x;
}

double Vector::Y() const
{
	return m_y;
}

double Vector::Z() const
{
	return m_z;
}

double Vector::Length() const
{
	return std::sqrt(m_x * m_x + m_y * m_y + m_z * m_z);
}

bool Vector::IsZero() const
{
	return Length() <= MinLength;
}

double Vector::Dot(const Vector& other) const
{
	return m_x * other.m_x + m_y * other.m_y + m_z * other.m_z;
}

Vector Vector::Cross(const Vector& other) const
{
	const double x = m_y * other.m_z - m_z * other.m_y;
	const double y = m_z * other.m_x - m_x * other.m_z;
	const double z = m_x * other.m_y - m_y * other.m_x;

	return Vector(x, y, z);
}

Vector Vector::operator+(const Vector& other) const
{
	return Vector(m_x + other.m_x, m_y + other.m_y, m_z + other.m_z);
}

Vector Vector::operator-(const Vector& other) const
{
	return Vector(m_x - other.m_x, m_y - other.m_y, m_z - other.m_z);
}

Vector Vector::operator-() const
{
	return Vector(-m_x, -m_y, -m_z);
}

Vector Vector::operator*(double scalar) const
{
	return Vector(m_x * scalar, m_y * scalar, m_z * scalar);
}

Point operator+(const Point& origin, const Vector& delta)
{
	const double x = origin.x + delta.X();
	const double y = origin.y + delta.Y();
	const double z = origin.z + delta.Z();

	return Point{ x, y, z };
}

Point operator-(const Point& origin, const Vector& delta)
{
	const double x = origin.x - delta.X();
	const double y = origin.y - delta.Y();
	const double z = origin.z - delta.Z();

	return Point{ x, y, z };
}

CADPRACTICE_GEOMETRY_NAMESPACE_END
