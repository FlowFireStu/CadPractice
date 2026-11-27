#include "UserInterface/MainWindow.h"

#include <cstddef>
#include <functional>
#include <memory>
#include <set>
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
#include "Core/Command.h"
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

class MainWindow::Impl
{
public:
	explicit Impl(std::shared_ptr<Core::AppController> controller);

	/** @brief 重绘渲染视图 */
	void Render();

	/**
	 * @brief 执行一条新增图元的命令并取景
	 *
	 * 各动作方法共用本函数：它们只差命令类型，取景步骤相同。
	 * 重绘不在这里做，由信号驱动。
	 *
	 * @param command 命令，所有权交给命令栈
	 */
	void ExecuteAndFit(std::unique_ptr<Core::Command> command);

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

	/** @brief 选中集合变化后刷新状态栏与删除菜单 */
	void OnSelectionChanged();

	/** @brief 实体集合变化后刷新清空菜单并重绘 */
	void OnEntityCountChanged();

	/** @brief 撤销可用性变化后刷新撤销与重做菜单 */
	void OnUndoStateChanged();

	/** @brief 左键按下时选中命中的实体 */
	void OnLeftButtonPressed();

	/** @brief VTK 回调的静态入口，把调用转给所属 Impl */
	static void OnVtkLeftButtonPressed(vtkObject* caller, unsigned long event, void* clientData, void* callData);

	std::shared_ptr<Core::AppController> controller;

	/** @brief 声明在 controller 之后：析构时先于 controller 断开信号 */
	std::unique_ptr<SignalBridge> bridge;

	QVTKOpenGLNativeWidget* vtkWidget = nullptr;
	QStatusBar* statusBar = nullptr;
	QAction* removeSelectedAction = nullptr;
	QAction* clearAllAction = nullptr;
	QAction* undoAction = nullptr;
	QAction* redoAction = nullptr;
	vtkSmartPointer<vtkCallbackCommand> selectionObserver;
	unsigned long observerTag = 0;
};

MainWindow::Impl::Impl(std::shared_ptr<Core::AppController> controller)
	: controller(std::move(controller))
{
	if (this->controller == nullptr)
	{
		this->controller = std::make_shared<Core::AppController>();
	}

	bridge = std::make_unique<SignalBridge>(this->controller->GetSignals());
}

void MainWindow::Impl::Render()
{
	vtkWidget->renderWindow()->Render();
}

void MainWindow::Impl::ExecuteAndFit(std::unique_ptr<Core::Command> command)
{
	Core::Scene& scene = controller->GetScene();
	scene.GetCommandStack().Execute(std::move(command));
	scene.FitView();
}

void MainWindow::Impl::OnActionAddBoxTriggered()
{
	ExecuteAndFit(std::make_unique<Core::AddBoxCommand>(controller->GetScene()));
}

void MainWindow::Impl::OnActionAddCylinderTriggered()
{
	ExecuteAndFit(std::make_unique<Core::AddCylinderCommand>(controller->GetScene()));
}

void MainWindow::Impl::OnActionAddSphereTriggered()
{
	ExecuteAndFit(std::make_unique<Core::AddSphereCommand>(controller->GetScene()));
}

void MainWindow::Impl::OnActionAddLineTriggered()
{
	ExecuteAndFit(std::make_unique<Core::AddLineCommand>(controller->GetScene()));
}

void MainWindow::Impl::OnActionAddRectangleTriggered()
{
	ExecuteAndFit(std::make_unique<Core::AddRectangleCommand>(controller->GetScene()));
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
	scene.GetCommandStack().Execute(std::make_unique<Core::RemoveEntitiesCommand>(scene, std::set<Core::EntityId>(ids.begin(), ids.end())));
}

void MainWindow::Impl::CancelCurrentOperation()
{
	controller->GetScene().ClearSelection();
}

void MainWindow::Impl::OnSelectionChanged()
{
	const std::vector<Core::EntitySummary> selected = controller->GetScene().GetSelectedEntities();

	removeSelectedAction->setEnabled(!selected.empty());

	if (selected.empty())
	{
		statusBar->showMessage(QStringLiteral("未选中"));
	}
	else if (selected.size() == 1)
	{
		statusBar->showMessage(QStringLiteral("已选中：%1（标识 %2）")
			.arg(QString::fromStdString(selected.front().typeName))
			.arg(selected.front().id));
	}
	else
	{
		statusBar->showMessage(QStringLiteral("已选中 %1 个实体").arg(selected.size()));
	}

	Render();
}

void MainWindow::Impl::OnEntityCountChanged()
{
	clearAllAction->setEnabled(controller->GetScene().GetEntityCount() > 0);
	Render();
}

