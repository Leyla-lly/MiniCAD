#include "app/MiniCadWindow.h"
#include "app/MainToolbar.h"
#include "app/ThemeManager.h"
#include <QActionGroup>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QShortcut>
#include <QStatusBar>
#include <QVBoxLayout>

namespace minicad {
using fabricad::app::DesignFilter;
using fabricad::app::ThemeManager;

MiniCadWindow::MiniCadWindow(QWidget* parent) : QMainWindow(parent), manager_(registry_) {
  setWindowTitle("MiniCAD");
  resize(1400, 850);
  registerCommands();
  auto* header = new QWidget(this);
  auto* layout = new QVBoxLayout(header);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(0);
  auto* menuBar = new QMenuBar(header);
  auto* view = menuBar->addMenu("View");
  auto* themes = new QActionGroup(this);
  for (const auto& entry : {std::pair{"Dark theme", ThemeManager::Mode::Dark},
                            std::pair{"Light theme", ThemeManager::Mode::Light}}) {
    auto* action = view->addAction(entry.first);
    action->setCheckable(true);
    action->setChecked(ThemeManager::instance().mode() == entry.second);
    themes->addAction(action);
    connect(action, &QAction::triggered, this, [mode = entry.second] {
      ThemeManager::instance().setMode(mode);
    });
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, action,
            [action, mode = entry.second] { action->setChecked(ThemeManager::instance().mode() == mode); });
  }
  auto* modeMenu = menuBar->addMenu("Toolbar mode");
  auto* modes = new QActionGroup(this);
  for (const auto& entry : {std::pair{"Part", DesignFilter::Part},
                            std::pair{"Assembly", DesignFilter::Assembly}}) {
    auto* action = modeMenu->addAction(entry.first);
    action->setCheckable(true);
    action->setChecked(entry.second == DesignFilter::Part);
    modes->addAction(action);
    connect(action, &QAction::triggered, this, [this, filter = entry.second] {
      toolbar_->setDesignFilter(filter);
    });
  }
  layout->addWidget(menuBar);
  toolbar_ = new fabricad::app::MainToolbar(manager_, header);
  layout->addWidget(toolbar_);
  setMenuWidget(header);
  canvas_ = new QLabel("MiniCAD\n\nToolbar UI preview\nSelect a tool to see its command below.", this);
  canvas_->setObjectName("MiniCadCanvas");
  canvas_->setAlignment(Qt::AlignCenter);
  setCentralWidget(canvas_);
  statusBar()->showMessage("Ready - toolbar UI preview; modelling commands are not implemented.");
  connect(toolbar_, &fabricad::app::MainToolbar::toolTriggered, this, &MiniCadWindow::runCommand);
  toolbar_->rebuild(Workspace::Design);
}

void MiniCadWindow::runCommand(const std::string& id) {
  if (!manager_.run(id)) statusBar()->showMessage("Unknown or disabled command: " + qs(id));
  toolbar_->refreshStates();
}

void MiniCadWindow::registerCommands() {
  struct Entry { const char* id; const char* name; const char* tab; const char* group; bool promoted; const char* shortcut = ""; };
  const Entry entries[] = {
    {"sketch.create", "Create Sketch", "SOLID", "CREATE", true},
    {"part.extrude", "Extrude", "SOLID", "CREATE", true},
    {"part.revolve", "Revolve", "SOLID", "CREATE", true},
    {"part.box", "Box", "SOLID", "CREATE", true},
    {"part.cylinder", "Cylinder", "SOLID", "CREATE", false},
    {"part.sphere", "Sphere", "SOLID", "CREATE", false},
    {"part.fillet", "Fillet", "SOLID", "MODIFY", true},
    {"part.chamfer", "Chamfer", "SOLID", "MODIFY", true},
    {"part.shell", "Shell", "SOLID", "MODIFY", false},
    {"part.rectangular-pattern", "Rectangular Pattern", "SOLID", "MODIFY", true},
    {"part.circular-pattern", "Circular Pattern", "SOLID", "MODIFY", false},
    {"assembly.new-component", "New Component", "ASSEMBLE", "ASSEMBLE", true},
    {"assembly.joint", "Joint", "ASSEMBLE", "ASSEMBLE", true},
    {"construct.offset-plane", "Offset Plane", "CONSTRUCT", "CONSTRUCT", true},
    {"construct.plane-at-angle", "Plane at Angle", "CONSTRUCT", "CONSTRUCT", false},
    {"construct.midplane", "Midplane", "CONSTRUCT", "CONSTRUCT", false},
    {"inspect.measure", "Measure", "INSPECT", "INSPECT", true},
    {"inspect.section", "Section", "INSPECT", "INSPECT", false},
    {"part.thicken", "Thicken", "SURFACE", "CREATE", false},
    {"part.import", "Import", "TOOLS", "IMPORT", true},
    {"part.export-step", "Export STEP", "TOOLS", "EXPORT", true},
    {"app.parameters", "Parameters", "TOOLS", "UTILITIES", true},
    {"app.preferences", "Settings", "TOOLS", "UTILITIES", true},
    {"sketch.line", "Line", "SKETCH", "CREATE", true, "L"},
    {"sketch.rectangle", "Rectangle", "SKETCH", "CREATE", true, "R"},
    {"sketch.rectangle-center", "Center Rectangle", "SKETCH", "CREATE", false},
    {"sketch.circle", "Circle", "SKETCH", "CREATE", true, "C"},
    {"sketch.circle-3point", "3 Point Circle", "SKETCH", "CREATE", false},
    {"sketch.arc-3point", "3 Point Arc", "SKETCH", "CREATE", true},
    {"sketch.trim", "Trim", "SKETCH", "MODIFY", true, "T"},
    {"sketch.offset", "Offset", "SKETCH", "MODIFY", true},
    {"sketch.dimension", "Dimension", "SKETCH", "DIMENSIONS", true, "D"},
    {"sketch.constraint-coincident", "Coincident", "SKETCH", "CONSTRAINTS", true},
    {"sketch.constraint-parallel", "Parallel", "SKETCH", "CONSTRAINTS", true},
    {"sketch.constraint-perpendicular", "Perpendicular", "SKETCH", "CONSTRAINTS", true},
    {"sketch.finish", "Finish Sketch", "SKETCH", "FINISH", true, "Esc"},
  };
  int order = 0;
  for (const auto& entry : entries) {
    ToolInfo info;
    info.id = entry.id; info.name = entry.name; info.tab = entry.tab; info.group = entry.group;
    info.icon = entry.id; std::replace(info.icon.begin(), info.icon.end(), '.', '-');
    if (info.id == "app.preferences") info.icon = "app-options";
    info.promoted = entry.promoted; info.order = order++; info.shortcut = entry.shortcut;
    info.tooltip = "Toolbar preview: modelling is not implemented.";
    const std::string id = info.id, name = info.name;
    registry_.registerTool(std::make_unique<LambdaTool>(std::move(info), [this, id, name](ToolContext&) {
      if (id == "sketch.create") toolbar_->setContextualTab("SKETCH", true);
      if (id == "sketch.finish") toolbar_->setContextualTab("SKETCH", false);
      const auto text = qs(name) + "  [" + qs(id) + "] - UI preview only";
      canvas_->setText("MiniCAD\n\n" + text);
      statusBar()->showMessage(text);
    }));
    if (*entry.shortcut) {
      auto* shortcut = new QShortcut(QKeySequence(entry.shortcut), this);
      connect(shortcut, &QShortcut::activated, this, [this, id] {
        if (toolbar_->currentTab() == "SKETCH") runCommand(id);
      });
    }
  }
}
}
