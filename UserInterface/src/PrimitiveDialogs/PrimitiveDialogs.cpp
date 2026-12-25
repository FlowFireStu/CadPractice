#include "PrimitiveDialogs.h"

#include <QDoubleSpinBox>

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

namespace
{
	constexpr double DefaultBoxSize = 100.0;
	constexpr double DefaultCylinderRadius = 50.0;
	constexpr double DefaultCylinderHeight = 100.0;
	constexpr double DefaultSphereRadius = 50.0;
	constexpr double DefaultLineLength = 100.0;
	constexpr double DefaultRectangleSize = 100.0;
}

BoxDialog::BoxDialog(QWidget* parent)
	: ParameterDialog(tr("添加长方体"), parent)
{
	m_anchor = AddPointField(tr("角点"), Core::Point3D{});
	const Core::Size3D defaultSize{ DefaultBoxSize, DefaultBoxSize, DefaultBoxSize };
	m_size = AddSizeField(defaultSize);
}

Core::Point3D BoxDialog::Anchor() const
{
	return m_anchor.Value();
}

Core::Size3D BoxDialog::Size() const
{
	return m_size.Value();
}

CylinderDialog::CylinderDialog(QWidget* parent)
	: ParameterDialog(tr("添加圆柱"), parent)
{
	m_anchor = AddPointField(tr("底面圆心"), Core::Point3D{});
	m_radius = AddScalar(tr("半径"), DefaultCylinderRadius, true);
	m_height = AddScalar(tr("高度"), DefaultCylinderHeight, true);
}

Core::Point3D CylinderDialog::Anchor() const
{
	return m_anchor.Value();
}

double CylinderDialog::Radius() const
{
	return m_radius->value();
}

double CylinderDialog::Height() const
{
	return m_height->value();
}

SphereDialog::SphereDialog(QWidget* parent)
	: ParameterDialog(tr("添加球"), parent)
{
	const Core::Point3D defaultCenter{ 0.0, 0.0, DefaultSphereRadius };
	m_center = AddPointField(tr("球心"), defaultCenter);
	m_radius = AddScalar(tr("半径"), DefaultSphereRadius, true);
}

Core::Point3D SphereDialog::Center() const
{
	return m_center.Value();
}

double SphereDialog::Radius() const
{
	return m_radius->value();
}

LineDialog::LineDialog(QWidget* parent)
	: ParameterDialog(tr("添加线段"), parent)
{
	m_from = AddPointField(tr("起点"), Core::Point3D{});
	const Core::Point3D defaultEnd{ DefaultLineLength, 0.0, 0.0 };
	m_to = AddPointField(tr("终点"), defaultEnd);
}

Core::Point3D LineDialog::From() const
{
	return m_from.Value();
}

Core::Point3D LineDialog::To() const
{
	return m_to.Value();
}

RectangleDialog::RectangleDialog(QWidget* parent)
	: ParameterDialog(tr("添加矩形"), parent)
{
	m_anchor = AddPointField(tr("角点"), Core::Point3D{});
	m_sizeX = AddScalar(tr("尺寸 X"), DefaultRectangleSize, true);
	m_sizeY = AddScalar(tr("尺寸 Y"), DefaultRectangleSize, true);
}

Core::Point3D RectangleDialog::Anchor() const
{
	return m_anchor.Value();
}

double RectangleDialog::SizeX() const
{
	return m_sizeX->value();
}

double RectangleDialog::SizeY() const
{
	return m_sizeY->value();
}

CADPRACTICE_USERINTERFACE_NAMESPACE_END
