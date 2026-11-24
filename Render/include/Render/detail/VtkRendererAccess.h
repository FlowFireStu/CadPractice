/*********************************************************************
 * @file detail/VtkRendererAccess.h
 * @brief 渲染引擎访问入口，交出底层渲染器句柄
 *
 * 不属于 Render 的稳定公共接口：会把第三方类型带到编译边界上，只允许在
 * 需要把渲染结果接入窗口系统的实现文件中包含。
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
	 * @return 引擎渲染器指针，所有权归 renderer
	 */
	static vtkRenderer* GetVtkRenderer(const Renderer& renderer);
};

CADPRACTICE_RENDER_NAMESPACE_END
