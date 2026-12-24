#pragma once

#include "app/Icons.h"
#include "theme/Tokens.h"

#include <QHeaderView>
#include <QPainter>
#include <QTreeWidget>

namespace minicad {

    class MiniCadModelTree : public QTreeWidget {
    public:
        explicit MiniCadModelTree(QWidget* parent = nullptr)
            : QTreeWidget(parent)
        {
            // 沿用原版名称，匹配现有主题样式
            setObjectName("Browser");

            // 第二列预留给后续的可见性按钮
            setColumnCount(2);
            setHeaderHidden(true);

            header()->setStretchLastSection(false);
            header()->setSectionResizeMode(
                0, QHeaderView::Stretch);
            header()->setSectionResizeMode(
                1, QHeaderView::Fixed);
            header()->resizeSection(1, 32);

            setIconSize(QSize(16, 16));
            setIndentation(18);
            setUniformRowHeights(true);
            setMouseTracking(true);

            setSelectionMode(
                QAbstractItemView::SingleSelection);
            setEditTriggers(
                QAbstractItemView::NoEditTriggers);

            // 文档根节点
            auto* root = addNode(
                nullptr, "Untitled", "document", "document");

            // 原点与基准方向
            auto* origin = addNode(
                root, "Origin", "folder", "folder:origin");

            addNode(origin, "Origin Point",
                "point", "origin:O");

            addNode(origin, "X Axis",
                "axis", "origin:X");

            addNode(origin, "Y Axis",
                "axis", "origin:Y");

            addNode(origin, "Z Axis",
                "axis", "origin:Z");

            addNode(origin, "XY Plane",
                "plane", "origin:XY");

            addNode(origin, "XZ Plane",
                "plane", "origin:XZ");

            addNode(origin, "YZ Plane",
                "plane", "origin:YZ");

            // 没有创建模型时，这两个目录为空
            addNode(root, "Bodies",
                "folder", "folder:bodies");

            addNode(root, "Sketches",
                "folder", "folder:sketches");

            root->setExpanded(true);
            origin->setExpanded(false);
        }

    protected:
        // 参考原版：整行悬停、选中背景及左侧强调线
        void drawRow(
            QPainter* painter,
            const QStyleOptionViewItem& option,
            const QModelIndex& index) const override
        {
            using namespace fabricad::theme;

            const QRect row(
                0, option.rect.top(),
                viewport()->width(), option.rect.height());

            const bool selected =
                selectionModel()->isSelected(index);

            const bool hovered =
                option.state & QStyle::State_MouseOver;

            painter->fillRect(
                row,
                color(selected ? Tok::AccentSelFill
                    : hovered ? Tok::SurfaceHover
                    : Tok::SurfacePanel));

            if (selected) {
                painter->fillRect(
                    QRect(0, row.top(), 3, row.height()),
                    color(Tok::AccentIndicator));
            }

            QStyleOptionViewItem opt = option;
            opt.state &= ~(
                QStyle::State_Selected |
                QStyle::State_MouseOver |
                QStyle::State_HasFocus);

            QTreeWidget::drawRow(painter, opt, index);
        }

    private:
        QTreeWidgetItem* addNode(
            QTreeWidgetItem* parent,
            const QString& text,
            const QString& icon,
            const QString& key)
        {
            auto* item = parent
                ? new QTreeWidgetItem(parent)
                : new QTreeWidgetItem(this);

            item->setText(0, text);
            item->setIcon(
                0, fabricad::app::resourceIcon(icon));

            // 稳定标识，后面连接选择和模型数据时使用
            item->setData(0, Qt::UserRole, key);

            // 原版模型树使用 28 像素行高
            item->setSizeHint(0, QSize(0, 28));

            const bool folder = key.startsWith("folder:");

            item->setFont(
                0,
                fabricad::theme::font(
                    folder
                    ? fabricad::theme::TextStyle::Body
                    : fabricad::theme::TextStyle::Value));

            // 分类目录只负责展开，不当成模型对象选择
            if (folder)
                item->setFlags(Qt::ItemIsEnabled);

            return item;
        }
    };

} // namespace minicad