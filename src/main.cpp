#include "app/MiniCadWindow.h"
#include "app/ThemeManager.h"
#include <QApplication>

int main(int argc, char* argv[]) {
  QApplication app(argc, argv);
  app.setOrganizationName("MiniCAD");
  app.setApplicationName("MiniCAD");
  fabricad::app::ThemeManager::instance().install(app);
  minicad::MiniCadWindow window;
  window.show();
  return app.exec();
}
