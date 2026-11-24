#include "UserInterface/MainWindow.h"

#include <QVTKOpenGLNativeWidget.h>

#include <memory>
#include <utility>

#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkRenderer.h>

#include "Core/AppController.h"
#include "Core/CommandStack.h"
#include "Core/Commands.h"
#include "Core/Scene.h"
#include "Render/Renderer.h"
#include "Render/detail/VtkRendererAccess.h"
#include "ui_MainWindow.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

class MainWindow::Impl
{
public:
	explicit Impl(std::shared_ptr<Core::AppController> controller);

	/** @brief 重绘渲染视图 */
	void Render();

	void OnActionAddBoxTriggered();
	void OnActionClearAllTriggered();
	void OnActionUndoTriggered();
	void OnActionRedoTriggered();

	std::shared_ptr<Core::AppController> controller;
	QVTKOpenGLNativeWidget* vtkWidget = nullptr;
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

void MainWindow::Impl::OnActionAddBoxTriggered()
{
	Core::Scene& scene = controller->GetScene();
	scene.GetCommandStack().Execute(std::make_unique<Core::AddBoxCommand>(scene));
	scene.FitView();
	Render();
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

MainWindow::MainWindow(QWidget* parent)
	: MainWindow(nullptr, parent)
{
}

MainWindow::MainWindow(std::shared_ptr<Core::AppController> controller, QWidget* parent)
	: QMainWindow(parent)
	, ui(new Ui::MainWindowUi)
	, pImpl(std::make_unique<Impl>(std::move(controller)))
{
	ui->setupUi(this);

	auto renderWindow = vtkNew<vtkGenericOpenGLRenderWindow>();
	vtkRenderer* renderer = Render::RendererAccess::GetVtkRenderer(pImpl->controller->GetRenderer());
	renderWindow->AddRenderer(renderer);

	pImpl->vtkWidget = new QVTKOpenGLNativeWidget(ui->centralWidget);
	ui->renderLayout->addWidget(pImpl->vtkWidget);

	pImpl->vtkWidget->setRenderWindow(renderWindow);

	connect(ui->actionAddBox, &QAction::triggered, this, [this] { pImpl->OnActionAddBoxTriggered(); });
	connect(ui->actionClearAll, &QAction::triggered, this, [this] { pImpl->OnActionClearAllTriggered(); });
	connect(ui->actionUndo, &QAction::triggered, this, [this] { pImpl->OnActionUndoTriggered(); });
	connect(ui->actionRedo, &QAction::triggered, this, [this] { pImpl->OnActionRedoTriggered(); });
}

MainWindow::~MainWindow() = default;

CADPRACTICE_USERINTERFACE_NAMESPACE_END
