/*********************************************************************
 * @file EntitySummary.h
 * @brief 实体摘要，供上层组织显示文本
 *********************************************************************/
#pragma once

#include <string>

#include "Core/CoreModule.h"
#include "Core/EntityId.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

/**
 * @brief 实体摘要
 *
 * 只含业务词汇，不含几何或渲染类型：上层不需要认识引擎也能描述一个实体。
 */
struct EntitySummary
{
	EntityId id = 0;
	std::string typeName;  //!< 图元类型名，由形状的拓扑类型映射而来
};

CADPRACTICE_CORE_NAMESPACE_END
