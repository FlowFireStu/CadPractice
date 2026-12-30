/*********************************************************************
 * @file UnionPanel.h
 * @brief 并操作工具内容
 *********************************************************************/
#pragma once

#include "ToolWindows/Boolean/BooleanPanel.h"
#include "UserInterface/UserInterfaceModule.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

/** @brief 并操作面板：只收集目标实体，结果替换目标 */
class UnionPanel : public BooleanPanel
{
	Q_OBJECT

public:
	explicit UnionPanel(Core::SceneEditor& editor, SignalBridge& signal, QWidget* parent = nullptr);
	~UnionPanel() override = default;

protected:
	bool IsApplyEnabled() const override;
	bool ApplyBoolean() override;
};

CADPRACTICE_USERINTERFACE_NAMESPACE_END
