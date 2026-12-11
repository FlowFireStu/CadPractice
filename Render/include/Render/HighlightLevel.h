/*********************************************************************
 * @file HighlightLevel.h
 * @brief 高亮的视觉强度档位，不含任何业务语义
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

CADPRACTICE_RENDER_NAMESPACE_END
