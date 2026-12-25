/*********************************************************************
 * @file ToolWindow.h
 * @brief 通用浮动工具窗口容器，界面内部使用
 *********************************************************************/
#pragma once

#include <QDialog>

#include "UserInterface/UserInterfaceModule.h"

class QCloseEvent;
class QVBoxLayout;

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

/**
 * @brief 通用浮动工具窗口容器
 *
 * 只提供非模态窗口外壳与内容区，不认识任何业务；关闭即销毁（WA_DeleteOnClose），
 * 由创建方通过 QPointer 跟踪，生命周期由父对象托管。
 */
class ToolWindow final : public QDialog
{
	Q_OBJECT

public:
	/**
	 * @brief 构造工具窗口
	 * @param title 窗口标题
	 * @param parent 父窗口，生命周期由父对象托管
	 */
	explicit ToolWindow(const QString& title, QWidget* parent = nullptr);
	~ToolWindow() override;

	/**
	 * @brief 放入内容控件并接管其所有权
	 * @param content 内容控件；旧内容会被销毁
	 */
	void SetContent(QWidget* content);

private:
	QVBoxLayout* m_layout = nullptr;
	QWidget* m_content = nullptr;
};

CADPRACTICE_USERINTERFACE_NAMESPACE_END
