/*********************************************************************
 * @file MainWindow.h
 * @brief 主窗口，承载渲染视图
 *********************************************************************/
#pragma once

#include <memory>

#include <QMainWindow>

#include "UserInterface/UserInterfaceModule.h"

namespace Core
{
class AppController;
}

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindowUi; };
QT_END_NAMESPACE

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

/** @brief 主窗口 */
class CADPRACTICE_USERINTERFACE_API MainWindow : public QMainWindow
{
	Q_OBJECT

public:
	/**
	 * @brief 构造主窗口，内部自建组装根
	 * @param parent 父窗口
	 */
	explicit MainWindow(QWidget* parent = nullptr);

	/**
	 * @brief 构造主窗口，与调用方共享组装根
	 * @param controller 应用控制器
	 * @param parent 父窗口
	 */
	explicit MainWindow(std::shared_ptr<Core::AppController> controller, QWidget* parent = nullptr);
	~MainWindow() override;

private:
	class Impl;
	std::unique_ptr<Ui::MainWindowUi> m_ui;
	std::shared_ptr<Impl> m_impl;
};

CADPRACTICE_USERINTERFACE_NAMESPACE_END
