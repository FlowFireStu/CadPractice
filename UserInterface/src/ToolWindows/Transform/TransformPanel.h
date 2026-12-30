/*********************************************************************
 * @file TransformPanel.h
 * @brief 变换工具内容基类
 *********************************************************************/
#pragma once

#include <set>
#include <vector>

#include "Core/EntityId.h"
#include "ToolWindows/ToolPanel.h"
#include "UserInterface/UserInterfaceModule.h"
#include "ui_TransformPanel.h"

class QGroupBox;

namespace Core
{
class SceneEditor;
}

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

class SignalBridge;

/**
 * @brief 变换工具内容基类
 *
 * 提供目标集合收集、参数区与应用按钮；具体参数控件与变换逻辑由派生类实现。
 */
class TransformPanel : public ToolPanel
{
	Q_OBJECT

public:
	/**
	 * @brief 构造变换内容
	 * @param editor 场景编辑器，只使用不拥有
	 * @param signal 业务信号的 Qt 转发器，只使用不拥有
	 * @param parent 父控件
	 */
	explicit TransformPanel(Core::SceneEditor& editor, SignalBridge& signal, QWidget* parent = nullptr);
	~TransformPanel() override = default;

protected:
	/** @brief 把参数分组插到目标区与应用按钮之间 */
	void SetParameterGroup(QGroupBox* group);

	/**
	 * @brief 对给定整实体目标执行本变换
	 * @param ids 目标实体标识，至少一个
	 */
	virtual void ApplyTransform(const std::vector<Core::EntityId>& ids) = 0;

	Core::SceneEditor& m_editor;

private:
	void OnBtnSelectClicked(bool checked);
	void OnBtnApplyClicked();
	void OnSelectionChanged();
	void OnSelectionModeChanged();
	void UpdateUi();

	Ui::TransformPanelUi ui;
	std::set<Core::EntityId> m_targetIds;
	std::set<Core::EntityId> m_lastSelected;
};

CADPRACTICE_USERINTERFACE_NAMESPACE_END
