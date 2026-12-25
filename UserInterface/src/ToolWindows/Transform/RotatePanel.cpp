#include "ToolWindows/Transform/RotatePanel.h"

#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>

#include "Core/SceneEditor.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

namespace
{
	constexpr double Pi = 3.14159265358979323846;
	constexpr double DegreesToRadians = Pi / 180.0;
}

RotatePanel::RotatePanel(Core::SceneEditor& editor, SignalBridge& signal, QWidget* parent)
	: TransformPanel(editor, signal, parent)
{
	auto* group = new QGroupBox(tr("参数"), this);
	auto* form = new QFormLayout(group);
	ParameterFields fields(form, this);
	m_axisPoint = fields.AddPointField(tr("轴心"));
	m_axisDirection = fields.AddPointField(tr("轴方向"), Core::Point3D{ 0.0, 0.0, 1.0 });
	m_angle = fields.AddScalar(tr("角度（度）"), 0.0);
	SetParameterGroup(group);
}

void RotatePanel::ApplyTransform(const std::vector<Core::EntityId>& ids)
{
	const Core::Point3D axisPoint = m_axisPoint.Value();
	const Core::Point3D direction = m_axisDirection.Value();
	const double degrees = m_angle == nullptr ? 0.0 : m_angle->value();
	const Core::Vector3D axisDirection{ direction.x, direction.y, direction.z };
	const Core::Rotation3D rotation{ axisPoint, axisDirection, degrees * DegreesToRadians };
	m_editor.RotateEntities(ids, rotation);
}

CADPRACTICE_USERINTERFACE_NAMESPACE_END
