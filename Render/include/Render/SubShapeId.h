/*********************************************************************
 * @file SubShapeId.h
 * @brief 子形状标识的类型别名
 *
 * 只在所属渲染对象的顶层形状内唯一，必须与 RenderHandle 一起才能确定一个子形状。
 *********************************************************************/
#pragma once

#include <cstdint>

#include "Render/RenderModule.h"

CADPRACTICE_RENDER_NAMESPACE_BEGIN

/** @brief 子形状标识，只在所属顶层形状内唯一 */
using SubShapeId = std::uint64_t;

CADPRACTICE_RENDER_NAMESPACE_END
