#include "UserInterface/MainWindow.h"

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <QAction>
#include <QEvent>
#include <QFileDialog>
#include <QKeyEvent>
#include <QMessageBox>
#include <QStatusBar>
#include <QString>
#include <QStringList>

#include "Core/AppController.h"
#include "Core/CommandStack.h"
#include "Core/Commands.h"
#include "Core/EntityId.h"
#include "Core/Scene.h"
#include "View/RenderView.h"
#include "SignalBridge.h"
#include "ui_MainWindow.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

/** @brief 窗口实现对象，界面对象也由它持有 */
class MainWindow::Impl
{
public:
	Impl(MainWindow* window, std::shared_ptr<Core::AppController> controller);
	~Impl();

	void OnActionAddBoxTriggered();
	void OnActionAddCylinderTriggered();
	void OnActionAddSphereTriggered();
	void OnActionAddLineTriggered();
	void OnActionAddRectangleTriggered();
	void OnActionClearAllTriggered();
	void OnActionUndoTriggered();
	void OnActionRedoTriggered();
	void OnActionRemoveSelectedTriggered();
	void OnActionOpenFileTriggered();

	/** @brief 取消当前操作，目前只有取消选中 */
	void CancelCurrentOperation();

	void OnViewLeftButtonPressed(double displayX, double displayY);
	void OnSelectionChanged();
	void OnEntitiesChanged();
	void OnUndoStateChanged();

	std::unique_ptr<Ui::MainWindowUi> ui;
	View::RenderView* view = nullptr;

	/** @brief 所属窗口，供对话框与提示框指定父对象 */
	QWidget* window = nullptr;

	std::shared_ptr<Core::AppController> controller;

	/** @brief 声明在 controller 之后：析构时先于 controller 断开信号 */
	std::unique_ptr<SignalBridge> bridge;
};

MainWindow::Impl::Impl(MainWindow* window, std::shared_ptr<Core::AppController> controller)
	: ui(new Ui::MainWindowUi)
	, window(window)
	, controller(std::move(controller))
{
	ui->setupUi(window);

	if (this->controller == nullptr)
	{
		this->controller = std::make_shared<Core::AppController>();
	}

	bridge = std::make_unique<SignalBridge>(this->controller->GetSignals());

	view = new View::RenderView(this->controller->GetRenderer(), ui->centralWidget);
	ui->renderLayout->addWidget(view);

	view->InstallKeyEventFilter(window);

	connect(ui->actionAddBox, &QAction::triggered, window, [this] { OnActionAddBoxTriggered(); });
	connect(ui->actionAddCylinder, &QAction::triggered, window, [this] { OnActionAddCylinderTriggered(); });
	connect(ui->actionAddSphere, &QAction::triggered, window, [this] { OnActionAddSphereTriggered(); });
	connect(ui->actionAddLine, &QAction::triggered, window, [this] { OnActionAddLineTriggered(); });
	connect(ui->actionAddRectangle, &QAction::triggered, window, [this] { OnActionAddRectangleTriggered(); });
	connect(ui->actionClearAll, &QAction::triggered, window, [this] { OnActionClearAllTriggered(); });
	connect(ui->actionUndo, &QAction::triggered, window, [this] { OnActionUndoTriggered(); });
	connect(ui->actionRedo, &QAction::triggered, window, [this] { OnActionRedoTriggered(); });
	connect(ui->actionRemoveSelected, &QAction::triggered, window, [this] { OnActionRemoveSelectedTriggered(); });
	connect(ui->actionOpenFile, &QAction::triggered, window, [this] { OnActionOpenFileTriggered(); });
	connect(ui->actionCancelSelection, &QAction::triggered, window, [this] { CancelCurrentOperation(); });
	connect(view, &View::RenderView::leftButtonPressed, window, [this](double displayX, double displayY) { OnViewLeftButtonPressed(displayX, displayY); });

	// 界面状态一律由信号驱动：新增操作不必记得手动刷新任何控件
	connect(bridge.get(), &SignalBridge::selectionChanged, window, [this] { OnSelectionChanged(); });
	connect(bridge.get(), &SignalBridge::entitiesChanged, window, [this] { OnEntitiesChanged(); });
	connect(bridge.get(), &SignalBridge::undoStateChanged, window, [this] { OnUndoStateChanged(); });

	// 启动时按当前状态初始化一次，此后的变化全部走信号
	OnSelectionChanged();
	OnEntitiesChanged();
	OnUndoStateChanged();
}

MainWindow::Impl::~Impl() = default;

void MainWindow::Impl::OnActionAddBoxTriggered()
{
	Core::Scene& scene = controller->GetScene();
	scene.GetCommandStack().Execute(std::make_unique<Core::AddBoxCommand>(scene));
}

void MainWindow::Impl::OnActionAddCylinderTriggered()
{
	Core::Scene& scene = controller->GetScene();
	scene.GetCommandStack().Execute(std::make_unique<Core::AddCylinderCommand>(scene));
}

void MainWindow::Impl::OnActionAddSphereTriggered()
{
	Core::Scene& scene = controller->GetScene();
	scene.GetCommandStack().Execute(std::make_unique<Core::AddSphereCommand>(scene));
}

void MainWindow::Impl::OnActionAddLineTriggered()
{
	Core::Scene& scene = controller->GetScene();
	scene.GetCommandStack().Execute(std::make_unique<Core::AddLineCommand>(scene));
}

void MainWindow::Impl::OnActionAddRectangleTriggered()
{
	Core::Scene& scene = controller->GetScene();
	scene.GetCommandStack().Execute(std::make_unique<Core::AddRectangleCommand>(scene));
}

