#include "Command/CommandStack.h"

#include <utility>
#include <vector>

#include "Core/AppSignals.h"
#include "Command/Command.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

CommandStack::CommandStack(AppSignals& appSignals, std::size_t capacity)
	: m_appSignals(appSignals)
	, m_capacity(capacity)
{
}

CommandStack::~CommandStack() = default;

bool CommandStack::Execute(std::unique_ptr<Command> command)
{
	if (command == nullptr)
		return false;

	// 空转的命令不入栈：否则撤销一次没做事的操作毫无反应，且重做栈已被清空
	if (!command->Execute())
		return false;

	m_undoStack.push_back(std::move(command));
	m_redoStack.clear();

	// 超出容量时丢弃最旧的记录。用 vector 而非 deque 是为了保持元素连续，
	// 删除头部是低频操作（每次只删一条），代价可接受。
	while (m_undoStack.size() > m_capacity)
	{
		m_undoStack.erase(m_undoStack.begin());
	}

	m_appSignals.undoStateChanged.Emit();

	return true;
}

bool CommandStack::Undo()
{
	if (m_undoStack.empty())
		return false;

	std::unique_ptr<Command> command = std::move(m_undoStack.back());
	m_undoStack.pop_back();

	command->Undo();
	m_redoStack.push_back(std::move(command));

	m_appSignals.undoStateChanged.Emit();

	return true;
}

bool CommandStack::Redo()
{
	if (m_redoStack.empty())
		return false;

	std::unique_ptr<Command> command = std::move(m_redoStack.back());
	m_redoStack.pop_back();

	command->Redo();
	m_undoStack.push_back(std::move(command));

	m_appSignals.undoStateChanged.Emit();

	return true;
}

bool CommandStack::CanUndo() const
{
	return !m_undoStack.empty();
}

bool CommandStack::CanRedo() const
{
	return !m_redoStack.empty();
}

CADPRACTICE_CORE_NAMESPACE_END
