#include <QApplication>
#include <QSurfaceFormat>
#include <QVTKOpenGLNativeWidget.h>

#include "Core/AppController.h"
#include "UserInterface/MainWindow.h"

int main(int argc, char* argv[])
{
	QSurfaceFormat::setDefaultFormat(QVTKOpenGLNativeWidget::defaultFormat());

	QApplication app(argc, argv);

	UserInterface::MainWindow mainWindow;
	mainWindow.show();

	return app.exec();
}
