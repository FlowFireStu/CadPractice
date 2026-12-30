#include "TransformPanel.h"

#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "Core/EntitySummary.h"
#include "Core/SceneEditor.h"
#include "Core/SelectionMode.h"
#include "Helpers/SignalBridge.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

namespace
{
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

TransformPanel::TransformPanel(Core::SceneEditor& editor, SignalBridge& signal, QWidget* parent)
	: ToolPanel(parent)
	, m_editor(editor)
{
	ui.setupUi(this);
	ui.mainLayout->setAlignment(ui.btnApply, Qt::AlignRight);

	m_lastSelected = SelectedIds(m_editor);
	m_targetIds = m_lastSelected;

	connect(ui.btnSelect, &QPushButton::clicked, this, &TransformPanel::OnBtnSelectClicked);
	connect(ui.btnApply, &QPushButton::clicked, this, &TransformPanel::OnBtnApplyClicked);
	connect(&signal, &SignalBridge::selectionChanged, this, &TransformPanel::OnSelectionChanged);
	connect(&signal, &SignalBridge::selectionModeChanged, this, &TransformPanel::OnSelectionModeChanged);

	UpdateUi();
}

void TransformPanel::SetParameterGroup(QGroupBox* group)
{
	const int index = ui.mainLayout->indexOf(ui.btnApply);
	ui.mainLayout->insertWidget(index < 0 ? ui.mainLayout->count() : index, group);
}

void TransformPanel::OnBtnSelectClicked(bool checked)
{
	m_editor.SetSelectionMode(checked ? Core::SelectionMode::Shape : Core::SelectionMode::None);
}

void TransformPanel::OnBtnApplyClicked()
{
	const std::vector<Core::EntityId> ids(m_targetIds.begin(), m_targetIds.end());
	if (ids.empty())
		return;

	ApplyTransform(ids);
	emit applied();
}

void TransformPanel::OnSelectionChanged()
{
	const std::set<Core::EntityId> current = SelectedIds(m_editor);

	for (const Core::EntityId id : m_lastSelected)
	{
		if (current.count(id) == 0)
		{
			m_targetIds.erase(id);
		}
	}

	if (ui.btnSelect->isChecked())
	{
		for (const Core::EntityId id : current)
		{
			if (m_lastSelected.count(id) == 0)
				m_targetIds.insert(id);
		}
	}

	m_lastSelected = current;
	UpdateUi();
}

void TransformPanel::OnSelectionModeChanged()
{
	ui.btnSelect->setChecked(m_editor.GetSelectionMode() == Core::SelectionMode::Shape);
}

void TransformPanel::UpdateUi()
{
	ui.labelCount->setText(tr("已选 %1 个").arg(static_cast<qulonglong>(m_targetIds.size())));
	ui.btnApply->setEnabled(!m_targetIds.empty());
}

CADPRACTICE_USERINTERFACE_NAMESPACE_END
