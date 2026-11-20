/*********************************************************************
 * @file RenderHandle.h
 * @brief 渲染对象句柄
 *
 * 句柄由渲染器铸造，标识一个**当前挂在渲染器上的**渲染对象。
 *
 * 它与业务实体标识（Core::EntityId）是两个不同的概念，绝不可互相替代：
 * 业务标识在实体存在期间恒在，句柄只在"当前处于渲染状态"期间有效。
 * 移除渲染对象后句柄即刻作废，重新添加会得到另一个句柄。
 *
 * 刻意不可默认构造、不可隐式转为整数，避免两者被混用。
 *********************************************************************/
#pragma once

#include <cstdint>

#include "Render/RenderModule.h"

CADPRACTICE_RENDER_NAMESPACE_BEGIN

class Renderer;

/** @brief 渲染对象句柄 */
class RenderHandle
{
public:
	RenderHandle() = delete;

	friend bool operator==(const RenderHandle& lhs, const RenderHandle& rhs) noexcept
	{
		return lhs.m_value == rhs.m_value;
	}

	friend bool operator!=(const RenderHandle& lhs, const RenderHandle& rhs) noexcept
	{
		return !(lhs == rhs);
	}

	friend bool operator<(const RenderHandle& lhs, const RenderHandle& rhs) noexcept
	{
		return lhs.m_value < rhs.m_value;
	}

private:
	friend class Renderer;

	explicit RenderHandle(std::uint64_t value) noexcept
		: m_value(value)
	{
	}

	std::uint64_t m_value;
};

CADPRACTICE_RENDER_NAMESPACE_END
