/*********************************************************************
 * @file TranslatePanel.h
 * @brief 平移工具内容
 *********************************************************************/
#pragma once

#include "Helpers/ParameterFields.h"
#include "ToolWindows/Transform/TransformPanel.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

/** @brief 平移内容：输入世界坐标三轴位移 */
class TranslatePanel final : public TransformPanel
{
	Q_OBJECT

public:
	explicit TranslatePanel(Core::SceneEditor& editor, SignalBridge& signal, QWidget* parent = nullptr);

protected:
	void ApplyTransform(const std::vector<Core::EntityId>& ids) override;

private:
	PointField m_delta;
};

CADPRACTICE_USERINTERFACE_NAMESPACE_END
