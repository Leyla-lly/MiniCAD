#include "app/MiniCadWindow.h"
#include "app/BoxDialog.h"
#include "app/MainToolbar.h"
#include "app/ThemeManager.h"
#include "app/SidebarPanel.h"
#include "app/MiniCadSidebar.h"
#include "app/Icons.h"
#include "viewer/CadViewport.h"

#include <QCursor>
#include <QHBoxLayout>
#include <QToolButton>
#include <QDockWidget>
#include <QSplitter>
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

QWidget* MiniCadWindow::buildAppBar()
{
    auto* bar = new QWidget(this);
    bar->setObjectName("AppBar");
    bar->setAttribute(Qt::WA_StyledBackground);
    bar->setFixedHeight(36);

    auto* row = new QHBoxLayout(bar);
    row->setContentsMargins(8, 0, 8, 0);
    row->setSpacing(8);

    // 左侧：应用名称和菜单
    auto* appButton = new QToolButton(bar);
    appButton->setObjectName("AppMenuButton");
    appButton->setText("MiniCAD");
    appButton->setAutoRaise(true);
    appButton->setPopupMode(QToolButton::InstantPopup);

    auto* appMenu = new QMenu(appButton);

    // 文件操作等接入文档系统后再启用
    for (const char* text : { "New", "Open", "Save", "Save As" }) {
        appMenu->addAction(text)->setEnabled(false);
    }

    appMenu->addSeparator();

    // 设置 → 外观：迁移原来的主题选项
    auto* settings = appMenu->addMenu("设置");
    settings->setObjectName("MiniCadSettingsMenu");

    // Appearance 保留为分区标题，不再创建第二层菜单
    auto* appearance = settings;

    fabricad::app::addMenuHeader(
        appearance, "外观");

    auto* themeGroup = new QActionGroup(appearance);

    for (const auto& entry : {
             std::pair{"深色主题", ThemeManager::Mode::Dark},
             std::pair{"浅色主题", ThemeManager::Mode::Light}
        }) {
        auto* action = appearance->addAction(entry.first);
        action->setCheckable(true);
        action->setChecked(
            ThemeManager::instance().mode() == entry.second);

        themeGroup->addAction(action);

        connect(action, &QAction::triggered, this,
            [mode = entry.second] {
                ThemeManager::instance().setMode(mode);
            });

        connect(
            &ThemeManager::instance(),
            &ThemeManager::themeChanged,
            action,
            [action, mode = entry.second] {
                action->setChecked(
                    ThemeManager::instance().mode() == mode);
            });
    }

    appMenu->addSeparator();
    appMenu->addAction("Exit", this, &QWidget::close);

    appButton->setMenu(appMenu);
    row->addWidget(appButton);

    // 当前环境，后面随草图切换更新
    auto* workspace = new QLabel("建模", bar);
    workspace->setObjectName("WorkspaceCaption");
    row->addWidget(workspace);

    // 当前文档名称，暂时作为界面占位
    auto* document = new QLabel("未命名", bar);
    document->setProperty("textStyle", "value");
    row->addWidget(document);

    row->addStretch(1);

    // 右侧：常用操作，实际功能接入后再启用
    auto addButton = [&](const char* icon, const char* tooltip) {
        auto* button = new QToolButton(bar);
        button->setIcon(fabricad::app::neutralIcon(icon));
        button->setIconSize(QSize(18, 18));
        button->setToolTip(tooltip);
        button->setAutoRaise(true);
        button->setEnabled(false);
        row->addWidget(button);
        };

    addButton("undo", "Undo");
    addButton("redo", "Redo");
    addButton("save", "Save");

    return bar;
}

MiniCadWindow::MiniCadWindow(QWidget* parent) : QMainWindow(parent), manager_(registry_) {
  setWindowTitle("MiniCAD");
  resize(1400, 850);
  registerCommands();
  auto* header = new QWidget(this);
  auto* layout = new QVBoxLayout(header);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(0);

  layout->addWidget(buildAppBar());

  toolbar_ = new fabricad::app::MainToolbar(manager_, header);
  layout->addWidget(toolbar_);
  setMenuWidget(header);
  viewport_ = new CadViewport(this);
  setCentralWidget(viewport_);
  statusBar()->showMessage("就绪");
  connect(toolbar_, &fabricad::app::MainToolbar::toolTriggered, this, &MiniCadWindow::runCommand);
  toolbar_->rebuild(Workspace::Design);

  // 创建左侧停靠容器，沿用原程序的名称和设置
  auto* dock = new QDockWidget("SIDEBAR", this);
  dock->setObjectName("BrowserDock");
  dock->setFeatures(QDockWidget::NoDockWidgetFeatures);
  dock->setTitleBarWidget(new QWidget(dock));

  auto* sidebar = new MiniCadSidebar(dock);
  dock->setWidget(sidebar);
  addDockWidget(Qt::LeftDockWidgetArea, dock);
  resizeDocks({ dock }, { 320 }, Qt::Horizontal);
}