void MainWindow::Impl::OnUndoStateChanged()
{
	const Core::CommandStack& stack = controller->GetScene().GetCommandStack();

	undoAction->setEnabled(stack.CanUndo());
	redoAction->setEnabled(stack.CanRedo());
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

MainWindow::MainWindow(QWidget* parent)
	: MainWindow(nullptr, parent)
{
}

MainWindow::MainWindow(std::shared_ptr<Core::AppController> controller, QWidget* parent)
	: QMainWindow(parent)
	, m_ui(new Ui::MainWindowUi)
	, m_impl(std::make_unique<Impl>(std::move(controller)))
{
	m_ui->setupUi(this);

	auto renderWindow = vtkNew<vtkGenericOpenGLRenderWindow>();
	vtkRenderer* renderer = Render::RendererAccess::GetVtkRenderer(m_impl->controller->GetRenderer());
	renderWindow->AddRenderer(renderer);

	m_impl->vtkWidget = new QVTKOpenGLNativeWidget(m_ui->centralWidget);
	m_ui->renderLayout->addWidget(m_impl->vtkWidget);

	m_impl->vtkWidget->setRenderWindow(renderWindow);

	// Esc 必须经事件过滤器拦截：渲染控件自己处理 event()，窗口收不到 keyPressEvent
	m_impl->vtkWidget->installEventFilter(this);

	m_impl->statusBar = statusBar();
	m_impl->removeSelectedAction = m_ui->actionRemoveSelected;
	m_impl->clearAllAction = m_ui->actionClearAll;
	m_impl->undoAction = m_ui->actionUndo;
	m_impl->redoAction = m_ui->actionRedo;

	// 左键选择、右键旋转：换掉默认 trackball 样式，再挂左键 observer 做选择。
	vtkRenderWindowInteractor* interactor = renderWindow->GetInteractor();
	if (interactor != nullptr)
	{
		interactor->SetInteractorStyle(SelectionStyle::New());

		m_impl->selectionObserver = vtkSmartPointer<vtkCallbackCommand>::New();
		m_impl->selectionObserver->SetCallback(&Impl::OnVtkLeftButtonPressed);
		m_impl->selectionObserver->SetClientData(m_impl.get());
		m_impl->observerTag = interactor->AddObserver(vtkCommand::LeftButtonPressEvent, m_impl->selectionObserver);
	}

	connect(m_ui->actionAddBox, &QAction::triggered, this, [this] { m_impl->OnActionAddBoxTriggered(); });
	connect(m_ui->actionAddCylinder, &QAction::triggered, this, [this] { m_impl->OnActionAddCylinderTriggered(); });
	connect(m_ui->actionAddSphere, &QAction::triggered, this, [this] { m_impl->OnActionAddSphereTriggered(); });
	connect(m_ui->actionAddLine, &QAction::triggered, this, [this] { m_impl->OnActionAddLineTriggered(); });
	connect(m_ui->actionAddRectangle, &QAction::triggered, this, [this] { m_impl->OnActionAddRectangleTriggered(); });
	connect(m_ui->actionClearAll, &QAction::triggered, this, [this] { m_impl->OnActionClearAllTriggered(); });
	connect(m_ui->actionUndo, &QAction::triggered, this, [this] { m_impl->OnActionUndoTriggered(); });
	connect(m_ui->actionRedo, &QAction::triggered, this, [this] { m_impl->OnActionRedoTriggered(); });
	connect(m_ui->actionRemoveSelected, &QAction::triggered, this, [this] { m_impl->OnActionRemoveSelectedTriggered(); });
	connect(m_ui->actionCancelSelection, &QAction::triggered, this, [this] { m_impl->CancelCurrentOperation(); });

	// 界面状态一律由信号驱动：新增操作不必记得手动刷新任何控件
	connect(m_impl->bridge.get(), &SignalBridge::selectionChanged, this, [this] { m_impl->OnSelectionChanged(); });
	connect(m_impl->bridge.get(), &SignalBridge::entityCountChanged, this, [this] { m_impl->OnEntityCountChanged(); });
	connect(m_impl->bridge.get(), &SignalBridge::undoStateChanged, this, [this] { m_impl->OnUndoStateChanged(); });

	// 启动时按当前状态初始化一次，此后的变化全部走信号
	m_impl->OnSelectionChanged();
	m_impl->OnEntityCountChanged();
	m_impl->OnUndoStateChanged();
}

MainWindow::~MainWindow()
{
	// m_impl 销毁前移除 observer，避免回调的 clientData 悬空
	vtkRenderWindowInteractor* interactor = m_impl->vtkWidget->renderWindow()->GetInteractor();
	if (interactor != nullptr && m_impl->observerTag != 0)
		interactor->RemoveObserver(m_impl->observerTag);
}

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
