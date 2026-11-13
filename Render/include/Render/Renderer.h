/*********************************************************************
 * @file Renderer.h
 * @brief 渲染器封装，负责把本项目的几何形状转成可渲染对象
 *
 * 公共接口只出现本项目自己的几何类型，底层渲染引擎的类型全部藏在实现里，
 * 仅 GetVtkRenderer() 一处向窗口层交出引擎句柄。
 *********************************************************************/
#pragma once

#include <memory>

#include "Render/RenderModule.h"

namespace Geometry
{
class Shape;
}

class vtkRenderer;

CADPRACTICE_RENDER_NAMESPACE_BEGIN

/** @brief 渲染器 */
class CADPRACTICE_RENDER_API Renderer
{
public:
	Renderer();
	~Renderer();

	Renderer(const Renderer&) = delete;
	Renderer& operator=(const Renderer&) = delete;

	/**
	 * @brief 设置要渲染的形状并复位相机
	 * @param shape 本项目定义的几何形状
	 */
	void SetShape(const Geometry::Shape& shape);

	/**
	 * @brief 取内部 vtkRenderer，供窗口层接入渲染视图
	 * @return vtkRenderer 指针，所有权归本对象
	 */
	vtkRenderer* GetVtkRenderer() const;

private:
	class Impl;

private:
	std::unique_ptr<Impl> pImpl;
};

CADPRACTICE_RENDER_NAMESPACE_END
