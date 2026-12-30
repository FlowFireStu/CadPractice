/*********************************************************************
 * @file ToolPanel.h
 * @brief 非模态工具窗口内容的公共基类
 *********************************************************************/
#pragma once

#include <QWidget>

#include "UserInterface/UserInterfaceModule.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

/**
 * @brief 工具窗口内容的公共基类
 *
 * 只提供统一的提交信号；具体控件与业务接线由派生类完成。
 */
class ToolPanel : public QWidget
{
	Q_OBJECT

public:
	explicit ToolPanel(QWidget* parent = nullptr);
	~ToolPanel() override = default;

signals:
	/** @brief 已提交一次应用请求；工具窗口据此关闭 */
	void applied();
};

CADPRACTICE_USERINTERFACE_NAMESPACE_END
