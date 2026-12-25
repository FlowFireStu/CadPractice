/*********************************************************************
 * @file RenderEnums.h
 * @brief 渲染模块的呈现与交互枚举：高亮档位、拾取粒度
 *********************************************************************/
#pragma once

#include "Render/RenderModule.h"

CADPRACTICE_RENDER_NAMESPACE_BEGIN

/**
 * @brief 高亮的视觉强度
 *
 * 越靠后的档位优先级越高：同一对象同时属于多个档位时取最靠后的那个。
 */
enum class HighlightLevel
{
	Soft,  //!< 弱高亮
	Strong //!< 强高亮
};

/** @brief 拾取粒度 */
enum class PickMode
{
	Shape,  //!< 整个顶层形状
	Vertex, //!< 点
	Edge,   //!< 边
	Face,   //!< 面
	Solid   //!< 体
};

CADPRACTICE_RENDER_NAMESPACE_END
