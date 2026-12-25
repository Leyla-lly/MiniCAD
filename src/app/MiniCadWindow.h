#pragma once
#include "app/ToolbarCommands.h"
#include <QMainWindow>
class QLabel;
namespace fabricad::app { class MainToolbar; }
namespace minicad {
 class CadViewport;
class BoxDialog;
class MiniCadWindow : public QMainWindow {
  Q_OBJECT
 public:
  explicit MiniCadWindow(QWidget* parent = nullptr);
  fabricad::app::MainToolbar* toolbar() const { return toolbar_; }
  ToolRegistry& registry() { return registry_; }
  void runCommand(const std::string& id);
 private:
  void registerCommands();
  ToolRegistry registry_;
  ToolManager manager_;
  fabricad::app::MainToolbar* toolbar_ = nullptr;
  BoxDialog* boxDialog_ = nullptr;
  CadViewport* viewport_ = nullptr;
  QWidget* buildAppBar();
};
}
