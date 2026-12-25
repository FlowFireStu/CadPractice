/*********************************************************************
 * @file TransformPanel.h
 * @brief 变换工具内容基类
 *********************************************************************/
#pragma once

#include <vector>

#include <QWidget>

#include "Core/EntityId.h"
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
 * 负责各变换共用的部分：目标选择按钮、已选数量、应用按钮与提交信号；
 * 自己订阅业务信号刷新目标数量与选择模式，具体参数控件与应用逻辑由派生类实现。
 */
class TransformPanel : public QWidget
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

signals:
	/** @brief 已提交一次应用请求；工具窗口据此关闭 */
	void applied();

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

	Ui::TransformPanelUi ui;
};

CADPRACTICE_USERINTERFACE_NAMESPACE_END
