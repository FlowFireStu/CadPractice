#include "ToolWindows/Boolean/CutPanel.h"

#include "Core/SceneEditor.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

CutPanel::CutPanel(Core::SceneEditor& editor, SignalBridge& signal, QWidget* parent)
	: BooleanPanel(editor, signal, parent)
{
	SetKeepTargetVisible(false);
	UpdateUi();
}

bool CutPanel::IsApplyEnabled() const
{
	return !GetTargetIds().empty() && !GetToolIds().empty();
}

bool CutPanel::ApplyBoolean()
{
	return m_editor.CutEntities(TargetIdVector(), ToolIdVector(), IsKeepTools());
}

CADPRACTICE_USERINTERFACE_NAMESPACE_END
