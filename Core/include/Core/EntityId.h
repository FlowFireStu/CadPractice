/*********************************************************************
 * @file EntityId.h
 * @brief 业务实体标识的类型别名
 *
 * 由场景铸造。新实体单调递增分配、永不复用；撤销回填复用原标识，
 * 但不回退计数器。
 *********************************************************************/
#pragma once

#include <cstdint>

#include "Core/CoreModule.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

/** @brief 业务实体标识 */
using EntityId = std::uint64_t;

CADPRACTICE_CORE_NAMESPACE_END
