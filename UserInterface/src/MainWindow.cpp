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
#include "Render/VtkRendererAccess.h"
#include "ui_MainWindow.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

class MainWindow::Impl
{
public:
	explicit Impl(std::shared_ptr<Core::AppController> controller);

	/** @brief 重绘渲染视图 */
	void Render();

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

	connect(ui->actionAddBox, &QAction::triggered, this, [this]()
		{
			Core::Scene& scene = pImpl->controller->GetScene();
			scene.GetCommandStack().Execute(std::make_unique<Core::AddBoxCommand>(scene));
			scene.FitView();
			pImpl->Render();
		});

	connect(ui->actionClearAll, &QAction::triggered, this, [this]()
		{
			Core::Scene& scene = pImpl->controller->GetScene();
			scene.GetCommandStack().Execute(std::make_unique<Core::ClearEntitiesCommand>(scene));
			pImpl->Render();
		});

	connect(ui->actionUndo, &QAction::triggered, this, [this]()
		{
			pImpl->controller->GetScene().GetCommandStack().Undo();
			pImpl->Render();
		});

	connect(ui->actionRedo, &QAction::triggered, this, [this]()
		{
			pImpl->controller->GetScene().GetCommandStack().Redo();
			pImpl->Render();
		});
}

MainWindow::~MainWindow() = default;

CADPRACTICE_USERINTERFACE_NAMESPACE_END