void MiniCadWindow::runCommand(const std::string& id)
{
    if (id == "part.box") {
        if (!boxDialog_) boxDialog_ = new BoxDialog(viewport_);
        statusBar()->clearMessage();
        boxDialog_->begin();
        return;
    }
    if (boxDialog_ && id != "app.preferences" && id != "app.parameters")
        boxDialog_->hide();
    if (id == "app.preferences") {
        auto* menu =
            findChild<QMenu*>("MiniCadSettingsMenu");

        if (!menu)
            return;

        menu->ensurePolished();
        const int menuWidth = menu->sizeHint().width();

        // 主窗口右边界，留出 8 像素
        const int windowRight =
            mapToGlobal(QPoint(width(), 0)).x() - 8;

        for (auto* button :
            toolbar_->findChildren<QToolButton*>()) {

            if (button->property("toolId").toString()
                == "app.preferences"
                && button->isVisible()) {

                // 菜单出现在按钮下方，与按钮右边缘对齐
                QPoint position = button->mapToGlobal(
                    QPoint(
                        button->width() - menuWidth,
                        button->height() + 4
                    ));

                // 防止菜单超出窗口右边缘
                position.setX(
                    qMin(position.x(), windowRight - menuWidth));

                menu->popup(position);
                return;
            }
        }

        // 按钮被折叠时，在工具栏右下方弹出
        QPoint position = toolbar_->mapToGlobal(
            QPoint(
                toolbar_->width() - menuWidth,
                toolbar_->height() + 4
            ));

        position.setX(
            qMin(position.x(), windowRight - menuWidth));

        menu->popup(position);
        return;
    }

    // 其他工具按钮继续执行原来的命令
    if (!manager_.run(id)) {
        statusBar()->showMessage(
            "Unknown or disabled command: " + qs(id));
    }

    toolbar_->refreshStates();
}

void MiniCadWindow::registerCommands() {
  struct Entry { const char* id; const char* name; const char* tab; const char* group; bool promoted; const char* shortcut = ""; };
  const Entry entries[] = {
      // 草图
      {"sketch.create", "创建草图",
       "SOLID", "CREATE", true},

       // 基本体
       {"part.box", "长方体",
        "SOLID", "CREATE", true},

       {"part.cylinder", "圆柱体",
        "SOLID", "CREATE", true},

       {"part.cone", "圆锥体",
        "SOLID", "CREATE", true},

       {"part.sphere", "球体",
        "SOLID", "CREATE", true},

        // 特征建模
        {"part.extrude", "拉伸",
         "SOLID", "CREATE", true},

        {"part.revolve", "旋转",
         "SOLID", "CREATE", true},

         // 特征修改
         {"part.combine", "布尔运算",
          "SOLID", "MODIFY", true},

         {"part.fillet", "边倒圆",
          "SOLID", "MODIFY", true},

         {"part.chamfer", "倒斜角",
          "SOLID", "MODIFY", true},

          // 基准特征
          {"construct.point", "点",
           "CONSTRUCT", "CONSTRUCT", true},

          {"construct.offset-plane", "基准平面",
           "CONSTRUCT", "CONSTRUCT", true},

          {"construct.axis", "基准轴",
           "CONSTRUCT", "CONSTRUCT", true},

           // 分析
           {"inspect.measure", "测量",
            "INSPECT", "INSPECT", true},

            // 文档工具
            {"app.parameters", "表达式",
             "TOOLS", "UTILITIES", true},

            {"app.preferences", "设置",
             "TOOLS", "UTILITIES", true},

             // 文件操作
             {"part.import", "导入",
              "TOOLS", "IMPORT", false},

             {"part.export-step", "导出 STEP",
              "TOOLS", "EXPORT", false},

            // 草图环境：基本曲线
            {"sketch.line", "直线",
             "SKETCH", "CREATE", true, "L"},

            {"sketch.rectangle", "矩形",
             "SKETCH", "CREATE", true, "R"},

            {"sketch.rectangle-3point", "三点矩形",
             "SKETCH", "CREATE", false},

            {"sketch.rectangle-center", "中心矩形",
             "SKETCH", "CREATE", false},

            {"sketch.circle", "圆",
             "SKETCH", "CREATE", true, "C"},

            {"sketch.circle-3point", "三点圆",
             "SKETCH", "CREATE", false},

             // 草图环境：选做功能入口
             {"sketch.profile", "轮廓",
              "SKETCH", "CREATE", true},

             {"sketch.arc-3point", "三点圆弧",
              "SKETCH", "CREATE", true},

             {"sketch.arc-center", "圆心圆弧",
              "SKETCH", "CREATE", false},

              // 草图环境：辅助编辑
              {"sketch.trim", "修剪",
               "SKETCH", "MODIFY", true, "T"},

              {"sketch.offset", "偏置",
               "SKETCH", "MODIFY", true},

              {"sketch.dimension", "尺寸标注",
               "SKETCH", "DIMENSIONS", true, "D"},

              {"sketch.constraint-coincident", "重合",
               "SKETCH", "CONSTRAINTS", true},

              {"sketch.constraint-parallel", "平行",
               "SKETCH", "CONSTRAINTS", true},

              {"sketch.constraint-perpendicular", "垂直",
               "SKETCH", "CONSTRAINTS", true},

               // 完成草图
               {"sketch.finish", "完成草图",
                "SKETCH", "FINISH", true, "Ctrl+Return"},
  };
  int order = 0;
  for (const auto& entry : entries) {
    ToolInfo info;
    info.id = entry.id; info.name = entry.name; info.tab = entry.tab; info.group = entry.group;
    info.icon = entry.id; std::replace(info.icon.begin(), info.icon.end(), '.', '-');
    if (info.id == "app.preferences") info.icon = "app-options";
    info.promoted = entry.promoted; info.order = order++; info.shortcut = entry.shortcut;
    info.tooltip = "";
    const std::string id = info.id, name = info.name;
    registry_.registerTool(std::make_unique<LambdaTool>(std::move(info), [this, id, name](ToolContext&) {
      if (id == "sketch.create") toolbar_->setContextualTab("SKETCH", true);
      if (id == "sketch.finish") toolbar_->setContextualTab("SKETCH", false);
      if (auto* label =
          findChild<QLabel*>("WorkspaceCaption")) {
          label->setText(
              toolbar_->currentTab() == "SKETCH"
              ? "草图"
              : "建模");
      }
      const auto text = qs(name) + "：当前功能尚未实现";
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
