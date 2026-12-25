#include "TransformPanel.h"

#include <QSignalBlocker>
#include <QVBoxLayout>

#include "Core/EntitySummary.h"
#include "Core/SceneEditor.h"
#include "Core/SelectionMode.h"
#include "Helpers/SignalBridge.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

TransformPanel::TransformPanel(Core::SceneEditor& editor, SignalBridge& signal, QWidget* parent)
	: QWidget(parent)
	, m_editor(editor)
{
	ui.setupUi(this);
	ui.mainLayout->setAlignment(ui.btnApply, Qt::AlignRight);
	ui.labelCount->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

	connect(ui.btnSelect, &QPushButton::toggled, this, &TransformPanel::OnBtnSelectClicked);
	connect(ui.btnApply, &QPushButton::clicked, this, &TransformPanel::OnBtnApplyClicked);
	connect(&signal, &SignalBridge::selectionChanged, this, &TransformPanel::OnSelectionChanged);
	connect(&signal, &SignalBridge::selectionModeChanged, this, &TransformPanel::OnSelectionModeChanged);

	OnSelectionModeChanged();
	OnSelectionChanged();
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
	const std::vector<Core::EntitySummary> selected = m_editor.GetSelectedEntitySummaries();
	if (selected.empty())
		return;

	std::vector<Core::EntityId> ids;
	ids.reserve(selected.size());
	for (const Core::EntitySummary& summary : selected)
	{
		ids.push_back(summary.id);
	}

	ApplyTransform(ids);
	emit applied();
}

void TransformPanel::OnSelectionChanged()
{
	const std::vector<Core::EntitySummary> selected = m_editor.GetSelectedEntitySummaries();

	ui.labelCount->setText(tr("已选 %1 个").arg(static_cast<qulonglong>(selected.size())));
	ui.btnApply->setEnabled(!selected.empty());
}

void TransformPanel::OnSelectionModeChanged()
{
	const bool selecting = m_editor.GetSelectionMode() == Core::SelectionMode::Shape;

	// 外部模式变化同步按钮时不能反过来再改选择模式
	const QSignalBlocker blocker(ui.btnSelect);
	ui.btnSelect->setChecked(selecting);
}

CADPRACTICE_USERINTERFACE_NAMESPACE_END
