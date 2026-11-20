/*********************************************************************
 * @file Renderer.h
 * @brief 渲染器封装，负责把本项目的几何形状转成可渲染对象
 *
 * 公共接口不出现任何渲染引擎类型：形状以本项目的 Geometry::Shape 表达，
 * 引擎句柄的取用走 RendererAccess，需要与渲染引擎直接打交道的模块才包含它。
 *
 * 渲染器可同时持有多个渲染对象，每个对象由一个句柄标识。句柄在移除后作废。
 *********************************************************************/
#pragma once

#include <memory>

#include "Render/RenderHandle.h"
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
	 * @brief 添加一个可渲染对象
	 * @param shape 本项目定义的几何形状
	 * @return 新渲染对象的句柄，由渲染器铸造，移除后作废
	 */
	RenderHandle AddShape(const Geometry::Shape& shape);

	/**
	 * @brief 移除一个可渲染对象
	 * @param handle 渲染对象句柄
	 * @return 句柄有效并已移除为 true；句柄无效为 false
	 */
	bool RemoveObject(RenderHandle handle);

	/** @brief 移除全部可渲染对象 */
	void ClearObjects();

	/** @brief 让相机适配当前全部可见对象 */
	void ResetCamera();

private:
	class Impl;
	std::unique_ptr<Impl> pImpl;
};

CADPRACTICE_RENDER_NAMESPACE_END
