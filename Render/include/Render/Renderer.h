/*********************************************************************
 * @file Renderer.h
 * @brief 渲染器封装，负责把本项目的几何形状转成可渲染对象
 *
 * 公共接口不出现任何渲染引擎类型：形状以本项目的 Geometry::Shape 表达，
 * 引擎句柄的取用走 RendererAccess，需要与渲染引擎直接打交道的模块才包含它。
 *********************************************************************/
#pragma once

#include <memory>

#include "Render/RenderModule.h"

namespace Geometry
{
class Shape;
}

CADPRACTICE_RENDER_NAMESPACE_BEGIN

/** @brief 渲染器 */
class CADPRACTICE_RENDER_API Renderer
{
	friend struct RendererAccess;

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

private:
	class Impl;
	std::unique_ptr<Impl> pImpl;
};

CADPRACTICE_RENDER_NAMESPACE_END
