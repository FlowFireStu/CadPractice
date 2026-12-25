/*********************************************************************
 * @file MirrorPanel.h
 * @brief 镜像工具内容
 *********************************************************************/
#pragma once

#include "Helpers/ParameterFields.h"
#include "ToolWindows/Transform/TransformPanel.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

/** @brief 镜像内容：输入平面过点与平面法向 */
class MirrorPanel final : public TransformPanel
{
	Q_OBJECT

public:
	explicit MirrorPanel(Core::SceneEditor& editor, SignalBridge& signal, QWidget* parent = nullptr);

protected:
	void ApplyTransform(const std::vector<Core::EntityId>& ids) override;

private:
	PointField m_planePoint;
	PointField m_planeNormal;
};

CADPRACTICE_USERINTERFACE_NAMESPACE_END
