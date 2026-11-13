#include "UserInterface/MainWindow.h"

#include <QVTKOpenGLNativeWidget.h>

#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkRenderer.h>
#include <vtkSmartPointer.h>

#include "Controller/AppController.h"
#include "Render/Renderer.h"
#include "ui_MainWindow.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

class MainWindow::Impl
{
public:
	explicit Impl(const Controller::AppController* controller)
		: controller(controller)
	{
	}

public:
	const Controller::AppController* controller = nullptr;
};

MainWindow::MainWindow(const Controller::AppController* controller, QWidget* parent)
	: QMainWindow(parent)
	, ui(new Ui::MainWindowUi)
	, pImpl(std::make_unique<Impl>(controller))
{
	ui->setupUi(this);

	auto* vtkWidget = new QVTKOpenGLNativeWidget(ui->centralWidget);
	ui->renderLayout->addWidget(vtkWidget);

	vtkWidget->setRenderWindow(vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New());
	vtkWidget->renderWindow()->AddRenderer(pImpl->controller->GetRenderer()->GetVtkRenderer());
	vtkWidget->renderWindow()->Render();
}

MainWindow::~MainWindow()
{
	delete ui;
}

CADPRACTICE_USERINTERFACE_NAMESPACE_END
