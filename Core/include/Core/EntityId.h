/*********************************************************************
 * @file EntityId.h
 * @brief 业务实体标识
 *
 * 标识由场景铸造，单调递增且永不复用。它与"是否被显示"无关：
 * 实体一旦存在就持有标识，隐藏或暂时不可见都不影响它的身份。
 *
 * 因此本类型刻意不可默认构造、不可隐式转为整数，避免与渲染句柄
 * 等其它整数标识混用——两者生命周期不同，混用会把"显示才存在"
 * 的语义漏洞重新引回来。
 *********************************************************************/
#pragma once

#include <cstdint>

#include "Core/CoreModule.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

class Scene;

/** @brief 业务实体标识 */
class EntityId
{
public:
	EntityId() = delete;

	friend bool operator==(const EntityId& lhs, const EntityId& rhs) noexcept
	{
		return lhs.m_value == rhs.m_value;
	}

	friend bool operator!=(const EntityId& lhs, const EntityId& rhs) noexcept
	{
		return !(lhs == rhs);
	}

	friend bool operator<(const EntityId& lhs, const EntityId& rhs) noexcept
	{
		return lhs.m_value < rhs.m_value;
	}

private:
	friend class Scene;

	explicit EntityId(std::uint64_t value) noexcept
		: m_value(value)
	{
	}

	std::uint64_t m_value;
};

CADPRACTICE_CORE_NAMESPACE_END
