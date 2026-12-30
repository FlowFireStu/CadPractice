/*********************************************************************
 * @file CutPanel.h
 * @brief 差操作工具内容
 *********************************************************************/
#pragma once

#include "ToolWindows/Boolean/BooleanPanel.h"
#include "UserInterface/UserInterfaceModule.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

/** @brief 差操作面板：收集目标与工具，工具可选保留 */
class CutPanel : public BooleanPanel
{
	Q_OBJECT

public:
	explicit CutPanel(Core::SceneEditor& editor, SignalBridge& signal, QWidget* parent = nullptr);
	~CutPanel() override = default;

protected:
	bool IsApplyEnabled() const override;
	bool ApplyBoolean() override;
};

CADPRACTICE_USERINTERFACE_NAMESPACE_END
