/*********************************************************************
 * @file ParameterDialog.h
 * @brief 参数输入对话框基类与具名字段，界面内部使用
 *********************************************************************/
#pragma once

#include <vector>

#include <QDialog>
#include <QString>

#include "Core/GeometryData.h"
#include "UserInterface/UserInterfaceModule.h"

class QDoubleSpinBox;
class QDialogButtonBox;
class QFormLayout;

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

/** @brief 一组三维坐标输入框 */
class PointField
{
public:
	/** @brief 取当前输入值 */
	Core::Point3D Value() const;

private:
	friend class ParameterDialog;

	QDoubleSpinBox* x = nullptr;
	QDoubleSpinBox* y = nullptr;
	QDoubleSpinBox* z = nullptr;
};

/** @brief 一组三维尺寸输入框，下限为 0 */
class SizeField
{
public:
	/** @brief 取当前输入值 */
	Core::Size3D Value() const;

private:
	friend class ParameterDialog;

	QDoubleSpinBox* x = nullptr;
	QDoubleSpinBox* y = nullptr;
	QDoubleSpinBox* z = nullptr;
};

/**
 * @brief 参数输入对话框基类
 *
 * 提供"标签 + 数值输入框"的搭建与确定按钮状态管理。
 * 派生类各自持有具名字段，对外交出 DTO。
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

	/**
	 * @brief 追加一组三维坐标输入框
	 * @param prefix 标签前缀，生成「前缀 X/Y/Z」三行
	 * @param initial 初值
	 */
	PointField AddPointField(const QString& prefix, const Core::Point3D& initial = Core::Point3D());

	/**
	 * @brief 追加一组三维尺寸输入框
	 * @param initial 初值
	 */
	SizeField AddSizeField(const Core::Size3D& initial = Core::Size3D());

	/**
	 * @brief 追加一个标量输入框
	 * @param label 标签
	 * @param initial 初值
	 * @param mustBePositive 是否必须大于零，是则参与确定按钮的状态判定
	 */
	QDoubleSpinBox* AddScalar(const QString& label, double initial, bool mustBePositive = false);

private:
	/** @brief 任一尺寸不大于零时禁用确定，避免用户填完才被拒绝 */
	void RefreshOkState();

	QFormLayout* m_form = nullptr;
	QDialogButtonBox* m_buttons = nullptr;

	/** @brief 只收录必须为正的字段，供确定按钮状态判定 */
	std::vector<QDoubleSpinBox*> m_positiveFields;
};

CADPRACTICE_USERINTERFACE_NAMESPACE_END
