#include "ToolWindows/Transform/TranslatePanel.h"

#include <QFormLayout>
#include <QGroupBox>

#include "Core/SceneEditor.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

TranslatePanel::TranslatePanel(Core::SceneEditor& editor, SignalBridge& signal, QWidget* parent)
	: TransformPanel(editor, signal, parent)
{
	auto* group = new QGroupBox(tr("参数"), this);
	auto* form = new QFormLayout(group);
	ParameterFields fields(form, this);
	m_delta = fields.AddPointField(tr("位移"));
	SetParameterGroup(group);
}

void TranslatePanel::ApplyTransform(const std::vector<Core::EntityId>& ids)
{
	const Core::Point3D delta = m_delta.Value();
	m_editor.TranslateEntities(ids, Core::Vector3D{ delta.x, delta.y, delta.z });
}

CADPRACTICE_USERINTERFACE_NAMESPACE_END
