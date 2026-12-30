#include "ToolWindows/Boolean/UnionPanel.h"

#include "Core/SceneEditor.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

UnionPanel::UnionPanel(Core::SceneEditor& editor, SignalBridge& signal, QWidget* parent)
	: BooleanPanel(editor, signal, parent)
{
	SetKeepTargetVisible(false);
	SetToolVisible(false);
	UpdateUi();
}

bool UnionPanel::IsApplyEnabled() const
{
	return GetTargetIds().size() >= 2;
}

bool UnionPanel::ApplyBoolean()
{
	return m_editor.FuseEntities(TargetIdVector());
}

CADPRACTICE_USERINTERFACE_NAMESPACE_END
