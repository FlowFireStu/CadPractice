#include "Core/CommandStack.h"

#include <utility>
#include <vector>

#include "Core/Command.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

class CommandStack::Impl
{
public:
	explicit Impl(std::size_t capacity);

	/** @brief 历史栈，末尾是最近一条 */
	std::vector<std::unique_ptr<Command>> undoStack;

	/** @brief 被撤销的命令，末尾是最近一条可重做的 */
	std::vector<std::unique_ptr<Command>> redoStack;

	std::size_t capacity = 0;
};

CommandStack::Impl::Impl(std::size_t capacity)
	: capacity(capacity)
{
}

CommandStack::CommandStack(std::size_t capacity)
	: pImpl(std::make_unique<Impl>(capacity))
{
}

CommandStack::~CommandStack() = default;

void CommandStack::Execute(std::unique_ptr<Command> command)
{
	if (command == nullptr)
		return;

	command->Execute();

	pImpl->undoStack.push_back(std::move(command));
	pImpl->redoStack.clear();

	// 超出容量时丢弃最旧的记录。用 vector 而非 deque 是为了保持元素连续，
	// 删除头部是低频操作（每次只删一条），代价可接受。
	while (pImpl->undoStack.size() > pImpl->capacity)
	{
		pImpl->undoStack.erase(pImpl->undoStack.begin());
	}
}

bool CommandStack::Undo()
{
	if (pImpl->undoStack.empty())
		return false;

	std::unique_ptr<Command> command = std::move(pImpl->undoStack.back());
	pImpl->undoStack.pop_back();

	command->Undo();
	pImpl->redoStack.push_back(std::move(command));

	return true;
}

bool CommandStack::Redo()
{
	if (pImpl->redoStack.empty())
		return false;

	std::unique_ptr<Command> command = std::move(pImpl->redoStack.back());
	pImpl->redoStack.pop_back();

	command->Redo();
	pImpl->undoStack.push_back(std::move(command));

	return true;
}

bool CommandStack::CanUndo() const
{
	return !pImpl->undoStack.empty();
}

bool CommandStack::CanRedo() const
{
	return !pImpl->redoStack.empty();
}

CADPRACTICE_CORE_NAMESPACE_END
