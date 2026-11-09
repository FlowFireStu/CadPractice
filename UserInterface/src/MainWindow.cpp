#include "UserInterface/MainWindow.h"

#include <QVTKOpenGLNativeWidget.h>

#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkRenderer.h>
#include <vtkSmartPointer.h>

#include "Business/Scene.h"
#include "ui_MainWindow.h"

CADPRACTICE_USERINTERFACE_NAMESPACE_BEGIN

class MainWindow::Impl
{
public:
	Business::Scene scene;
};

MainWindow::MainWindow(QWidget* parent)
	: QMainWindow(parent)
	, ui(new Ui::MainWindowUi)
	, pImpl(std::make_unique<Impl>())
{
	ui->setupUi(this);

	auto* vtkWidget = new QVTKOpenGLNativeWidget(ui->centralWidget);
	ui->renderLayout->addWidget(vtkWidget);

	vtkWidget->setRenderWindow(vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New());
	vtkWidget->renderWindow()->AddRenderer(pImpl->scene.GetRenderer());
	vtkWidget->renderWindow()->Render();
}

MainWindow::~MainWindow()
{
	delete ui;
}

CADPRACTICE_USERINTERFACE_NAMESPACE_END
