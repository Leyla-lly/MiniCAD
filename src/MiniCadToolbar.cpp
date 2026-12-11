// Lightweight MiniCAD adaptation of FabriCAD's grouped toolbar presentation.
// Portions adapted from maxDTM/fabricad src/app/MainToolbar.cpp.
// SPDX-License-Identifier: LGPL-2.1-or-later
#include "MiniCadToolbar.h"
#include <QAction>
#include <QActionGroup>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QMenu>
#include <QScrollArea>
#include <QToolButton>
#include <QVBoxLayout>

namespace {
QAction* action(QObject* owner, const QString& text, const QString& icon,
                bool enabled = true) {
    auto* a = new QAction(QIcon(":/minicad/icons/" + icon + ".svg"), text, owner);
    a->setEnabled(enabled);
    a->setToolTip(enabled ? text : text + QStringLiteral("：尚未接入 MiniCAD"));
    return a;
}
void group(QHBoxLayout* row, const QString& name,
           std::initializer_list<QAction*> actions) {
    auto* box = new QWidget;
    box->setObjectName("RibbonGroup");
    auto* column = new QVBoxLayout(box);
    column->setContentsMargins(8, 4, 8, 2);
    column->setSpacing(2);
    auto* buttons = new QHBoxLayout;
    buttons->setSpacing(3);
    auto* menu = new QMenu(box);
    for (QAction* a : actions) {
        auto* button = new QToolButton(box);
        button->setObjectName("RibbonTool");
        button->setDefaultAction(a);
        button->setAutoRaise(true);
        button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        button->setIconSize(QSize(28, 28));
        button->setMinimumSize(58, 56);
        buttons->addWidget(button);
        menu->addAction(a);  // Same action: button/menu states stay synchronized.
    }
    column->addLayout(buttons);
    auto* caption = new QToolButton(box);
    caption->setObjectName("RibbonGroupLabel");
    caption->setText(name + QStringLiteral(" ▾"));
    caption->setMenu(menu);
    caption->setPopupMode(QToolButton::InstantPopup);
    caption->setAutoRaise(true);
    caption->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    column->addWidget(caption);
    row->addWidget(box);
    auto* divider = new QFrame;
    divider->setFrameShape(QFrame::VLine);
    divider->setObjectName("ToolbarDivider");
    row->addWidget(divider);
}
}
MiniCadToolbar::MiniCadToolbar(QWidget* parent) : QWidget(parent) {
    setObjectName("MiniCadToolbar");
    setAttribute(Qt::WA_StyledBackground);
    auto* outer = new QHBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    auto* scroll = new QScrollArea(this);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto* page = new QWidget;
    auto* row = new QHBoxLayout(page);
    row->setContentsMargins(4, 0, 4, 0);
    row->setSpacing(0);
    // Keep sections readable on narrow windows; horizontal scrolling is the
    // simplified fallback, replacing upstream's multi-stage collapse algorithm.
    row->setSizeConstraint(QLayout::SetMinimumSize);
    createBox = action(this, QStringLiteral("长方体"), "part-box");
    group(row, QStringLiteral("创建"), {
        createBox,
        action(this, QStringLiteral("圆柱"), "part-cylinder", false),
        action(this, QStringLiteral("球体"), "part-sphere", false)});
    group(row, QStringLiteral("建模"), {
        action(this, QStringLiteral("拉伸"), "part-extrude", false),
        action(this, QStringLiteral("旋转"), "part-revolve", false)});
    group(row, QStringLiteral("修改"), {
        action(this, QStringLiteral("圆角"), "part-fillet", false),
        action(this, QStringLiteral("倒角"), "part-chamfer", false)});
    fitView = action(this, QStringLiteral("适合窗口"), "zoom");
    isoView = action(this, QStringLiteral("轴测图"), "view-iso");
    shaded = action(this, QStringLiteral("着色"), "view-shaded");
    wireframe = action(this, QStringLiteral("线框"), "view-wireframe");
    auto* modes = new QActionGroup(this);
    modes->setExclusive(true);
    for (auto* a : {shaded, wireframe}) {
        a->setCheckable(true);
        modes->addAction(a);
    }
    shaded->setChecked(true);
    group(row, QStringLiteral("视图"), {fitView, isoView, shaded, wireframe});
    row->addStretch();
    scroll->setWidget(page);
    outer->addWidget(scroll);
    setFixedHeight(112);
    setStyleSheet(QStringLiteral(R"(
        #MiniCadToolbar { background: #232831; border-bottom: 1px solid #414957; }
        #MiniCadToolbar QScrollArea, #MiniCadToolbar QScrollArea > QWidget > QWidget {
            background: #232831;
        }
        #MiniCadToolbar QToolButton { color: #e5e9ef; border: 1px solid transparent;
            border-radius: 3px; padding: 3px; }
        #MiniCadToolbar QToolButton:hover { background: #343e4d; border-color: #566579; }
        #MiniCadToolbar QToolButton:checked { background: #335367; border-color: #70c6da; }
        #MiniCadToolbar QToolButton:disabled { color: #828a96; }
        #RibbonGroupLabel { font-size: 11px; }
        #ToolbarDivider { color: #414957; }
    )"));
}
