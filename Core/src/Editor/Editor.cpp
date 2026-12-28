#include "Core/Editor.h"

#include <utility>

#include "Core/AppSignals.h"
#include "Command/Command.h"
#include "Command/CommandStack.h"

CADPRACTICE_CORE_NAMESPACE_BEGIN

class Editor::Impl
{
public:
	explicit Impl(AppSignals& appSignals)
		: commandStack(appSignals)
	{
	}

	CommandStack commandStack;
};

Editor::Editor(AppSignals& appSignals)
	: m_impl(std::make_unique<Impl>(appSignals))
{
}

Editor::~Editor() = default;

bool Editor::Undo()
{
	return m_impl->commandStack.Undo();
}

bool Editor::Redo()
{
	return m_impl->commandStack.Redo();
}

bool Editor::CanUndo() const
{
	return m_impl->commandStack.CanUndo();
}

bool Editor::CanRedo() const
{
	return m_impl->commandStack.CanRedo();
}

bool Editor::Apply(std::unique_ptr<Command> command)
{
	return m_impl->commandStack.Execute(std::move(command));
}

CADPRACTICE_CORE_NAMESPACE_END
