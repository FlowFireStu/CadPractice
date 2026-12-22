/*********************************************************************
 * @file RenderView.h
 * @brief 渲染视图控件，把窗口库与渲染引擎之间的接线收在本模块内
 *********************************************************************/
#pragma once

#include <memory>

#include <QWidget>

#include "View/ViewModule.h"

namespace Render
{
class Renderer;
}

CADPRACTICE_VIEW_NAMESPACE_BEGIN

/**
 * @brief 渲染视图控件
 *
 * 只负责显示与输入转译，不认识业务层。
 */
class CADPRACTICE_VIEW_API RenderView : public QWidget
{
	Q_OBJECT

public:
	/**
	 * @brief 构造视图并接入渲染器
	 *
	 * 只在构造时取一次引擎渲染器，之后不再引用传入的渲染器。
	 *
	 * @param renderer 渲染器，本对象只使用不拥有
	 * @param parent 父控件
	 */
	explicit RenderView(const Render::Renderer& renderer, QWidget* parent = nullptr);
	~RenderView() override;

	RenderView(const RenderView&) = delete;
	RenderView& operator=(const RenderView&) = delete;

	/** @brief 重绘渲染视图 */
	void Render();

	/**
	 * @brief 设置渲染控件上的鼠标光标形状
	 * @param shape 光标形状
	 */
	void SetCursorShape(Qt::CursorShape shape);

	/**
	 * @brief 把事件过滤器装到内部渲染控件上
	 *
	 * 按键只投递给有焦点的控件，且渲染控件自行处理 event()、不会把按键冒泡到窗口，
	 * 因此上层要判定按键时，这是唯一的挂载点。
	 *
	 * @param filter 过滤器对象，寿命由调用方保证
	 */
	void InstallKeyEventFilter(QObject* filter);

signals:
	/**
	 * @brief 左键按下
	 *
	 * 坐标为 display 坐标，原点在渲染窗口左下角。
	 *
	 * @param displayX 显示坐标横轴，单位像素
	 * @param displayY 显示坐标纵轴，单位像素
	 */
	void leftButtonPressed(double displayX, double displayY);

	/**
	 * @brief 鼠标在渲染区内移动
	 *
	 * 坐标为 display 坐标，原点在渲染窗口左下角。
	 * 右键拖拽期间不发本信号：此时鼠标用于旋转视图，不指向选择目标。
	 *
	 * @param displayX 显示坐标横轴，单位像素
	 * @param displayY 显示坐标纵轴，单位像素
	 */
	void mouseMoved(double displayX, double displayY);

	/** @brief 鼠标离开渲染区 */
	void mouseLeft();

protected:
	bool eventFilter(QObject* watched, QEvent* event) override;

private:
	class Impl;
	std::unique_ptr<Impl> m_impl;
};

CADPRACTICE_VIEW_NAMESPACE_END
