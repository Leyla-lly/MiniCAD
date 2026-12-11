#include "app/MiniCadWindow.h"
#include "app/MainToolbar.h"
#include "app/Icons.h"
#include "app/ThemeManager.h"
#include <QApplication>
#include <QFile>
#include <QMenu>
#include <QSignalSpy>
#include <QStatusBar>
#include <QTest>
#include <QToolButton>

class ToolbarIntegration : public QObject {
  Q_OBJECT
 private slots:
  void initTestCase() {
    qApp->setOrganizationName("MiniCADTests");
    qApp->setApplicationName("MiniCADTests");
    fabricad::app::ThemeManager::instance().install(*qApp, false);
  }
  void resourcesAndThemes() {
    minicad::MiniCadWindow w;
    for (auto* tool : w.registry().toolsFor(minicad::Workspace::Design)) {
      QVERIFY2(!fabricad::app::toolIconPath(tool->info()).isEmpty(), tool->info().id.c_str());
      const auto icon = fabricad::app::toolIcon(tool->info());
      QVERIFY(!icon.pixmap(24, 24).isNull());
    }
    for (auto theme : {fabricad::theme::Theme::Dark, fabricad::theme::Theme::Light}) {
      QStringList errors;
      auto qss = fabricad::app::ThemeManager::styleSheet(theme, &errors);
      QVERIFY(!qss.isEmpty());
      QVERIFY2(errors.isEmpty(), qPrintable(errors.join('\n')));
      QVERIFY(!qss.contains("@{"));
      const auto mode = theme == fabricad::theme::Theme::Dark
          ? fabricad::app::ThemeManager::Mode::Dark : fabricad::app::ThemeManager::Mode::Light;
      fabricad::app::ThemeManager::instance().setMode(mode, false);
      w.show();
      QTest::qWait(30);
      QVERIFY(!w.grab().isNull());
    }
  }
  void buttonsAndSketchPage() {
    minicad::MiniCadWindow w;
    w.show();
    QTest::qWait(40);
    auto find = [&](const char* id) -> QToolButton* {
      for (auto* button : w.toolbar()->findChildren<QToolButton*>())
        if (button->property("toolId").toString() == id && button->isVisible()) return button;
      return nullptr;
    };
    auto* extrude = find("part.extrude");
    QVERIFY(extrude);
    QSignalSpy spy(w.toolbar(), &fabricad::app::MainToolbar::toolTriggered);
    QTest::mouseClick(extrude, Qt::LeftButton);
    QCOMPARE(spy.count(), 1);
    QVERIFY(w.statusBar()->currentMessage().contains("part.extrude"));
    QVERIFY(!extrude->isChecked());
    auto* sketch = find("sketch.create");
    QVERIFY(sketch);
    QTest::mouseClick(sketch, Qt::LeftButton);
    QTest::qWait(30);
    QCOMPARE(w.toolbar()->currentTab(), std::string("SKETCH"));
    QTest::keyClick(&w, Qt::Key_L);
    QVERIFY(w.statusBar()->currentMessage().contains("sketch.line"));
    auto* rectangle = find("sketch.rectangle");
    QVERIFY(rectangle);
    QVERIFY(rectangle->menu());
    bool variantFound = false;
    for (auto* action : rectangle->menu()->actions())
      if (action->property("toolId").toString() == "sketch.rectangle-center") {
        action->trigger(); variantFound = true;
      }
    QVERIFY(variantFound);
    QVERIFY(w.statusBar()->currentMessage().contains("sketch.rectangle-center"));
    auto* finish = find("sketch.finish");
    QVERIFY(finish);
    QTest::mouseClick(finish, Qt::LeftButton);
    QTest::qWait(20);
    QCOMPARE(w.toolbar()->currentTab(), std::string("SOLID"));
  }
  void resizeAndFilter() {
    minicad::MiniCadWindow w;
    w.show();
    QTest::qWait(40);
    w.resize(600, 650);
    QTest::qWait(40);
    auto* toolbar = w.toolbar();
    QVERIFY(toolbar->isSectionCollapsed("MORE"));
    QVERIFY(toolbar->toolActionCount() > 20);
    // A folded command stays available through its caption menu.
    QAction* shell = nullptr;
    for (auto* action : toolbar->findChildren<QAction*>())
      if (action->property("toolId").toString() == "part.shell") { shell = action; break; }
    QVERIFY(shell);
    shell->trigger();
    QVERIFY(w.statusBar()->currentMessage().contains("part.shell"));
    w.resize(1800, 850);
    QTest::qWait(40);
    QVERIFY(!toolbar->isSectionCollapsed("CREATE"));
    toolbar->setDesignFilter(fabricad::app::DesignFilter::Assembly);
    QTest::qWait(30);
    QVERIFY(toolbar->isSectionCollapsed("CREATE"));
    QCOMPARE(toolbar->sectionWidgets().front()->property("section").toString(), QString("ASSEMBLE"));
    toolbar->setDesignFilter(fabricad::app::DesignFilter::Part);
    QTest::qWait(30);
    QVERIFY(!toolbar->isSectionCollapsed("CREATE"));
    w.grab().save("MiniCAD-toolbar-preview.png");
  }
};
QTEST_MAIN(ToolbarIntegration)
#include "ToolbarIntegration.moc"
