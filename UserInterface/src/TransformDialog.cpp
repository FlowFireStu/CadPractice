#include "TransformDialog.h"

#include <QDoubleSpinBox>

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

namespace
{
	constexpr double Pi = 3.14159265358979323846;
	constexpr double DegreesToRadians = Pi / 180.0;
}

TranslateDialog::TranslateDialog(QWidget* parent)
	: ParameterDialog(tr("平移选中的几何体"), parent)
{
	m_delta = AddPointField(tr("位移"), Core::Point3D{});
}

Core::Vector3D TranslateDialog::Delta() const
{
	const Core::Point3D value = m_delta.Value();
	return Core::Vector3D{ value.x, value.y, value.z };
}

RotateDialog::RotateDialog(QWidget* parent)
	: ParameterDialog(tr("旋转选中的几何体"), parent)
{
	m_axisPoint = AddPointField(tr("轴心"), Core::Point3D{});
	m_axisDirection = AddPointField(tr("轴方向"), Core::Point3D{ 0.0, 0.0, 1.0 });
	m_angle = AddScalar(tr("角度（度）"), 0.0);
}

Core::Rotation3D RotateDialog::Rotation() const
{
	const Core::Point3D axisPoint = m_axisPoint.Value();
	const Core::Point3D direction = m_axisDirection.Value();
	const double degrees = m_angle == nullptr ? 0.0 : m_angle->value();
	const Core::Vector3D axisDirection{ direction.x, direction.y, direction.z };
	const double angleRadians = degrees * DegreesToRadians;

	return Core::Rotation3D{ axisPoint, axisDirection, angleRadians };
}

MirrorDialog::MirrorDialog(QWidget* parent)
	: ParameterDialog(tr("镜像选中的几何体"), parent)
{
	m_planePoint = AddPointField(tr("平面过点"), Core::Point3D{});
	m_planeNormal = AddPointField(tr("平面法向"), Core::Point3D{ 0.0, 0.0, 1.0 });
}

Core::Plane3D MirrorDialog::Plane() const
{
	const Core::Point3D point = m_planePoint.Value();
	const Core::Point3D normal = m_planeNormal.Value();
	const Core::Vector3D planeNormal{ normal.x, normal.y, normal.z };

	return Core::Plane3D{ point, planeNormal };
}

CADPRACTICE_USERINTERFACE_NAMESPACE_END
