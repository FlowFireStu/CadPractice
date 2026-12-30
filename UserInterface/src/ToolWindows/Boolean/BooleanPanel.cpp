#include "ToolWindows/Boolean/BooleanPanel.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QCheckBox>
#include <QGroupBox>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVariant>

#include "Core/EntitySummary.h"
#include "Core/SceneEditor.h"
#include "Core/SelectionMode.h"
#include "Helpers/SignalBridge.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

namespace
{
	constexpr const char* strSelectionMode = "selectionMode";

	std::set<Core::EntityId> SelectedIds(const Core::SceneEditor& editor)
	{
		std::set<Core::EntityId> ids;

		for (const Core::EntitySummary& summary : editor.GetSelectedEntitySummaries())
		{
			ids.insert(summary.id);
		}

		return ids;
	}
}

BooleanPanel::BooleanPanel(Core::SceneEditor& editor, SignalBridge& signal, QWidget* parent)
	: ToolPanel(parent)
	, m_editor(editor)
	, m_buttonGroup(new QButtonGroup(this))
{
	ui.setupUi(this);
	ui.mainLayout->setAlignment(ui.btnApply, Qt::AlignRight);

	m_buttonGroup->setExclusive(false);
	m_buttonGroup->addButton(ui.btnSelectTarget);
	m_buttonGroup->addButton(ui.btnSelectTool);
	ui.btnSelectTarget->setProperty(strSelectionMode, static_cast<int>(Core::SelectionMode::Shape));
	ui.btnSelectTool->setProperty(strSelectionMode, static_cast<int>(Core::SelectionMode::Shape));

	m_lastSelected = SelectedIds(m_editor);
	m_targetIds = m_lastSelected;

	connect(m_buttonGroup, &QButtonGroup::buttonClicked, this, &BooleanPanel::OnSelectionButtonClicked);
	connect(ui.btnApply, &QPushButton::clicked, this, &BooleanPanel::OnBtnApplyClicked);
	connect(&signal, &SignalBridge::selectionChanged, this, &BooleanPanel::OnSelectionChanged);
	connect(&signal, &SignalBridge::selectionModeChanged, this, &BooleanPanel::OnSelectionModeChanged);
}

void BooleanPanel::SetToolVisible(bool visible)
{
	ui.toolGroup->setVisible(visible);
}

void BooleanPanel::SetKeepTargetVisible(bool visible)
{
	ui.chkKeepTarget->setVisible(visible);
}

void BooleanPanel::SetKeepToolVisible(bool visible)
{
	ui.chkKeepTool->setVisible(visible);
}

bool BooleanPanel::IsKeepTargets() const
{
	return ui.chkKeepTarget->isChecked();
}

bool BooleanPanel::IsKeepTools() const
{
	return ui.chkKeepTool->isChecked();
}

const std::set<Core::EntityId>& BooleanPanel::GetTargetIds() const
{
	return m_targetIds;
}

const std::set<Core::EntityId>& BooleanPanel::GetToolIds() const
{
	return m_toolIds;
}

std::vector<Core::EntityId> BooleanPanel::TargetIdVector() const
{
	return std::vector<Core::EntityId>(m_targetIds.begin(), m_targetIds.end());
}

std::vector<Core::EntityId> BooleanPanel::ToolIdVector() const
{
	return std::vector<Core::EntityId>(m_toolIds.begin(), m_toolIds.end());
}

void BooleanPanel::UpdateUi()
{
	ui.labelTargetCount->setText(tr("%1 个").arg(static_cast<qulonglong>(m_targetIds.size())));
	ui.labelToolCount->setText(tr("%1 个").arg(static_cast<qulonglong>(m_toolIds.size())));
	ui.btnApply->setEnabled(IsApplyEnabled());
}

void BooleanPanel::OnSelectionButtonClicked(QAbstractButton* button)
{
	if (!button->isChecked())
	{
		m_editor.SetSelectionMode(Core::SelectionMode::None);
		return;
	}

	for (QAbstractButton* other : m_buttonGroup->buttons())
	{
		if (other != button)
		{
			other->setChecked(false);
		}
	}

	const int iMode = button->property(strSelectionMode).toInt();
	const Core::SelectionMode mode = static_cast<Core::SelectionMode>(iMode);
	m_editor.SetSelectionMode(mode);
}

void BooleanPanel::OnBtnApplyClicked()
{
	if (!IsApplyEnabled())
		return;

	if (!ApplyBoolean())
	{
		QMessageBox::warning(this, tr("布尔运算"), tr("未产生结果，请检查所选实体。"));
		return;
	}

	emit applied();
}

void BooleanPanel::OnSelectionChanged()
{
	const std::set<Core::EntityId> current = SelectedIds(m_editor);

	for (const Core::EntityId id : m_lastSelected)
	{
		if (current.count(id) == 0)
		{
			m_targetIds.erase(id);
			m_toolIds.erase(id);
		}
	}

	const bool selectingTarget = ui.btnSelectTarget->isChecked();
	const bool selectingTool = ui.btnSelectTool->isChecked();

	for (const Core::EntityId id : current)
	{
		if (m_lastSelected.count(id) != 0)
			continue;

		if (selectingTarget)
			m_targetIds.insert(id);
		else if (selectingTool)
			m_toolIds.insert(id);
	}

	m_lastSelected = current;
	UpdateUi();
}

void BooleanPanel::OnSelectionModeChanged()
{
	const Core::SelectionMode currentMode = m_editor.GetSelectionMode();
	for (QAbstractButton* button : m_buttonGroup->buttons())
	{
		const int iMode = button->property(strSelectionMode).toInt();
		const Core::SelectionMode mode = static_cast<Core::SelectionMode>(iMode);
		if (mode != currentMode)
		{
			button->setChecked(false);
		}
	}
}

CADPRACTICE_USERINTERFACE_NAMESPACE_END
