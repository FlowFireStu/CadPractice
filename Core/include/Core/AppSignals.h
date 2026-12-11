/*********************************************************************
 * @file AppSignals.h
 * @brief 业务层信号的聚合，由组装根持有并注入给各业务对象
 *********************************************************************/
#pragma once

#include "Core/CoreModule.h"
#include "Core/Signal.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

/**
 * @brief 业务层全部信号的聚合
 *
 * 只含信号，不含任何业务类型：发信号的对象由组装根注入本对象，
 * 订阅方只认识本对象，不认识具体的业务类。
 *
 * 新增信号时在此加一个成员，并注入给对应的发信号对象。
 */
class CADPRACTICE_CORE_API AppSignals
{
public:
	/** @brief 实体集合发生变化：增删、批量增删、按原标识替换 */
	Signal entitiesChanged;

	/** @brief 选择模式发生变化 */
	Signal selectionModeChanged;

	/** @brief 选中集合发生变化 */
	Signal selectionChanged;

	/** @brief 悬停目标发生变化 */
	Signal hoverChanged;

	/** @brief 撤销或重做的可用性发生变化 */
	Signal undoStateChanged;
};

CADPRACTICE_CORE_NAMESPACE_END
