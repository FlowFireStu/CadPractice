/*********************************************************************
 * @file RenderHandle.h
 * @brief 渲染对象句柄的类型别名
 *
 * 句柄由渲染器铸造，标识一个**当前挂在渲染器上的**渲染对象。
 *
 * 它与业务实体标识是两个不同的概念，绝不可互相替代：业务标识在实体
 * 存在期间恒在，句柄只在"当前处于渲染状态"期间有效。移除渲染对象后
 * 句柄即刻作废，重新添加会得到另一个句柄。
 *
 * 这里用类型别名而不是独立类，理由同 EntityId：两者从未在同一函数里
 * 同时出现，别名只提供语义命名，不声称类型安全。
 *********************************************************************/
#pragma once

#include <cstdint>

#include "Render/RenderModule.h"

CADPRACTICE_RENDER_NAMESPACE_BEGIN

/** @brief 渲染对象句柄 */
using RenderHandle = std::uint64_t;

CADPRACTICE_RENDER_NAMESPACE_END
