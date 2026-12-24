#pragma once

#include "app/SidebarPanel.h"
#include "app/MiniCadModelTree.h"

#include <QResizeEvent>
#include <QSplitter>
#include <QSplitterHandle>
#include <QTimer>
#include <QVBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QToolButton>

#include <algorithm>
#include <array>

namespace minicad {

    class MiniCadSidebar : public QWidget {
    public:
        explicit MiniCadSidebar(QWidget* parent = nullptr)
            : QWidget(parent)
        {
            setObjectName("SidebarHost");
            setAttribute(Qt::WA_StyledBackground);
            setMinimumWidth(260);

            layout_ = new QVBoxLayout(this);
            layout_->setContentsMargins(0, 0, 0, 0);
            layout_->setSpacing(0);

            splitter_ = new QSplitter(Qt::Vertical, this);
            splitter_->setObjectName("SidebarSplitter");
            splitter_->setChildrenCollapsible(false);
            splitter_->setHandleWidth(6);

            layout_->addWidget(splitter_, 1);
            layout_->addStretch(0);

            const char* keys[] = {
                "features", "model", "selection"
            };
            const char* titles[] = {
                "Features", "Model", "Selection"
            };
            const char* icons[] = {
                "feature", "component", "select"
            };

            for (int i = 0; i < 3; ++i) {
                auto* panel = new fabricad::app::SidebarPanel(
                    keys[i], titles[i], icons[i], splitter_);

                panel->setMinimumHeight(
                    fabricad::app::PanelHeader::kHeight);
                // 创建面板内容区域
                auto* body = new QWidget(panel);
                auto* bodyLayout = new QVBoxLayout(body);
                bodyLayout->setContentsMargins(12, 6, 12, 6);
                bodyLayout->setSpacing(6);

                const char* messages[] = {
                    "No features yet.",
                    "No model objects.",
                    "Nothing selected."
                };

                // FEATURES：数量、搜索、过滤
                if (i == 0) {
                    panel->header()->setCount(0);

                    auto* searchButton = panel->header()->addTool(
                        "FeatureSearchButton",
                        "search",
                        "Search features");

                    searchButton->setCheckable(true);

                    // 默认隐藏，点击搜索按钮后展开
                    auto* search = new QLineEdit(body);
                    search->setObjectName("FeatureSearch");
                    search->setPlaceholderText("Search features");
                    search->setClearButtonEnabled(true);
                    search->hide();
                    bodyLayout->addWidget(search);

                    connect(
                        searchButton, &QToolButton::toggled,
                        this, [panel, search](bool on) {
                            if (on)
                                panel->setCollapsed(false);

                            search->setVisible(on);

                            if (on)
                                search->setFocus();
                            else
                                search->clear();
                        });

                    auto* filterButton = panel->header()->addTool(
                        "FeatureFilterButton",
                        "select-filter-all",
                        "Filter features");

                    filterButton->setPopupMode(QToolButton::InstantPopup);

                    auto* filterMenu = new QMenu(filterButton);

                    for (const char* text : {
                             "Hide suppressed features",
                             "Only errors and warnings"
                        }) {
                        auto* action = filterMenu->addAction(text);
                        action->setCheckable(true);

                        // 尚未接入特征数据，暂时禁用
                        action->setEnabled(false);
                    }

                    filterButton->setMenu(filterMenu);
                }
                // MODEL：显示／隐藏全部实体
                else if (i == 1) {
                    auto* eyeButton = panel->header()->addTool(
                        "ModelMasterEye",
                        "eye",
                        "Show or hide all bodies");

                    // 没有模型时暂时禁用
                    eyeButton->setEnabled(false);
                }
                // SELECTION：选择数量
                else {
                    panel->header()->setCount(0);
                }

                if (i == 1) {
                    // MODEL 使用模型树，尽量占满内容区域
                    bodyLayout->setContentsMargins(0, 0, 0, 0);
                    bodyLayout->setSpacing(0);

                    auto* tree = new MiniCadModelTree(body);
                    bodyLayout->addWidget(tree, 1);
                }
                else {
                    // FEATURES、SELECTION 暂时保留空状态
                    auto* empty = new QLabel(messages[i], body);
                    empty->setObjectName("StatusDim");
                    empty->setWordWrap(true);

                    bodyLayout->addWidget(empty);
                    bodyLayout->addStretch(1);
                }

                panel->setBody(body);

                panels_[i] = panel;
                splitter_->addWidget(panel);
                splitter_->setStretchFactor(i, 0);

                // 折叠或展开后，统一重新分配高度
                connect(
                    panel,
                    &fabricad::app::SidebarPanel::collapsedChanged,
                    this,
                    [this](bool) {
                        scheduleLayout();
                    });
            }

            // 用户拖动分隔线后，记录展开面板的内容高度
            connect(
                splitter_, &QSplitter::splitterMoved,
                this, [this](int, int) {
                    if (applying_ || pending_)
                        return;

                    const auto sizes = splitter_->sizes();
                    constexpr int header =
                        fabricad::app::PanelHeader::kHeight;

                    for (int i = 0; i < 3; ++i) {
                        if (!panels_[i]->isCollapsed())
                            remembered_[i] =
                            std::max(1, sizes[i] - header);
                    }
                });

            scheduleLayout();
        }

    protected:
        void resizeEvent(QResizeEvent* event) override
        {
            QWidget::resizeEvent(event);
            scheduleLayout();
        }

    private:
        // 等当前显示/隐藏操作完成，再计算布局
        void scheduleLayout()
        {
            if (pending_)
                return;

            pending_ = true;

            QTimer::singleShot(0, this, [this] {
                pending_ = false;
                applyLayout();
                });
        }

        void applyLayout()
        {
            applying_ = true;

            constexpr int header =
                fabricad::app::PanelHeader::kHeight;

            int handle = splitter_->handleWidth();
            if (auto* h = splitter_->handle(1))
                handle = std::max(handle, h->sizeHint().height());

            const int gaps = 2 * handle;

            int open = 0;
            int weight = 0;

            for (int i = 0; i < 3; ++i) {
                if (!panels_[i]->isCollapsed()) {
                    ++open;
                    weight += remembered_[i];
                }
            }

            if (open == 0) {
                // 全部折叠：只保留三个标题，空白放在底部
                splitter_->setFixedHeight(3 * header + gaps);
                splitter_->setSizes({ header, header, header });
            }
            else {
                // 恢复为可以占满侧栏高度
                splitter_->setMinimumHeight(0);
                splitter_->setMaximumHeight(QWIDGETSIZE_MAX);

                layout_->invalidate();
                layout_->activate();

                const int available = std::max(
                    3 * header, contentsRect().height() - gaps);

                const int extra = available - 3 * header;

                QList<int> sizes;
                int assigned = 0;
                int remaining = open;

                for (int i = 0; i < 3; ++i) {
                    int share = 0;

                    if (!panels_[i]->isCollapsed()) {
                        --remaining;

                        share = remaining == 0
                            ? extra - assigned
                            : extra * remembered_[i]
                            / std::max(1, weight);

                        assigned += share;
                    }

                    sizes.append(header + share);
                }

                splitter_->setSizes(sizes);
            }

            applying_ = false;
        }

        QVBoxLayout* layout_ = nullptr;
        QSplitter* splitter_ = nullptr;

        std::array<fabricad::app::SidebarPanel*, 3> panels_{};
        std::array<int, 3> remembered_{ 460, 300, 170 };

        bool applying_ = false;
        bool pending_ = false;
    };

} // namespace minicad