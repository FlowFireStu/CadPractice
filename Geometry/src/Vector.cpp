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
	: x(x)
	, y(y)
	, z(z)
{
}

Vector::Vector(const Point& from, const Point& to)
	: x(to.x - from.x)
	, y(to.y - from.y)
	, z(to.z - from.z)
{
}

double Vector::X() const
{
	return x;
}

double Vector::Y() const
{
	return y;
}

double Vector::Z() const
{
	return z;
}

double Vector::Length() const
{
	return std::sqrt(x * x + y * y + z * z);
}

bool Vector::IsZero() const
{
	return Length() <= MinLength;
}

double Vector::Dot(const Vector& other) const
{
	return x * other.x + y * other.y + z * other.z;
}

Vector Vector::Cross(const Vector& other) const
{
	return Vector(
		y * other.z - z * other.y,
		z * other.x - x * other.z,
		x * other.y - y * other.x);
}

Vector Vector::operator+(const Vector& other) const
{
	return Vector(x + other.x, y + other.y, z + other.z);
}

Vector Vector::operator-(const Vector& other) const
{
	return Vector(x - other.x, y - other.y, z - other.z);
}

Vector Vector::operator-() const
{
	return Vector(-x, -y, -z);
}

Vector Vector::operator*(double scalar) const
{
	return Vector(x * scalar, y * scalar, z * scalar);
}

Point operator+(const Point& origin, const Vector& delta)
{
	return Point{
		origin.x + delta.X(),
		origin.y + delta.Y(),
		origin.z + delta.Z()
	};
}

Point operator-(const Point& origin, const Vector& delta)
{
	return Point{
		origin.x - delta.X(),
		origin.y - delta.Y(),
		origin.z - delta.Z()
	};
}

CADPRACTICE_GEOMETRY_NAMESPACE_END
