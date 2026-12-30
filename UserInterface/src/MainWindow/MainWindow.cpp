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
#include <QMetaObject>
#include <QPointer>
#include <QPoint>
#include <QSize>
#include <QStatusBar>
#include <QString>
#include <QVariant>

#include "Core/AppController.h"
#include "Core/EntityId.h"
#include "Core/GeometryData.h"
#include "Core/SceneEditor.h"
#include "Core/SelectionMode.h"
#include "View/RenderView.h"
#include "Helpers/SignalBridge.h"
#include "PrimitiveDialogs/PrimitiveDialogs.h"
#include "ToolWindows/Boolean/CommonPanel.h"
#include "ToolWindows/Boolean/CutPanel.h"
#include "ToolWindows/Boolean/UnionPanel.h"
#include "ToolWindows/ToolPanel.h"
#include "ToolWindows/ToolWindow.h"
#include "ToolWindows/Transform/MirrorPanel.h"
#include "ToolWindows/Transform/RotatePanel.h"
#include "ToolWindows/Transform/TranslatePanel.h"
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
	void OnActionAddLineTriggered();
	void OnActionAddRectangleTriggered();
	void OnActionClearAllTriggered();
	void OnActionUndoTriggered();
	void OnActionRedoTriggered();
	void OnActionRemoveSelectedTriggered();
	void OnActionTranslateSelectedTriggered();
	void OnActionRotateSelectedTriggered();
	void OnActionMirrorSelectedTriggered();
	void OnActionBooleanFuseTriggered();
	void OnActionBooleanCutTriggered();
	void OnActionBooleanCommonTriggered();
	void OnActionOpenFileTriggered();
	void OnActionSelectTriggered(QAction* action, bool checked);

	void OnViewLeftButtonPressed(double displayX, double displayY);
	void OnViewMouseMoved(double displayX, double displayY);
	void OnViewMouseLeft();
	void OnSelectionModeChanged();
	void OnHoverChanged();
	void OnSelectionChanged();
	void OnEntitiesChanged();
	void OnUndoStateChanged();

	void EnterSelectionMode(Core::SelectionMode mode);
	void CancelSelection();
	void CancelCurrent();

	void CloseToolWindow();
	void OpenToolWindow(ToolPanel* panel, const QString& title);

	void ShowCreationFailure();
	void RequestRender();

	/** @brief 所属窗口，供对话框与提示框指定父对象 */
	QMainWindow* window = nullptr;

	std::unique_ptr<Ui::MainWindowUi> ui;
	View::RenderView* view = nullptr;
	/** @brief 唯一的工具窗口与当前内容；关闭即销毁，由 QPointer 自动置空 */
	QPointer<ToolWindow> toolWindow;
	/** @brief 常驻状态栏的模式提示。用常驻控件而非 showMessage，避免与选中信息互相覆盖 */
	QLabel* modeLabel = nullptr;

	/** @brief 选择模式的互斥动作组，未进入任何模式时全部未选中 */
	QActionGroup* selectActions = nullptr;

	std::shared_ptr<Core::AppController> controller;

	/** @brief 声明在 controller 之后：析构时先于 controller 断开信号 */
	std::unique_ptr<SignalBridge> bridge;

	/** @brief 已向事件循环投递重绘请求，避免同一轮多次全量渲染 */
	bool renderPending = false;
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

	const std::pair<QAction*, Core::SelectionMode> modeActions[]
	{
		{ ui->actionSelectVertex, Core::SelectionMode::Vertex },
		{ ui->actionSelectEdge, Core::SelectionMode::Edge },
		{ ui->actionSelectFace, Core::SelectionMode::Face },
		{ ui->actionSelectSolid, Core::SelectionMode::Solid },
	};

	for (const auto& entry : modeActions)
	{
		QAction* action = entry.first;
		action->setData(static_cast<int>(entry.second));
		selectActions->addAction(action);
		connect(action, &QAction::triggered, window, [this, action](bool checked) { OnActionSelectTriggered(action, checked); });
	}

	connect(ui->actionOpenFile, &QAction::triggered, window, [this] { OnActionOpenFileTriggered(); });
	connect(ui->actionAddBox, &QAction::triggered, window, [this] { OnActionAddBoxTriggered(); });
	connect(ui->actionAddCylinder, &QAction::triggered, window, [this] { OnActionAddCylinderTriggered(); });
	connect(ui->actionAddSphere, &QAction::triggered, window, [this] { OnActionAddSphereTriggered(); });
	connect(ui->actionAddLine, &QAction::triggered, window, [this] { OnActionAddLineTriggered(); });
	connect(ui->actionAddRectangle, &QAction::triggered, window, [this] { OnActionAddRectangleTriggered(); });
	connect(ui->actionClearAll, &QAction::triggered, window, [this] { OnActionClearAllTriggered(); });
	connect(ui->actionUndo, &QAction::triggered, window, [this] { OnActionUndoTriggered(); });
	connect(ui->actionRedo, &QAction::triggered, window, [this] { OnActionRedoTriggered(); });
	connect(ui->actionRemoveSelected, &QAction::triggered, window, [this] { OnActionRemoveSelectedTriggered(); });
	connect(ui->actionTranslateSelected, &QAction::triggered, window, [this] { OnActionTranslateSelectedTriggered(); });
	connect(ui->actionRotateSelected, &QAction::triggered, window, [this] { OnActionRotateSelectedTriggered(); });
	connect(ui->actionMirrorSelected, &QAction::triggered, window, [this] { OnActionMirrorSelectedTriggered(); });
	connect(ui->actionBooleanFuse, &QAction::triggered, window, [this] { OnActionBooleanFuseTriggered(); });
	connect(ui->actionBooleanCut, &QAction::triggered, window, [this] { OnActionBooleanCutTriggered(); });
	connect(ui->actionBooleanCommon, &QAction::triggered, window, [this] { OnActionBooleanCommonTriggered(); });
	connect(ui->actionCancelSelection, &QAction::triggered, window, [this] { CancelSelection(); });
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
	OnSelectionModeChanged();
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

	Core::EntityId id = controller->GetSceneEditor().AddBox(dialog.Anchor(), dialog.Size());
	if (id == 0)
	{
		ShowCreationFailure();
	}
}

