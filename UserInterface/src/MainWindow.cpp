#include "UserInterface/MainWindow.h"

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <QAction>
#include <qactiongroup.h>
#include <QActionGroup>
#include <QEvent>
#include <QFileDialog>
#include <QKeyEvent>
#include <QLabel>
#include <QMessageBox>
#include <QStatusBar>
#include <QString>

#include "Core/AppController.h"
#include "Core/EntityId.h"
#include "Core/GeometryData.h"
#include "Core/SceneEditor.h"
#include "Core/SelectionMode.h"
#include "View/RenderView.h"
#include "PrimitiveDialogs.h"
#include "SignalBridge.h"
#include "ui_MainWindow.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

namespace
{
	/** @brief 把导入状态转成用户能看懂的原因 */
	QString DescribeImportFailure(Core::ImportStatus status)
	{
		switch (status)
		{
		case Core::ImportStatus::FileNotFound:
			return MainWindow::tr("文件不存在或无法读取。");
		case Core::ImportStatus::UnsupportedFormat:
			return MainWindow::tr("不支持该文件格式，目前只支持 STEP 与 IGES。");
		case Core::ImportStatus::ParseFailed:
			return MainWindow::tr("文件解析失败，可能已损坏或版本不受支持。");
		case Core::ImportStatus::ApplyFailed:
			return MainWindow::tr("无法将形状加入场景。");
		case Core::ImportStatus::Success:
			break;
		}

		return QString();
	}
}

/** @brief 窗口实现对象，界面对象也由它持有 */
class MainWindow::Impl
{
public:
	Impl(QMainWindow* window, std::shared_ptr<Core::AppController> controller);
	~Impl();

	void OnActionAddBoxTriggered();
	void OnActionAddCylinderTriggered();
	void OnActionAddSphereTriggered();
	void OnActionClearAllTriggered();
	void OnActionUndoTriggered();
	void OnActionRedoTriggered();
	void OnActionRemoveSelectedTriggered();
	void OnActionOpenFileTriggered();

	void OnViewLeftButtonPressed(double displayX, double displayY);
	void OnViewMouseMoved(double displayX, double displayY);
	void OnViewMouseLeft();
	void OnSelectionModeChanged();
	void OnHoverChanged();
	void OnSelectionChanged();
	void OnEntitiesChanged();
	void OnUndoStateChanged();

	/** @brief 进入某个选择模式，None 表示退出选择 */
	void EnterSelectionMode(Core::SelectionMode mode);
	/** @brief 清空选择，不改变选择模式 */
	void CancelSelection();

	/** @brief 所属窗口，供对话框与提示框指定父对象 */
	QMainWindow* window = nullptr;

	std::unique_ptr<Ui::MainWindowUi> ui;
	View::RenderView* view = nullptr;

	/** @brief 常驻状态栏的模式提示。用常驻控件而非 showMessage，避免与选中信息互相覆盖 */
	QLabel* modeLabel = nullptr;

	/** @brief 选择模式的互斥动作组，未进入任何模式时全部未选中 */
	QActionGroup* selectActions = nullptr;

	std::shared_ptr<Core::AppController> controller;

	/** @brief 声明在 controller 之后：析构时先于 controller 断开信号 */
	std::unique_ptr<SignalBridge> bridge;
};

