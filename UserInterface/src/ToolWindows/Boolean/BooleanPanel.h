/*********************************************************************
 * @file BooleanPanel.h
 * @brief 布尔工具内容公共基类
 *********************************************************************/
#pragma once

#include <set>
#include <vector>

#include "Core/EntityId.h"
#include "ToolWindows/ToolPanel.h"
#include "UserInterface/UserInterfaceModule.h"
#include "ui_BooleanPanel.h"

namespace Core
{
class SceneEditor;
}

class QAbstractButton;
class QButtonGroup;

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

class SignalBridge;

/**
 * @brief 布尔工具内容公共基类
 *
 * 公共布局由 BooleanPanel.ui 描述；负责收集目标与工具集合，具体运算由派生类实现。
 */
class BooleanPanel : public ToolPanel
{
	Q_OBJECT

public:
	explicit BooleanPanel(Core::SceneEditor& editor, SignalBridge& signal, QWidget* parent = nullptr);
	~BooleanPanel() override = default;

protected:
	/** @brief 显示或隐藏工具行 */
	void SetToolVisible(bool visible);

	/** @brief 显示或隐藏目标保留复选框 */
	void SetKeepTargetVisible(bool visible);

	/** @brief 显示或隐藏工具保留复选框 */
	void SetKeepToolVisible(bool visible);

	/** @brief 目标保留复选框是否勾选 */
	bool IsKeepTargets() const;

	/** @brief 工具保留复选框是否勾选 */
	bool IsKeepTools() const;

	/** @brief 目标实体集合 */
	const std::set<Core::EntityId>& GetTargetIds() const;

	/** @brief 工具实体集合 */
	const std::set<Core::EntityId>& GetToolIds() const;

	/** @brief 目标实体列表，按标识升序 */
	std::vector<Core::EntityId> TargetIdVector() const;

	/** @brief 工具实体列表，按标识升序 */
	std::vector<Core::EntityId> ToolIdVector() const;

	/** @brief 刷新数量标签与应用按钮 */
	void UpdateUi();

	/** @brief 当前集合是否允许应用 */
	virtual bool IsApplyEnabled() const = 0;

	/** @brief 执行布尔运算，返回结果是否已加入场景 */
	virtual bool ApplyBoolean() = 0;

	Core::SceneEditor& m_editor;

private:
	void OnSelectionButtonClicked(QAbstractButton* button);
	void OnBtnApplyClicked();
	void OnSelectionChanged();
	void OnSelectionModeChanged();

	Ui::BooleanPanelUi ui;
	QButtonGroup* m_buttonGroup = nullptr;
	std::set<Core::EntityId> m_targetIds;
	std::set<Core::EntityId> m_toolIds;
	std::set<Core::EntityId> m_lastSelected;
};

CADPRACTICE_USERINTERFACE_NAMESPACE_END
