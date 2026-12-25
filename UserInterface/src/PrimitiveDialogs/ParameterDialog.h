/*********************************************************************
 * @file ParameterDialog.h
 * @brief 参数输入对话框基类，界面内部使用
 *********************************************************************/
#pragma once

#include <QDialog>
#include <QString>

#include "UserInterface/UserInterfaceModule.h"
#include "Helpers/ParameterFields.h"

class QDialogButtonBox;
class QDoubleSpinBox;
class QFormLayout;

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

/**
 * @brief 参数输入对话框基类
 *
 * 提供"标签 + 数值输入框"的搭建与确定按钮状态管理；
 * 具体字段创建统一委托给 ParameterFields，派生类各自持有具名字段并对外交出 DTO。
 */
class ParameterDialog : public QDialog
{
public:
	~ParameterDialog() override;

protected:
	/**
	 * @brief 构造对话框，完成布局与确定取消按钮
	 * @param title 窗口标题
	 * @param parent 父窗口
	 */
	ParameterDialog(const QString& title, QWidget* parent);

	/** @brief 追加一组三维坐标输入框 */
	PointField AddPointField(const QString& prefix, const Core::Point3D& initial = Core::Point3D());

	/** @brief 追加一组三维尺寸输入框 */
	SizeField AddSizeField(const Core::Size3D& initial = Core::Size3D());

	/**
	 * @brief 追加一个标量输入框
	 * @param label 标签
	 * @param initial 初值
	 * @param mustBePositive 是否必须大于零，是则参与确定按钮的状态判定
	 */
	QDoubleSpinBox* AddScalar(const QString& label, double initial, bool mustBePositive = false);

private:
	/** @brief 任一必须为正的字段不大于零时禁用确定 */
	void RefreshOkState();

	QFormLayout* m_form = nullptr;
	QDialogButtonBox* m_buttons = nullptr;
	ParameterFields m_fields;
};

CADPRACTICE_USERINTERFACE_NAMESPACE_END