void MainWindow::Impl::OnActionClearAllTriggered()
{
	Core::Scene& scene = controller->GetScene();
	scene.GetCommandStack().Execute(std::make_unique<Core::ClearEntitiesCommand>(scene));
}

void MainWindow::Impl::OnActionUndoTriggered()
{
	controller->GetScene().GetCommandStack().Undo();
}

void MainWindow::Impl::OnActionRedoTriggered()
{
	controller->GetScene().GetCommandStack().Redo();
}

void MainWindow::Impl::OnActionRemoveSelectedTriggered()
{
	Core::Scene& scene = controller->GetScene();
	const std::vector<Core::EntityId> ids = scene.GetSelectedEntityIds();

	if (ids.empty())
		return;

	// 一条命令删一批：信号只发一次，撤销只回退一步
	scene.GetCommandStack().Execute(std::make_unique<Core::RemoveEntitiesCommand>(scene, ids));
}

void MainWindow::Impl::CancelCurrentOperation()
{
	controller->GetScene().ClearSelection();
}

namespace
{
	/** @brief 按能力列表拼出文件对话框的过滤器，格式名不在此处写死 */
	QString BuildFileFilter(const std::vector<std::string>& extensions)
	{
		QStringList patterns;

		for (const std::string& extension : extensions)
		{
			patterns.append(QStringLiteral("*.") + QString::fromStdString(extension));
		}

		return QStringLiteral("几何文件 (%1);;全部文件 (*)").arg(patterns.join(QLatin1Char(' ')));
	}

	/** @brief 把导入状态转成用户能看懂的原因 */
	QString DescribeImportFailure(Core::ImportStatus status)
	{
		switch (status)
		{
		case Core::ImportStatus::FileNotFound:
			return QStringLiteral("文件不存在或无法读取。");
		case Core::ImportStatus::UnsupportedFormat:
			return QStringLiteral("不支持该文件格式，目前只支持 STEP 与 IGES。");
		case Core::ImportStatus::ParseFailed:
			return QStringLiteral("文件解析失败，可能已损坏或版本不受支持。");
		case Core::ImportStatus::Success:
			break;
		}

		return QString();
	}
}

void MainWindow::Impl::OnActionOpenFileTriggered()
{
	Core::Scene& scene = controller->GetScene();

	const QString filter = BuildFileFilter(Core::ImportShapesCommand::SupportedExtensions());
	const QString path = QFileDialog::getOpenFileName(window, QStringLiteral("打开几何文件"), QString(), filter);

	if (path.isEmpty())
		return;

	// 读取发生在命令构造里，失败原因随命令对象返回；成功才交给命令栈入历史
	auto command = std::make_unique<Core::ImportShapesCommand>(scene, path.toStdString());

	if (command->GetStatus() != Core::ImportStatus::Success)
	{
		QMessageBox::warning(window, QStringLiteral("导入失败"), DescribeImportFailure(command->GetStatus()));

		return;
	}

	scene.GetCommandStack().Execute(std::move(command));
}

void MainWindow::Impl::OnViewLeftButtonPressed(double displayX, double displayY)
{
	controller->GetScene().SelectAt(displayX, displayY);
}

void MainWindow::Impl::OnSelectionChanged()
{
	const std::vector<Core::EntitySummary> selected = controller->GetScene().GetSelectedEntities();

	ui->actionRemoveSelected->setEnabled(!selected.empty());

	if (selected.empty())
	{
		ui->statusBar->clearMessage();
	}
	else if (selected.size() == 1)
	{
		ui->statusBar->showMessage(QStringLiteral("已选中：%1（标识 %2）")
			.arg(QString::fromStdString(selected.front().typeName))
			.arg(selected.front().id));
	}
	else
	{
		ui->statusBar->showMessage(QStringLiteral("已选中 %1 个实体").arg(selected.size()));
	}

	view->Render();
}

void MainWindow::Impl::OnEntitiesChanged()
{
	Core::Scene& scene = controller->GetScene();
	bool enabled = scene.GetEntityCount() > 0;
	ui->actionClearAll->setEnabled(enabled);
	scene.FitView();
	view->Render();
}

void MainWindow::Impl::OnUndoStateChanged()
{
	const Core::CommandStack& stack = controller->GetScene().GetCommandStack();

	ui->actionUndo->setEnabled(stack.CanUndo());
	ui->actionRedo->setEnabled(stack.CanRedo());
}

MainWindow::MainWindow(QWidget* parent)
	: MainWindow(nullptr, parent)
{
}

MainWindow::MainWindow(std::shared_ptr<Core::AppController> controller, QWidget* parent)
	: QMainWindow(parent)
	, m_impl(std::make_unique<Impl>(this, std::move(controller)))
{
}

MainWindow::~MainWindow() = default;

bool MainWindow::eventFilter(QObject* watched, QEvent* event)
{
	if (m_impl == nullptr)
		return QMainWindow::eventFilter(watched, event);

	// 过滤器只装在渲染控件上，来源无需比对；按键必须在此拦截，
	// 渲染控件自己处理 event()，窗口的 keyPressEvent 收不到
	if (event->type() == QEvent::KeyPress)
	{
		auto* keyEvent = static_cast<QKeyEvent*>(event);

		if (keyEvent->key() == Qt::Key_Escape && keyEvent->modifiers() == Qt::NoModifier)
		{
			m_impl->CancelCurrentOperation();
			return true;
		}
	}

	return QMainWindow::eventFilter(watched, event);
}

CADPRACTICE_USERINTERFACE_NAMESPACE_END
