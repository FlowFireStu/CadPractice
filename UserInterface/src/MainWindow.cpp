#include "UserInterface/MainWindow.h"

#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <QAction>
#include <QEvent>
#include <QKeyEvent>
#include <QStatusBar>
#include <QString>
#include <QVTKOpenGLNativeWidget.h>
#include <vtkCallbackCommand.h>
#include <vtkCommand.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkObject.h>
#include <vtkObjectFactory.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkRenderer.h>
#include <vtkSmartPointer.h>

#include "Core/AppController.h"
#include "Core/CommandStack.h"
#include "Core/Commands.h"
#include "Core/EntityId.h"
#include "Core/Scene.h"
#include "Render/Renderer.h"
#include "Render/detail/VtkRendererAccess.h"
#include "SignalBridge.h"
#include "ui_MainWindow.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

namespace
{
	/**
	 * @brief 左键选择、右键旋转的交互样式
	 *
	 * 默认 trackball 的左键是旋转、右键是缩放，与点选冲突。
	 * 这里把左键留空（选择由 observer 处理），右键复用基类的旋转按下/松开。
	 * 松开必须成对调用基类 OnLeftButtonUp，否则旋转状态不会结束。
	 */
	class SelectionStyle : public vtkInteractorStyleTrackballCamera
	{
	public:
		vtkTypeMacro(SelectionStyle, vtkInteractorStyleTrackballCamera);
		static SelectionStyle* New();

		void OnLeftButtonDown() override {}
		void OnRightButtonDown() override { vtkInteractorStyleTrackballCamera::OnLeftButtonDown(); }
		void OnRightButtonUp() override { vtkInteractorStyleTrackballCamera::OnLeftButtonUp(); }
	};

	vtkStandardNewMacro(SelectionStyle);
}

/** @brief 窗口实现对象，界面对象也由它持有 */
class MainWindow::Impl
{
public:
	Impl(MainWindow* window, std::shared_ptr<Core::AppController> controller);
	~Impl();

	/** @brief 重绘渲染视图 */
	void Render();

	void OnActionAddBoxTriggered();
	void OnActionAddCylinderTriggered();
	void OnActionAddSphereTriggered();
	void OnActionAddLineTriggered();
	void OnActionAddRectangleTriggered();
	void OnActionClearAllTriggered();
	void OnActionUndoTriggered();
	void OnActionRedoTriggered();

	/** @brief 删除当前选中的实体，未选中时什么都不做 */
	void OnActionRemoveSelectedTriggered();

	/** @brief 取消当前操作，目前只有取消选中 */
	void CancelCurrentOperation();

	/** @brief 左键按下时选中命中的实体 */
	void OnLeftButtonPressed();

	/** @brief VTK 回调的静态入口，把调用转给所属 Impl */
	static void OnVtkLeftButtonPressed(vtkObject* caller, unsigned long event, void* clientData, void* callData);

	/** @brief 选中集合变化后刷新状态栏与删除菜单 */
	void OnSelectionChanged();

	/** @brief 实体集合变化后刷新清空菜单、取景并重绘 */
	void OnEntityCountChanged();

	/** @brief 撤销可用性变化后刷新撤销与重做菜单 */
	void OnUndoStateChanged();

	/** @brief 界面对象，控件一律经它取用 */
	std::unique_ptr<Ui::MainWindowUi> ui;

	QVTKOpenGLNativeWidget* vtkWidget = nullptr;

	std::shared_ptr<Core::AppController> controller;

	/** @brief 声明在 controller 之后：析构时先于 controller 断开信号 */
	std::unique_ptr<SignalBridge> bridge;

	vtkSmartPointer<vtkCallbackCommand> selectionObserver;
	unsigned long observerTag = 0;
};

