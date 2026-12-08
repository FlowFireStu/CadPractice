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
 * 一个命令是一次可撤销的状态变更单元，不是用户下达的指令。
 * 接口不认识任何业务对象：命令自己持有它需要操作的东西。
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

	/** @brief 首次执行，返回是否真的改变了业务状态；空转返回 false，命令栈据此不入栈 */
	virtual bool Execute() = 0;

	/** @brief 撤销，恢复到执行前 */
	virtual void Undo() = 0;

	/** @brief 重做，恢复到撤销前 */
	virtual void Redo() = 0;
};

CADPRACTICE_CORE_NAMESPACE_END
