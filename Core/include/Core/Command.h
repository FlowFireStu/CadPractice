/*********************************************************************
 * @file Command.h
 * @brief 可执行、可撤销的业务操作接口
 *********************************************************************/
#pragma once

#include "Core/CoreModule.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

/**
 * @brief 可执行、可撤销的操作
 *
 * 接口不认识任何业务对象：命令自己持有它需要操作的东西。
 * 三个方法职责不重叠：Execute 首次执行，Undo 恢复到执行前，Redo 恢复到撤销前。
 */
class CADPRACTICE_CORE_API Command
{
public:
	Command() = default;
	virtual ~Command() = default;

	Command(const Command&) = delete;
	Command& operator=(const Command&) = delete;
	Command(Command&&) = delete;
	Command& operator=(Command&&) = delete;

	virtual void Execute() = 0;
	virtual void Undo() = 0;
	virtual void Redo() = 0;
};

CADPRACTICE_CORE_NAMESPACE_END
