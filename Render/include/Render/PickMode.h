/*********************************************************************
 * @file PickMode.h
 * @brief 拾取粒度
 *********************************************************************/
#pragma once

#include "Render/RenderModule.h"

CADPRACTICE_RENDER_NAMESPACE_BEGIN

/** @brief 拾取粒度 */
enum class PickMode
{
	Solid,  //!< 整个对象
	Face,   //!< 面
	Edge,   //!< 边
	Vertex  //!< 顶点
};

CADPRACTICE_RENDER_NAMESPACE_END