void MainWindow::Impl::OnActionAddCylinderTriggered()
{
	CylinderDialog dialog(window);

	if (dialog.exec() != QDialog::Accepted)
		return;

	Core::EntityId id = controller->GetSceneEditor().AddCylinder(dialog.Anchor(), dialog.Radius(), dialog.Height());
	if (id == 0)
	{
		ShowCreationFailure();
	}
}

void MainWindow::Impl::OnActionAddSphereTriggered()
{
	SphereDialog dialog(window);

	if (dialog.exec() != QDialog::Accepted)
		return;

	Core::EntityId id = controller->GetSceneEditor().AddSphere(dialog.Center(), dialog.Radius());
	if (id == 0)
	{
		ShowCreationFailure();
	}
}

void MainWindow::Impl::OnActionAddLineTriggered()
{
	LineDialog dialog(window);

	if (dialog.exec() != QDialog::Accepted)
		return;

	Core::EntityId id = controller->GetSceneEditor().AddLine(dialog.From(), dialog.To());
	if (id == 0)
	{
		ShowCreationFailure();
	}
}

void MainWindow::Impl::OnActionAddRectangleTriggered()
{
	RectangleDialog dialog(window);

	if (dialog.exec() != QDialog::Accepted)
		return;

	Core::EntityId id = controller->GetSceneEditor().AddRectangle(dialog.Anchor(), dialog.SizeX(), dialog.SizeY());
	if (id == 0)
	{
		ShowCreationFailure();
	}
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

void MainWindow::Impl::OnActionTranslateSelectedTriggered()
{
	CloseToolWindow();
	OpenToolWindow(new TranslatePanel(controller->GetSceneEditor(), *bridge), MainWindow::tr("平移"));
}

void MainWindow::Impl::OnActionRotateSelectedTriggered()
{
	CloseToolWindow();
	OpenToolWindow(new RotatePanel(controller->GetSceneEditor(), *bridge), MainWindow::tr("旋转"));
}

void MainWindow::Impl::OnActionMirrorSelectedTriggered()
{
	CloseToolWindow();
	OpenToolWindow(new MirrorPanel(controller->GetSceneEditor(), *bridge), MainWindow::tr("镜像"));
}

void MainWindow::Impl::OnActionBooleanFuseTriggered()
{
	CloseToolWindow();
	OpenToolWindow(new UnionPanel(controller->GetSceneEditor(), *bridge), MainWindow::tr("布尔 · 并"));
}

void MainWindow::Impl::OnActionBooleanCutTriggered()
{
	CloseToolWindow();
	OpenToolWindow(new CutPanel(controller->GetSceneEditor(), *bridge), MainWindow::tr("布尔 · 差"));
}

void MainWindow::Impl::OnActionBooleanCommonTriggered()
{
	CloseToolWindow();
	OpenToolWindow(new CommonPanel(controller->GetSceneEditor(), *bridge), MainWindow::tr("布尔 · 交"));
}

void MainWindow::Impl::OnActionOpenFileTriggered()
{
	const QString title = MainWindow::tr("打开几何文件");
	const QString filter = MainWindow::tr("STEP (*.step *.stp);;IGES (*.iges *.igs)");
	const QString path = QFileDialog::getOpenFileName(window, title, QString(), filter);

	if (path.isEmpty())
		return;

	const Core::ImportStatus status = controller->GetSceneEditor().ImportShapes(path.toStdString());

	if (status != Core::ImportStatus::Success)
	{
		QMessageBox::warning(window, MainWindow::tr("导入失败"), DescribeImportFailure(status));
	}
}

void MainWindow::Impl::OnActionSelectTriggered(QAction* action, bool checked)
{
	if (!checked)
	{
		EnterSelectionMode(Core::SelectionMode::None);
		return;
	}

	EnterSelectionMode(static_cast<Core::SelectionMode>(action->data().toInt()));
}

void MainWindow::Impl::OnViewLeftButtonPressed(double displayX, double displayY)
{
	controller->GetSceneEditor().SelectAt(displayX, displayY);
}

void MainWindow::Impl::OnViewMouseMoved(double displayX, double displayY)
{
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

	for (QAction* action : selectActions->actions())
	{
		action->setChecked(action->data().toInt() == static_cast<int>(mode));
	}

	view->SetCursorShape(mode == Core::SelectionMode::None ? Qt::ArrowCursor : Qt::CrossCursor);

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
	case Core::SelectionMode::Shape:
		modeLabel->setText(MainWindow::tr("正在选择：形状"));
		break;
	case Core::SelectionMode::None:
		modeLabel->clear();
		break;
	}
}

