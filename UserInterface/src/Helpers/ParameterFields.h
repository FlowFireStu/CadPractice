/*********************************************************************
 * @file ParameterFields.h
 * @brief 可复用的参数输入字段，供对话框与工具窗口内容使用
 *********************************************************************/
#pragma once

#include <vector>

#include <QObject>
#include <QString>

#include "Core/GeometryData.h"
#include "UserInterface/UserInterfaceModule.h"

class QDoubleSpinBox;
class QFormLayout;

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

/** @brief 一组三维坐标输入框 */
class PointField
{
public:
	/** @brief 取当前输入值 */
	Core::Point3D Value() const;

private:
	friend class ParameterFields;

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
	friend class ParameterFields;

	QDoubleSpinBox* x = nullptr;
	QDoubleSpinBox* y = nullptr;
	QDoubleSpinBox* z = nullptr;
};

/**
 * @brief 参数输入字段的搭建器
 *
 * 统一管理输入框的范围、步长、小数位与正数约束；
 * 不持有表单布局的所有权，输入框挂到传入的父控件上。
 */
class ParameterFields : public QObject
{
	Q_OBJECT

public:
	/**
	 * @brief 构造字段搭建器
	 * @param form 目标表单布局
	 * @param parent 输入框的父控件
	 */
	ParameterFields(QFormLayout* form, QWidget* parent);

	/** @brief 追加一组三维坐标输入框，生成「前缀 X/Y/Z」三行 */
	PointField AddPointField(const QString& prefix, const Core::Point3D& initial = Core::Point3D());

	/** @brief 追加一组三维尺寸输入框 */
	SizeField AddSizeField(const Core::Size3D& initial = Core::Size3D());

	/**
	 * @brief 追加一个标量输入框
	 * @param mustBePositive 是否必须大于零，是则参与 AllPositive 判定
	 */
	QDoubleSpinBox* AddScalar(const QString& label, double initial, bool mustBePositive = false);

	/** @brief 所有必须为正的字段当前是否都大于零 */
	bool AllPositive() const;

signals:
	/** @brief 某个必须为正的字段值变化 */
	void validityChanged();

private:
	QFormLayout* m_form = nullptr;
	QWidget* m_parent = nullptr;
	std::vector<QDoubleSpinBox*> m_positiveFields;
};

CADPRACTICE_USERINTERFACE_NAMESPACE_END
