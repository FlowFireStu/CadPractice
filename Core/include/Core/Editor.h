/*********************************************************************
 * @file Editor.h
 * @brief 业务层基类，为具体编辑器提供编辑历史
 *********************************************************************/
#pragma once

#include <memory>

#include "Core/CoreModule.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

class AppSignals;
class Command;

/**
 * @brief 业务层基类：持有编辑历史并暴露撤销重做
 *
 * 只提供历史能力，不持有任何下层对象——不同子类面向不同的下层。
 * 具体业务动作由子类实现，经 Apply 入栈。
 *
 * 栈本身不外露：入栈与清空重做栈必须成对完成，收在基类一处才不会漏。
 */
class CADPRACTICE_CORE_API Editor
{
public:
	/**
	 * @brief 构造编辑器
	 * @param appSignals 业务信号，本对象只使用不拥有，用于通知撤销可用性变化
	 */
	explicit Editor(AppSignals& appSignals);
	virtual ~Editor();

	Editor(const Editor&) = delete;
	Editor& operator=(const Editor&) = delete;
	Editor(Editor&&) = delete;
	Editor& operator=(Editor&&) = delete;

	/** @brief 撤销最近一条，无记录时返回 false */
	bool Undo();

	/** @brief 重做最近一条，无记录时返回 false */
	bool Redo();

	bool CanUndo() const;
	bool CanRedo() const;

protected:
	/**
	 * @brief 执行一条命令并入栈
	 * @param command 命令，所有权转移给本对象
	 * @return 命令是否执行并改变了业务状态；命令为空或空转时为 false
	 *
	 * 返回 true 不保证命令留在历史里：命令栈容量为 0 时执行后即被丢弃。
	 */
	bool Apply(std::unique_ptr<Command> command);

private:
	class Impl;
	std::unique_ptr<Impl> m_impl;
};

CADPRACTICE_CORE_NAMESPACE_END