void MainWindow::Impl::OnHoverChanged()
{
	RequestRender();
}

void MainWindow::Impl::OnSelectionChanged()
{
	const std::vector<Core::EntitySummary> selected = controller->GetSceneEditor().GetSelectedEntitySummaries();

	ui->actionRemoveSelected->setEnabled(!selected.empty());

	if (selected.empty())
	{
		ui->statusBar->clearMessage();
	}
	else if (selected.size() == 1)
	{
		const QString typeName = QString::fromStdString(selected.front().typeName);
		const QString message = MainWindow::tr("已选中：%1（标识 %2）").arg(typeName).arg(selected.front().id);
		ui->statusBar->showMessage(message);
	}
	else
	{
		ui->statusBar->showMessage(MainWindow::tr("已选中 %1 个实体").arg(selected.size()));
	}

	RequestRender();
}

void MainWindow::Impl::OnEntitiesChanged()
{
	Core::SceneEditor& editor = controller->GetSceneEditor();

	ui->actionClearAll->setEnabled(editor.GetEntityCount() > 0);
	editor.FitView();
	RequestRender();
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

void MainWindow::Impl::CancelCurrent()
{
	Core::SceneEditor& editor = controller->GetSceneEditor();

	if (editor.GetSelectionMode() != Core::SelectionMode::None)
	{
		EnterSelectionMode(Core::SelectionMode::None);
	}
	else
	{
		CancelSelection();
	}
}

void MainWindow::Impl::CloseToolWindow()
{
	if (toolWindow != nullptr)
		toolWindow->close();
}

void MainWindow::Impl::OpenToolWindow(ToolPanel* panel, const QString& title)
{
	// 打开窗口时先退出已有选择模式，和窗口关闭时的退出保持对称
	controller->GetSceneEditor().SetSelectionMode(Core::SelectionMode::None);

	auto* tool = new ToolWindow(title, window);
	tool->SetContent(panel);
	tool->adjustSize();

	// 默认停在渲染区右上角内侧，与边缘留出间距；move 使用顶层窗口含边框的位置
	constexpr int Margin = 12;
	const QPoint anchor = view->mapToGlobal(QPoint(view->width() - Margin, Margin));
	const QSize frameSize = tool->frameGeometry().size();
	tool->move(anchor.x() - frameSize.width(), anchor.y());
	tool->show();
	tool->raise();
	tool->activateWindow();

	connect(panel, &ToolPanel::applied, tool, &QDialog::close);

	// 窗口关闭时退出选择模式；finished 在窗口仍存活时发出，不会像 destroyed 那样在对象析构中途回调
	connect(tool, &QDialog::finished, window, [this]
	{
		controller->GetSceneEditor().SetSelectionMode(Core::SelectionMode::None);
	});

	toolWindow = tool;
}

void MainWindow::Impl::ShowCreationFailure()
{
	QMessageBox::warning(window, MainWindow::tr("创建失败"), MainWindow::tr("无法创建几何体，请检查输入的尺寸与位置。"));
}

void MainWindow::Impl::RequestRender()
{
	if (renderPending)
		return;

	renderPending = true;
	QMetaObject::invokeMethod(window, [this] {
		renderPending = false;
		view->Render();
	}, Qt::QueuedConnection);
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
			m_impl->CancelCurrent();
			return true;
		}
	}

	return QMainWindow::eventFilter(watched, event);
}

CADPRACTICE_USERINTERFACE_NAMESPACE_END
