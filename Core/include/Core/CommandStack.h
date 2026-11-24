/*********************************************************************
 * @file CommandStack.h
 * @brief 撤销与重做栈
 *
 * 本类不认识任何业务对象，只按顺序保存命令。命令由调用方创建并交出
 * 所有权，栈负责执行、入栈与重做。
 *
 * 栈的生命周期应当与它服务的业务对象一致：一个栈只记录一个业务对象的
 * 操作历史，业务对象析构时栈随之销毁。因此本类不提供共享或迁移栈的
 * 接口。
 *********************************************************************/
#pragma once

#include <cstddef>
#include <memory>

#include "Core/CoreModule.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

class Command;

/** @brief 撤销与重做栈 */
class CADPRACTICE_CORE_API CommandStack
{
public:
	/**
	 * @brief 构造命令栈
	 * @param capacity 最多保留的历史条数，超出时丢弃最旧的记录
	 */
	explicit CommandStack(std::size_t capacity = 100);
	~CommandStack();

	CommandStack(const CommandStack&) = delete;
	CommandStack& operator=(const CommandStack&) = delete;

	/**
	 * @brief 执行一条命令并入栈
	 *
	 * 执行成功后清空重做栈：新操作使原来的重做分支失效。
	 *
	 * @param command 命令，所有权转移给本栈
	 */
	void Execute(std::unique_ptr<Command> command);

	/**
	 * @brief 撤销最近一条命令
	 * @return 有命令被撤销为 true；栈空为 false
	 */
	bool Undo();

	/**
	 * @brief 重做最近一条被撤销的命令
	 * @return 有命令被重做为 true；无记录为 false
	 */
	bool Redo();

	/**
	 * @brief 是否还有可撤销的记录
	 * @return 有记录为 true
	 */
	bool CanUndo() const;

	/**
	 * @brief 是否还有可重做的记录
	 * @return 有记录为 true
	 */
	bool CanRedo() const;

private:
	class Impl;
	std::unique_ptr<Impl> pImpl;
};

CADPRACTICE_CORE_NAMESPACE_END
