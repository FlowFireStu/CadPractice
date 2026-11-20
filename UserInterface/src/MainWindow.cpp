#include "UserInterface/MainWindow.h"

#include <QVTKOpenGLNativeWidget.h>

#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkRenderer.h>

#include "Core/AppController.h"
#include "Core/Scene.h"
#include "Render/Renderer.h"
#include "Render/VtkRendererAccess.h"
#include "ui_MainWindow.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

class MainWindow::Impl
{
public:
	explicit Impl(std::shared_ptr<Core::AppController> controller);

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
			pImpl->controller->GetScene().AddDefaultBox();
			pImpl->controller->GetScene().FitView();
			pImpl->vtkWidget->renderWindow()->Render();
		});

	connect(ui->actionClearAll, &QAction::triggered, this, [this]()
		{
			pImpl->controller->GetScene().ClearEntities();
			pImpl->vtkWidget->renderWindow()->Render();
		});
}

MainWindow::~MainWindow() = default;

CADPRACTICE_USERINTERFACE_NAMESPACE_END
