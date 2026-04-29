#include "MainWindow.h"

#include <QApplication>
#include <QFile>
#include <QSurfaceFormat>
#include <QTimer>

#include <QVTKRenderWidget.h>

int main(int argc, char* argv[])
{
  QSurfaceFormat::setDefaultFormat(QVTKRenderWidget::defaultFormat());

  QApplication app(argc, argv);
  app.setApplicationName("ModelScope3D");
  app.setOrganizationName("Codex");
  app.setStyle("Fusion");

  QFile styleFile(":/styles/theme.qss");
  if (styleFile.open(QIODevice::ReadOnly | QIODevice::Text))
  {
    app.setStyleSheet(QString::fromUtf8(styleFile.readAll()));
  }

  MainWindow window;
  window.show();

  if (argc > 1)
  {
    const QString startupPath = QString::fromLocal8Bit(argv[1]);
    QTimer::singleShot(600, &window, [&window, startupPath]() {
      window.loadModelFromPath(startupPath);
    });
  }

  return app.exec();
}
