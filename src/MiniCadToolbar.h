#pragma once
#include <QWidget>
class QAction;

// Qt-only UI adapter: commands belong to MiniCAD, not FabriCAD's ToolManager.
class MiniCadToolbar final : public QWidget {
public:
    explicit MiniCadToolbar(QWidget* parent = nullptr);
    QAction* createBox = nullptr;
    QAction* fitView = nullptr;
    QAction* isoView = nullptr;
    QAction* shaded = nullptr;
    QAction* wireframe = nullptr;
};
