/*********************************************************************
 * @file Renderer.h
 * @brief 渲染器，把几何形状转成可渲染对象
 *********************************************************************/
#pragma once

#include <cstddef>
#include <map>
#include <memory>
#include <optional>

#include "Render/HighlightLevel.h"
#include "Render/PickMode.h"
#include "Render/RenderHandle.h"
#include "Render/RenderModule.h"
#include "Render/RenderTarget.h"

namespace Geometry
{
class Shape;
}

CADPRACTICE_RENDER_NAMESPACE_BEGIN

/**
 * @brief 渲染器
 *
 * 可同时持有多个渲染对象，每个由一个句柄标识。句柄在移除后作废。
 * 渲染器可被多个场景共享，因此场景只能移除自己登记过的对象。
 */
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
	 * @param shape 几何形状
	 * @return 新渲染对象的句柄，移除后作废
	 */
	RenderHandle AddShape(const Geometry::Shape& shape);

	/**
	 * @brief 移除一个可渲染对象
	 * @param handle 渲染对象句柄
	 * @return 句柄有效并已移除为 true
	 */
	bool RemoveObject(RenderHandle handle);

	/**
	 * @brief 按屏幕坐标拾取一个渲染目标
	 *
	 * 坐标为 display 坐标，原点在渲染窗口左下角。
	 * 只看最靠近视点的那个。
	 *
	 * @param displayX 显示坐标横轴，单位像素
	 * @param displayY 显示坐标纵轴，单位像素
	 * @param mode 拾取粒度
	 * @return 命中为目标（整体或子形状），未命中为空
	 */
	std::optional<RenderTarget> Pick(double displayX, double displayY, PickMode mode) const;

	/**
	 * @brief 设置渲染目标的高亮档位，未列出的目标恢复默认外观
	 *
	 * @param levels 渲染目标到高亮档位的对应表
	 */
	void SetHighlighted(const std::map<RenderTarget, HighlightLevel>& levels);

	/** @brief 取当前持有的可渲染对象数量 */
	std::size_t GetObjectCount() const;

	/** @brief 让相机适配当前全部可见对象 */
	void ResetCamera();

private:
	class Impl;
	std::unique_ptr<Impl> m_impl;
};

CADPRACTICE_RENDER_NAMESPACE_END
