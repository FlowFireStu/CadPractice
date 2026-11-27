#include "UserInterface/MainWindow.h"

#include <functional>
#include <memory>
#include <utility>
#include <vector>

#include <QInputDialog>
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
	 * @brief 执行一条新增图元的命令，重绘并取景
	 *
	 * 各动作方法共用本函数：它们只差命令类型，取景与重绘的步骤相同。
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

	/**
	 * @brief 按用户输入移除一个实体
	 *
	 * 这是选择能力落地前的临时入口：拾取落地后由点击选择取代它。
	 *
	 * @param parent 输入对话框的父窗口
	 */
	void OnActionRemoveByOrdinalTriggered(QWidget* parent);

	/** @brief 左键按下时选中命中的实体 */
	void OnLeftButtonPressed();

	/** @brief VTK 回调的静态入口，把调用转给所属 Impl */
	static void OnVtkLeftButtonPressed(vtkObject* caller, unsigned long event, void* clientData, void* callData);

	std::shared_ptr<Core::AppController> controller;
	QVTKOpenGLNativeWidget* vtkWidget = nullptr;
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
	Render();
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
	Render();
}

void MainWindow::Impl::OnActionUndoTriggered()
{
	Core::Scene& scene = controller->GetScene();
	scene.GetCommandStack().Undo();
	Render();
}

void MainWindow::Impl::OnActionRedoTriggered()
{
	Core::Scene& scene = controller->GetScene();
	scene.GetCommandStack().Redo();
	Render();
}

void MainWindow::Impl::OnActionRemoveByOrdinalTriggered(QWidget* parent)
{
	Core::Scene& scene = controller->GetScene();
	const std::vector<Core::EntityId> ids = scene.GetEntityIds();

	if (ids.empty())
		return;

	// 序号从 0 开始，按标识升序排列：场景是 std::map，GetEntityIds 已保证顺序。
	const int selected = QInputDialog::getInt(
		parent,
		QStringLiteral("删除实体"),
		QStringLiteral("要删除第几个实体（0 到 %1，共 %2 个）").arg(ids.size() - 1).arg(ids.size()),
		0,
		0,
		static_cast<int>(ids.size()) - 1);

	scene.GetCommandStack().Execute(std::make_unique<Core::RemoveEntityCommand>(scene, ids[static_cast<std::size_t>(selected)]));
	Render();
}

void MainWindow::Impl::OnLeftButtonPressed()
{
	vtkRenderWindowInteractor* interactor = vtkWidget->renderWindow()->GetInteractor();

	if (interactor == nullptr)
		return;

	const int* position = interactor->GetEventPositions(0);
	controller->GetScene().SelectAt(position[0], position[1]);
	Render();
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
	connect(m_ui->actionRemoveByOrdinal, &QAction::triggered, this, [this] { m_impl->OnActionRemoveByOrdinalTriggered(this); });
}

MainWindow::~MainWindow()
{
	// m_impl 销毁前移除 observer，避免回调的 clientData 悬空
	vtkRenderWindowInteractor* interactor = m_impl->vtkWidget->renderWindow()->GetInteractor();
	if (interactor != nullptr && m_impl->observerTag != 0)
		interactor->RemoveObserver(m_impl->observerTag);
}

CADPRACTICE_USERINTERFACE_NAMESPACE_END
