/*********************************************************************
 * @file PrimitiveDialogs.h
 * @brief 各图元的创建参数对话框，界面内部使用
 *********************************************************************/
#pragma once

#include "Core/GeometryData.h"
#include "ParameterDialog.h"
#include "UserInterface/UserInterfaceModule.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

/**
 * @brief 长方体创建对话框
 *
 * 对交出具名结果，调用方不接触下标，也不接触任何几何类型。
 */
class BoxDialog final : public ParameterDialog
{
public:
	/** @brief 构造对话框，字段取默认值 */
	explicit BoxDialog(QWidget* parent);

	/** @brief 取用户填写的角点 */
	Core::Point3D Anchor() const;

	/** @brief 取用户填写的三轴尺寸 */
	Core::Size3D Size() const;

private:
	PointField m_anchor;
	SizeField m_size;
};

/** @brief 圆柱创建对话框 */
class CylinderDialog final : public ParameterDialog
{
public:
	/** @brief 构造对话框，字段取默认值 */
	explicit CylinderDialog(QWidget* parent);

	/** @brief 取用户填写的底面圆心 */
	Core::Point3D Anchor() const;

	/** @brief 取用户填写的底面半径 */
	double Radius() const;

	/** @brief 取用户填写的高度 */
	double Height() const;

private:
	PointField m_anchor;
	QDoubleSpinBox* m_radius = nullptr;
	QDoubleSpinBox* m_height = nullptr;
};

/** @brief 球创建对话框 */
class SphereDialog final : public ParameterDialog
{
public:
	/** @brief 构造对话框，字段取默认值 */
	explicit SphereDialog(QWidget* parent);

	/** @brief 取用户填写的球心 */
	Core::Point3D Center() const;

	/** @brief 取用户填写的半径 */
	double Radius() const;

private:
	PointField m_center;
	QDoubleSpinBox* m_radius = nullptr;
};

CADPRACTICE_USERINTERFACE_NAMESPACE_END