MainWindow::Impl::Impl(QMainWindow* window, std::shared_ptr<Core::AppController> controller)
	: window(window)
	, ui(new Ui::MainWindowUi)
	, modeLabel(new QLabel(window))
	, selectActions(new QActionGroup(window))
	, controller(std::move(controller))
{
	ui->setupUi(window);

	if (this->controller == nullptr)
	{
		this->controller = std::make_shared<Core::AppController>();
	}

	bridge = std::make_unique<SignalBridge>(this->controller->GetSignals());

	view = new View::RenderView(this->controller->GetRenderer(), ui->centralWidget);
	view->InstallKeyEventFilter(window);

	ui->renderLayout->addWidget(view);
	ui->statusBar->addPermanentWidget(modeLabel);

	// 四种粒度互斥：动作组保证任一时刻至多一个被勾选
	selectActions->setExclusive(true);
	selectActions->setExclusionPolicy(QActionGroup::ExclusionPolicy::ExclusiveOptional);
	selectActions->addAction(ui->actionSelectVertex);
	selectActions->addAction(ui->actionSelectEdge);
	selectActions->addAction(ui->actionSelectFace);
	selectActions->addAction(ui->actionSelectSolid);

	connect(ui->actionOpenFile, &QAction::triggered, window, [this] { OnActionOpenFileTriggered(); });
	connect(ui->actionAddBox, &QAction::triggered, window, [this] { OnActionAddBoxTriggered(); });
	connect(ui->actionAddCylinder, &QAction::triggered, window, [this] { OnActionAddCylinderTriggered(); });
	connect(ui->actionAddSphere, &QAction::triggered, window, [this] { OnActionAddSphereTriggered(); });
	connect(ui->actionClearAll, &QAction::triggered, window, [this] { OnActionClearAllTriggered(); });
	connect(ui->actionUndo, &QAction::triggered, window, [this] { OnActionUndoTriggered(); });
	connect(ui->actionRedo, &QAction::triggered, window, [this] { OnActionRedoTriggered(); });
	connect(ui->actionRemoveSelected, &QAction::triggered, window, [this] { OnActionRemoveSelectedTriggered(); });
	connect(ui->actionCancelSelection, &QAction::triggered, window, [this] { CancelSelection(); });
	connect(ui->actionSelectVertex, &QAction::triggered, window, [this] { EnterSelectionMode(Core::SelectionMode::Vertex); });
	connect(ui->actionSelectEdge, &QAction::triggered, window, [this] { EnterSelectionMode(Core::SelectionMode::Edge); });
	connect(ui->actionSelectFace, &QAction::triggered, window, [this] { EnterSelectionMode(Core::SelectionMode::Face); });
	connect(ui->actionSelectSolid, &QAction::triggered, window, [this] { EnterSelectionMode(Core::SelectionMode::Solid); });
	connect(ui->actionExitSelectionMode, &QAction::triggered, window, [this] { EnterSelectionMode(Core::SelectionMode::None); });
	connect(view, &View::RenderView::leftButtonPressed, window, [this](double displayX, double displayY) { OnViewLeftButtonPressed(displayX, displayY); });
	connect(view, &View::RenderView::mouseMoved, window, [this](double displayX, double displayY) { OnViewMouseMoved(displayX, displayY); });
	connect(view, &View::RenderView::mouseLeft, window, [this] { OnViewMouseLeft(); });

	// 界面状态一律由信号驱动：新增操作不必记得手动刷新任何控件
	connect(bridge.get(), &SignalBridge::entitiesChanged, window, [this] { OnEntitiesChanged(); });
	connect(bridge.get(), &SignalBridge::selectionModeChanged, window, [this] { OnSelectionModeChanged(); });
	connect(bridge.get(), &SignalBridge::hoverChanged, window, [this] { OnHoverChanged(); });
	connect(bridge.get(), &SignalBridge::selectionChanged, window, [this] { OnSelectionChanged(); });
	connect(bridge.get(), &SignalBridge::undoStateChanged, window, [this] { OnUndoStateChanged(); });

	// 启动时按当前状态初始化一次，此后的变化全部走信号
	OnSelectionChanged();
	OnHoverChanged();
	OnEntitiesChanged();
	OnUndoStateChanged();
}

MainWindow::Impl::~Impl() = default;

void MainWindow::Impl::OnActionAddBoxTriggered()
{
	BoxDialog dialog(window);

	if (dialog.exec() != QDialog::Accepted)
		return;

	controller->GetSceneEditor().AddBox(dialog.Anchor(), dialog.Size());
}

void MainWindow::Impl::OnActionAddCylinderTriggered()
{
	CylinderDialog dialog(window);

	if (dialog.exec() != QDialog::Accepted)
		return;

	controller->GetSceneEditor().AddCylinder(dialog.Anchor(), dialog.Radius(), dialog.Height());
}

void MainWindow::Impl::OnActionAddSphereTriggered()
{
	SphereDialog dialog(window);

	if (dialog.exec() != QDialog::Accepted)
		return;

	controller->GetSceneEditor().AddSphere(dialog.Center(), dialog.Radius());
}

void MainWindow::Impl::OnActionClearAllTriggered()
{
	controller->GetSceneEditor().RemoveAll();
}

void MainWindow::Impl::OnActionUndoTriggered()
{
	controller->GetSceneEditor().Undo();
}

void MainWindow::Impl::OnActionRedoTriggered()
{
	controller->GetSceneEditor().Redo();
}

