#include "ToolWindows/Boolean/CommonPanel.h"

#include "Core/SceneEditor.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

CommonPanel::CommonPanel(Core::SceneEditor& editor, SignalBridge& signal, QWidget* parent)
	: BooleanPanel(editor, signal, parent)
{
	UpdateUi();
}

bool CommonPanel::IsApplyEnabled() const
{
	return !GetTargetIds().empty() && !GetToolIds().empty();
}

bool CommonPanel::ApplyBoolean()
{
	return m_editor.CommonEntities(TargetIdVector(), ToolIdVector(), IsKeepTargets(), IsKeepTools());
}

CADPRACTICE_USERINTERFACE_NAMESPACE_END
