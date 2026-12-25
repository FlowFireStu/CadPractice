#include "ToolWindow.h"

#include <QCloseEvent>
#include <QVBoxLayout>

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

ToolWindow::ToolWindow(const QString& title, QWidget* parent)
	: QDialog(parent)
{
	setWindowTitle(title);
	setModal(false);
	setAttribute(Qt::WA_DeleteOnClose, true);

	m_layout = new QVBoxLayout(this);
	m_layout->setContentsMargins(0, 0, 0, 0);
}

ToolWindow::~ToolWindow() = default;

void ToolWindow::SetContent(QWidget* content)
{
	if (m_content == content)
		return;

	if (m_content != nullptr)
	{
		m_layout->removeWidget(m_content);
		delete m_content;
	}

	m_content = content;

	if (m_content != nullptr)
	{
		m_layout->addWidget(m_content);
	}
}

CADPRACTICE_USERINTERFACE_NAMESPACE_END
