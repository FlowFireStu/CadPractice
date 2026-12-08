/*********************************************************************
 * @file CommandStack.h
 * @brief 撤销与重做栈
 *
 * 内部头文件，不属于 Core 的公共接口。外部只能经 Editor 的撤销重做接口访问历史
 * 栈本身不外露：入栈与清空重做栈必须成对，收在一处才不会漏。
 *********************************************************************/
#pragma once

#include <cstddef>
#include <memory>

#include "Core/CoreModule.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

class AppSignals;
class Command;

/**
 * @brief 撤销与重做栈
 *
 * 不认识任何业务对象，只按顺序保存命令。
 */
class CommandStack
{
public:
	/**
	 * @brief 构造命令栈
	 * @param appSignals 业务信号，本栈只使用不拥有，用于通知撤销可用性变化
	 * @param capacity 最多保留的历史条数，超出时丢弃最旧的
	 */
	explicit CommandStack(AppSignals& appSignals, std::size_t capacity = 100);
	~CommandStack();

	CommandStack(const CommandStack&) = delete;
	CommandStack& operator=(const CommandStack&) = delete;

	/**
	 * @brief 执行一条命令并入栈，同时清空重做栈
	 * @param command 命令，所有权转移给本栈
	 */
	void Execute(std::unique_ptr<Command> command);

	/** @brief 撤销最近一条，无记录时返回 false */
	bool Undo();

	/** @brief 重做最近一条，无记录时返回 false */
	bool Redo();

	bool CanUndo() const;
	bool CanRedo() const;

private:
	class Impl;
	std::unique_ptr<Impl> m_impl;
};

CADPRACTICE_CORE_NAMESPACE_END
