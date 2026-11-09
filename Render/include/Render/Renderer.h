/*********************************************************************
 * @file Renderer.h
 * @brief VTK 渲染器封装，负责把 OCCT 形状转成可渲染的 vtkPolyData
 *********************************************************************/
#pragma once

#include <memory>

#include "Render/RenderModule.h"

class TopoDS_Shape;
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
	 * @brief 设置要渲染的 OCCT 形状并复位相机
	 * @param occtShape OCCT 形状，渲染器内部自行完成三角化与转换
	 */
	void SetShape(const TopoDS_Shape& occtShape);

	/**
	 * @brief 取内部 vtkRenderer
	 * @return vtkRenderer 指针，所有权归本对象
	 */
	vtkRenderer* GetVtkRenderer() const;

private:
	class Impl;

private:
	std::unique_ptr<Impl> pImpl;
};

CADPRACTICE_RENDER_NAMESPACE_END
