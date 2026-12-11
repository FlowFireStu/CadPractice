/*********************************************************************
 * @file SelectionStyle.h
 * @brief 左键选择、右键旋转的交互样式
 *
 * 内部头文件，不属于 View 的公共接口。
 *********************************************************************/
#pragma once

#include <vtkInteractorStyleTrackballCamera.h>

#include "View/ViewModule.h"

CADPRACTICE_VIEW_NAMESPACE_BEGIN

/** @brief 左键选择、右键旋转的交互样式 */
class SelectionStyle : public vtkInteractorStyleTrackballCamera
{
public:
	vtkTypeMacro(SelectionStyle, vtkInteractorStyleTrackballCamera);
	static SelectionStyle* New();

	void OnLeftButtonDown() override;
	void OnRightButtonDown() override;
	void OnRightButtonUp() override;

	/** @brief 右键是否处于按下拖拽状态 */
	bool IsRotating() const;

private:
	/** @brief 右键按住期间为真。比基类的 State 更粗：旋转与否只需知道是否在拖拽 */
	bool rotating = false;
};

CADPRACTICE_VIEW_NAMESPACE_END
