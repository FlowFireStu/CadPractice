/*********************************************************************
 * @file TransformDialog.h
 * @brief 平移参数对话框，界面内部使用
 *********************************************************************/
#pragma once

#include "Core/GeometryData.h"
#include "ParameterDialog.h"
#include "UserInterface/UserInterfaceModule.h"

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

CADPRACTICE_USERINTERFACE_NAMESPACE_END
