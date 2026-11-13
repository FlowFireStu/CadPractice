#include <QApplication>
#include <QSurfaceFormat>
#include <QVTKOpenGLNativeWidget.h>

#include "Controller/AppController.h"
#include "UserInterface/MainWindow.h"

int main(int argc, char* argv[])
{
	QSurfaceFormat::setDefaultFormat(QVTKOpenGLNativeWidget::defaultFormat());

	QApplication app(argc, argv);

	const Controller::AppController controller;
	UserInterface::MainWindow mainWindow(&controller);
	mainWindow.show();

	return app.exec();
}
