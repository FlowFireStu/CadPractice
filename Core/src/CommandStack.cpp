#include "Core/CommandStack.h"

#include <utility>
#include <vector>

#include "Core/AppSignals.h"
#include "Core/Command.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

class CommandStack::Impl
{
public:
	Impl(AppSignals& appSignals, std::size_t capacity);

	/** @brief 历史栈，末尾是最近一条 */
	std::vector<std::unique_ptr<Command>> undoStack;

	/** @brief 被撤销的命令，末尾是最近一条可重做的 */
	std::vector<std::unique_ptr<Command>> redoStack;

	AppSignals& appSignals;

	std::size_t capacity = 0;
};

CommandStack::Impl::Impl(AppSignals& appSignals, std::size_t capacity)
	: appSignals(appSignals)
	, capacity(capacity)
{
}

CommandStack::CommandStack(AppSignals& appSignals, std::size_t capacity)
	: m_impl(std::make_unique<Impl>(appSignals, capacity))
{
}

CommandStack::~CommandStack() = default;

void CommandStack::Execute(std::unique_ptr<Command> command)
{
	if (command == nullptr)
		return;

	// 空转的命令不入栈：否则撤销一次没做事的操作毫无反应，且重做栈已被清空
	if (!command->Execute())
		return;

	m_impl->undoStack.push_back(std::move(command));
	m_impl->redoStack.clear();

	// 超出容量时丢弃最旧的记录。用 vector 而非 deque 是为了保持元素连续，
	// 删除头部是低频操作（每次只删一条），代价可接受。
	while (m_impl->undoStack.size() > m_impl->capacity)
	{
		m_impl->undoStack.erase(m_impl->undoStack.begin());
	}

	m_impl->appSignals.undoStateChanged.Emit();
}

bool CommandStack::Undo()
{
	if (m_impl->undoStack.empty())
		return false;

	std::unique_ptr<Command> command = std::move(m_impl->undoStack.back());
	m_impl->undoStack.pop_back();

	command->Undo();
	m_impl->redoStack.push_back(std::move(command));

	m_impl->appSignals.undoStateChanged.Emit();

	return true;
}

bool CommandStack::Redo()
{
	if (m_impl->redoStack.empty())
		return false;

	std::unique_ptr<Command> command = std::move(m_impl->redoStack.back());
	m_impl->redoStack.pop_back();

	command->Redo();
	m_impl->undoStack.push_back(std::move(command));

	m_impl->appSignals.undoStateChanged.Emit();

	return true;
}

bool CommandStack::CanUndo() const
{
	return !m_impl->undoStack.empty();
}

bool CommandStack::CanRedo() const
{
	return !m_impl->redoStack.empty();
}

CADPRACTICE_CORE_NAMESPACE_END
