/*********************************************************************
 * @file CommandStack.h
 * @brief 撤销与重做栈
 *********************************************************************/
#pragma once

#include <cstddef>
#include <memory>

#include "Core/CoreModule.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

class Command;

/**
 * @brief 撤销与重做栈
 *
 * 不认识任何业务对象，只按顺序保存命令。一个栈只记录一个业务对象的操作历史。
 */
class CADPRACTICE_CORE_API CommandStack
{
public:
	/**
	 * @brief 构造命令栈
	 * @param capacity 最多保留的历史条数，超出时丢弃最旧的
	 */
	explicit CommandStack(std::size_t capacity = 100);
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
