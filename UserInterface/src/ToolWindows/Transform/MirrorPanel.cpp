#include "ToolWindows/Transform/MirrorPanel.h"

#include <QFormLayout>
#include <QGroupBox>

#include "Core/SceneEditor.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

MirrorPanel::MirrorPanel(Core::SceneEditor& editor, SignalBridge& signal, QWidget* parent)
	: TransformPanel(editor, signal, parent)
{
	auto* group = new QGroupBox(tr("参数"), this);
	auto* form = new QFormLayout(group);
	ParameterFields fields(form, this);
	m_planePoint = fields.AddPointField(tr("平面过点"));
	m_planeNormal = fields.AddPointField(tr("平面法向"), Core::Point3D{ 0.0, 0.0, 1.0 });
	SetParameterGroup(group);
}

void MirrorPanel::ApplyTransform(const std::vector<Core::EntityId>& ids)
{
	const Core::Point3D point = m_planePoint.Value();
	const Core::Point3D normal = m_planeNormal.Value();
	const Core::Plane3D plane{ point, Core::Vector3D{ normal.x, normal.y, normal.z } };
	m_editor.MirrorEntities(ids, plane);
}

CADPRACTICE_USERINTERFACE_NAMESPACE_END