void MainWindow::Impl::OnActionRemoveSelectedTriggered()
{
	controller->GetSceneEditor().RemoveSelected();
}

void MainWindow::Impl::OnActionOpenFileTriggered()
{
	const QString path = QFileDialog::getOpenFileName(
		window,
		MainWindow::tr("打开几何文件"),
		QString(),
		MainWindow::tr("STEP (*.step *.stp);;IGES (*.iges *.igs)"));

	if (path.isEmpty())
		return;

	const Core::ImportStatus status = controller->GetSceneEditor().ImportShapes(path.toStdString());

	if (status != Core::ImportStatus::Success)
	{
		QMessageBox::warning(window, MainWindow::tr("导入失败"), DescribeImportFailure(status));
	}
}

void MainWindow::Impl::OnViewLeftButtonPressed(double displayX, double displayY)
{
	// 未进入任何选择模式时左键不产生任何效果
	if (controller->GetSceneEditor().GetSelectionMode() == Core::SelectionMode::None)
		return;

	controller->GetSceneEditor().SelectAt(displayX, displayY);
}

void MainWindow::Impl::OnViewMouseMoved(double displayX, double displayY)
{
	if (controller->GetSceneEditor().GetSelectionMode() == Core::SelectionMode::None)
		return;

	// 每次都拾取，由场景判断悬停目标是否改变；变了才发信号，重绘随之发生
	controller->GetSceneEditor().HoverAt(displayX, displayY);
}

void MainWindow::Impl::OnViewMouseLeft()
{
	controller->GetSceneEditor().ClearHover();
}

void MainWindow::Impl::OnSelectionModeChanged()
{
	const Core::SelectionMode mode = controller->GetSceneEditor().GetSelectionMode();
	const bool active = mode != Core::SelectionMode::None;

	if (!active)
	{
		for (QAction* action : selectActions->actions())
		{
			action->setChecked(false);
		}
	}

	view->SetCursorShape(active ? Qt::CrossCursor : Qt::ArrowCursor);

	switch (mode)
	{
	case Core::SelectionMode::Vertex:
		modeLabel->setText(MainWindow::tr("正在选择：点"));
		break;
	case Core::SelectionMode::Edge:
		modeLabel->setText(MainWindow::tr("正在选择：线"));
		break;
	case Core::SelectionMode::Face:
		modeLabel->setText(MainWindow::tr("正在选择：面"));
		break;
	case Core::SelectionMode::Solid:
		modeLabel->setText(MainWindow::tr("正在选择：体"));
		break;
	case Core::SelectionMode::None:
		modeLabel->clear();
		break;
	}
}

void MainWindow::Impl::OnHoverChanged()
{
	view->Render();
}

void MainWindow::Impl::OnSelectionChanged()
{
	const std::vector<Core::EntitySummary> selected = controller->GetSceneEditor().GetSelectedEntities();

	ui->actionRemoveSelected->setEnabled(!selected.empty());

	if (selected.empty())
	{
		ui->statusBar->clearMessage();
	}
	else if (selected.size() == 1)
	{
		ui->statusBar->showMessage(MainWindow::tr("已选中：%1（标识 %2）")
			.arg(QString::fromStdString(selected.front().typeName))
			.arg(selected.front().id));
	}
	else
	{
		ui->statusBar->showMessage(MainWindow::tr("已选中 %1 个实体").arg(selected.size()));
	}

	view->Render();
}

void MainWindow::Impl::OnEntitiesChanged()
{
	Core::SceneEditor& editor = controller->GetSceneEditor();

	ui->actionClearAll->setEnabled(editor.GetEntityCount() > 0);
	editor.FitView();
	view->Render();
}

void MainWindow::Impl::OnUndoStateChanged()
{
	const Core::SceneEditor& editor = controller->GetSceneEditor();

	ui->actionUndo->setEnabled(editor.CanUndo());
	ui->actionRedo->setEnabled(editor.CanRedo());
}

void MainWindow::Impl::EnterSelectionMode(Core::SelectionMode mode)
{
	controller->GetSceneEditor().SetSelectionMode(mode);
}

void MainWindow::Impl::CancelSelection()
{
	controller->GetSceneEditor().ClearSelection();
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
			m_impl->EnterSelectionMode(Core::SelectionMode::None);
			return true;
		}
	}

	return QMainWindow::eventFilter(watched, event);
}

CADPRACTICE_USERINTERFACE_NAMESPACE_END
