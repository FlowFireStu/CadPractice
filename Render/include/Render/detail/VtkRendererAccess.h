/*********************************************************************
 * @file detail/VtkRendererAccess.h
 * @brief 渲染引擎访问入口，供窗口层在自身实现内部取用底层渲染器句柄
 *
 * 本头文件不属于 Render 的稳定公共接口：它会把第三方类型带到编译边界上，
 * 只有确实需要把渲染结果接入窗口系统的模块才应包含它。放在 detail/ 下正是
 * 为了让包含语句本身就能看出"这是受控泄漏点"。
 *********************************************************************/
#pragma once

#include "Render/RenderModule.h"
#include "Render/Renderer.h"

class vtkRenderer;

CADPRACTICE_RENDER_NAMESPACE_BEGIN

/** @brief 渲染引擎访问入口 */
struct CADPRACTICE_RENDER_API RendererAccess
{
	/**
	 * @brief 取渲染器内部的引擎渲染器
	 * @param renderer 渲染器
	 * @return vtkRenderer 指针，所有权归 renderer
	 */
	static vtkRenderer* GetVtkRenderer(const Renderer& renderer);
};

CADPRACTICE_RENDER_NAMESPACE_END
