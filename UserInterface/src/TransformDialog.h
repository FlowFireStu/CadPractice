/*********************************************************************
 * @file TransformDialog.h
 * @brief 变换参数对话框，界面内部使用
 *********************************************************************/
#pragma once

#include "Core/GeometryData.h"
#include "ParameterDialog.h"
#include "UserInterface/UserInterfaceModule.h"

class QDoubleSpinBox;

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

/** @brief 平移对话框，输入世界坐标三轴位移 */
class TranslateDialog final : public ParameterDialog
{
public:
	/** @brief 构造对话框，字段取默认值（零位移） */
	explicit TranslateDialog(QWidget* parent);

	/** @brief 取用户填写的位移 */
	Core::Vector3D Delta() const;

private:
	PointField m_delta;
};

/** @brief 旋转对话框，输入轴心、轴方向与角度（度） */
class RotateDialog final : public ParameterDialog
{
public:
	/** @brief 构造对话框，轴心取原点、轴方向取世界 Z 轴、角度取零 */
	explicit RotateDialog(QWidget* parent);

	/** @brief 取用户填写的旋转参数，角度已换算为弧度 */
	Core::Rotation3D Rotation() const;

private:
	PointField m_axisPoint;
	PointField m_axisDirection;
	QDoubleSpinBox* m_angle = nullptr;
};

/** @brief 镜像对话框，输入镜像平面上的点与平面法向 */
class MirrorDialog final : public ParameterDialog
{
public:
	/** @brief 构造对话框，平面过点取原点、法向取世界 Z 轴 */
	explicit MirrorDialog(QWidget* parent);

	/** @brief 取用户填写的镜像平面 */
	Core::Plane3D Plane() const;

private:
	PointField m_planePoint;
	PointField m_planeNormal;
};

CADPRACTICE_USERINTERFACE_NAMESPACE_END
