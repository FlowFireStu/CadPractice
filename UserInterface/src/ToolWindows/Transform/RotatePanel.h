/*********************************************************************
 * @file RotatePanel.h
 * @brief 旋转工具内容
 *********************************************************************/
#pragma once

#include "Helpers/ParameterFields.h"
#include "ToolWindows/Transform/TransformPanel.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

/** @brief 旋转内容：输入轴心、轴方向与角度（度） */
class RotatePanel final : public TransformPanel
{
	Q_OBJECT

public:
	explicit RotatePanel(Core::SceneEditor& editor, SignalBridge& signal, QWidget* parent = nullptr);

protected:
	void ApplyTransform(const std::vector<Core::EntityId>& ids) override;

private:
	PointField m_axisPoint;
	PointField m_axisDirection;
	QDoubleSpinBox* m_angle = nullptr;
};

CADPRACTICE_USERINTERFACE_NAMESPACE_END
