/*********************************************************************
 * @file RenderIds.h
 * @brief 渲染对象句柄与子形状标识的类型别名
 *********************************************************************/
#pragma once

#include <cstdint>

#include "Render/RenderModule.h"

CADPRACTICE_RENDER_NAMESPACE_BEGIN

/**
 * @brief 渲染对象句柄
 *
 * 由渲染器铸造，仅在对象处于渲染状态期间有效；移除后作废，重新添加会得到
 * 新句柄。与业务实体标识不可互相替代。
 */
using RenderHandle = std::uint64_t;

/**
 * @brief 子形状标识
 *
 * 只在所属渲染对象的顶层形状内唯一，必须与 RenderHandle 一起才能确定一个子形状。
 */
using SubShapeId = std::uint64_t;

CADPRACTICE_RENDER_NAMESPACE_END
