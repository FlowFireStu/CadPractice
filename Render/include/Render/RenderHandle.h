/*********************************************************************
 * @file RenderHandle.h
 * @brief 渲染对象句柄的类型别名
 *
 * 由渲染器铸造，仅在对象处于渲染状态期间有效；移除后作废，重新添加会得到
 * 新句柄。与业务实体标识不可互相替代。
 *********************************************************************/
#pragma once

#include <cstdint>

#include "Render/RenderModule.h"

CADPRACTICE_RENDER_NAMESPACE_BEGIN

/** @brief 渲染对象句柄 */
using RenderHandle = std::uint64_t;

CADPRACTICE_RENDER_NAMESPACE_END