MainWindow::Impl::Impl(MainWindow* window, std::shared_ptr<Core::AppController> controller)
	: ui(new Ui::MainWindowUi)
	, controller(std::move(controller))
{
	ui->setupUi(window);

	if (this->controller == nullptr)
	{
		this->controller = std::make_shared<Core::AppController>();
	}

	bridge = std::make_unique<SignalBridge>(this->controller->GetSignals());

	auto renderWindow = vtkNew<vtkGenericOpenGLRenderWindow>();
	vtkRenderer* renderer = Render::RendererAccess::GetVtkRenderer(this->controller->GetRenderer());
	renderWindow->AddRenderer(renderer);

	vtkWidget = new QVTKOpenGLNativeWidget(ui->centralWidget);
	ui->renderLayout->addWidget(vtkWidget);
	vtkWidget->setRenderWindow(renderWindow);

	// Esc 必须经事件过滤器拦截：渲染控件自己处理 event()，窗口收不到 keyPressEvent
	vtkWidget->installEventFilter(window);

	// 左键选择、右键旋转：换掉默认 trackball 样式，再挂左键 observer 做选择。
	vtkRenderWindowInteractor* interactor = renderWindow->GetInteractor();
	if (interactor != nullptr)
	{
		interactor->SetInteractorStyle(SelectionStyle::New());

		selectionObserver = vtkSmartPointer<vtkCallbackCommand>::New();
		selectionObserver->SetCallback(&Impl::OnVtkLeftButtonPressed);
		selectionObserver->SetClientData(this);
		observerTag = interactor->AddObserver(vtkCommand::LeftButtonPressEvent, selectionObserver);
	}

	connect(ui->actionAddBox, &QAction::triggered, window, [this] { OnActionAddBoxTriggered(); });
	connect(ui->actionAddCylinder, &QAction::triggered, window, [this] { OnActionAddCylinderTriggered(); });
	connect(ui->actionAddSphere, &QAction::triggered, window, [this] { OnActionAddSphereTriggered(); });
	connect(ui->actionAddLine, &QAction::triggered, window, [this] { OnActionAddLineTriggered(); });
	connect(ui->actionAddRectangle, &QAction::triggered, window, [this] { OnActionAddRectangleTriggered(); });
	connect(ui->actionClearAll, &QAction::triggered, window, [this] { OnActionClearAllTriggered(); });
	connect(ui->actionUndo, &QAction::triggered, window, [this] { OnActionUndoTriggered(); });
	connect(ui->actionRedo, &QAction::triggered, window, [this] { OnActionRedoTriggered(); });
	connect(ui->actionRemoveSelected, &QAction::triggered, window, [this] { OnActionRemoveSelectedTriggered(); });
	connect(ui->actionCancelSelection, &QAction::triggered, window, [this] { CancelCurrentOperation(); });

	// 界面状态一律由信号驱动：新增操作不必记得手动刷新任何控件
	connect(bridge.get(), &SignalBridge::selectionChanged, window, [this] { OnSelectionChanged(); });
	connect(bridge.get(), &SignalBridge::entityCountChanged, window, [this] { OnEntityCountChanged(); });
	connect(bridge.get(), &SignalBridge::undoStateChanged, window, [this] { OnUndoStateChanged(); });

	// 启动时按当前状态初始化一次，此后的变化全部走信号
	OnSelectionChanged();
	OnEntityCountChanged();
	OnUndoStateChanged();
}

MainWindow::Impl::~Impl()
{
	// observer 的 clientData 是本对象，必须在本对象销毁前注销
	if (vtkWidget == nullptr)
		return;

	vtkRenderWindowInteractor* interactor = vtkWidget->renderWindow()->GetInteractor();
	if (interactor != nullptr && observerTag != 0)
	{
		interactor->RemoveObserver(observerTag);
	}
}

void MainWindow::Impl::Render()
{
	vtkWidget->renderWindow()->Render();
}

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

void MainWindow::Impl::OnLeftButtonPressed()
{
	vtkRenderWindowInteractor* interactor = vtkWidget->renderWindow()->GetInteractor();

	if (interactor == nullptr)
		return;

	const int* position = interactor->GetEventPositions(0);
	controller->GetScene().SelectAt(position[0], position[1]);
}

void MainWindow::Impl::OnVtkLeftButtonPressed(vtkObject*, unsigned long, void* clientData, void*)
{
	Impl* self = static_cast<Impl*>(clientData);

	if (self != nullptr)
	{
		self->OnLeftButtonPressed();
	}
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

	Render();
}

void MainWindow::Impl::OnEntityCountChanged()
{
	Core::Scene& scene = controller->GetScene();
	bool enabled = scene.GetEntityCount() > 0;
	ui->actionClearAll->setEnabled(enabled);
	scene.FitView();
	Render();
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
	// 只在渲染控件上拦按键：其他控件的 Esc 有各自的语义，不该被这里吞掉
	if (watched == m_impl->vtkWidget && event->type() == QEvent::KeyPress)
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
