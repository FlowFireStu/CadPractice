/*********************************************************************
 * @file CommonPanel.h
 * @brief 交操作工具内容
 *********************************************************************/
#pragma once

#include "ToolWindows/Boolean/BooleanPanel.h"
#include "UserInterface/UserInterfaceModule.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

/** @brief 交操作面板：收集目标与工具，双方均可选保留 */
class CommonPanel : public BooleanPanel
{
	Q_OBJECT

public:
	explicit CommonPanel(Core::SceneEditor& editor, SignalBridge& signal, QWidget* parent = nullptr);
	~CommonPanel() override = default;

protected:
	bool IsApplyEnabled() const override;
	bool ApplyBoolean() override;
};

CADPRACTICE_USERINTERFACE_NAMESPACE_END
