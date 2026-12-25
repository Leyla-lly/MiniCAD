#include "app/CommandCard.h"
#include "app/Icons.h"
#include <QLabel>
#include <QLayout>
#include <QMouseEvent>
#include <QPushButton>
#include <QScrollArea>
#include <QShortcut>
#include <QStyle>
#include <QToolButton>
#include <QWheelEvent>
#include <algorithm>

namespace minicad {
CommandCard::CommandCard(QWidget* viewport, const QString& title, const QString& icon)
    : QFrame(viewport) {
    hide();
    setObjectName("CommandDialog");
    setAttribute(Qt::WA_NoMousePropagation);
    auto* stack = new QVBoxLayout(this);
    stack->setSizeConstraint(QLayout::SetNoConstraint);
    stack->setContentsMargins(1,1,1,1);
    stack->setSpacing(0);
    header_ = new QFrame(this);
    header_->setObjectName("CommandDialogTitle");
    header_->setFixedHeight(40);
    header_->setCursor(Qt::SizeAllCursor);
    header_->setToolTip("拖动标题栏移动面板，双击复位");
    auto* row = new QHBoxLayout(header_);
    row->setContentsMargins(12,3,8,3);
    auto* mark = new QToolButton(header_);
    mark->setIcon(fabricad::app::resourceIcon(icon));
    mark->setIconSize(QSize(22,22));
    mark->setAutoRaise(true);
    mark->setFocusPolicy(Qt::NoFocus);
    mark->setAttribute(Qt::WA_TransparentForMouseEvents);
    row->addWidget(mark);
    auto* name = new QLabel(title,header_);
    name->setProperty("textStyle","body");
    name->setStyleSheet("font-weight: bold; font-size: 14px;");
    name->setAttribute(Qt::WA_TransparentForMouseEvents);
    row->addWidget(name,1);
    auto* close = new QToolButton(header_);
    close->setObjectName("CardClose");
    close->setText(QStringLiteral("×"));
    close->setAccessibleName("关闭");
    close->setStyleSheet("font-size: 20px;");
    close->setAutoRaise(true);
    close->setFixedSize(26,26);
    close->setCursor(Qt::ArrowCursor);
    close->setToolTip("关闭");
    row->addWidget(close);
    stack->addWidget(header_);
    scroll_ = new QScrollArea(this);
    scroll_->setWidgetResizable(true);
    scroll_->setObjectName("CommandDialogScroll");
    stack->addWidget(scroll_,1);
    message_ = new QLabel(this);
    message_->setObjectName("CommandDialogMessage");
    message_->setWordWrap(true);
    message_->setContentsMargins(14,5,14,8);
    stack->addWidget(message_);
    auto* footer = new QWidget(this);
    footer->setObjectName("CardFooter");
    auto* actions = new QHBoxLayout(footer);
    actions->setContentsMargins(12,6,12,12);
    result_ = new QPushButton("显示结果",footer);
    auto* cancel = new QPushButton("取消",footer);
    cancel->setObjectName("CancelButton");
    ok_ = new QPushButton("确认",footer);
    ok_->setObjectName("OkButton");
    for(auto* b : {result_, cancel, ok_}) {
        b->setMinimumHeight(32);
        actions->addWidget(b,b==ok_ ? 4 : 3);
    }
    result_->setEnabled(false);
    ok_->setEnabled(false);
    stack->addWidget(footer);
    connect(cancel,&QPushButton::clicked,this,&QWidget::hide);
    connect(close,&QToolButton::clicked,this,&QWidget::hide);
    auto* esc = new QShortcut(QKeySequence(Qt::Key_Escape),this);
    connect(esc,&QShortcut::activated,this,&QWidget::hide);
    header_->installEventFilter(this);
    viewport->installEventFilter(this);
}
void CommandCard::setBody(QWidget* body) {
    body->setObjectName("CardBody");
    scroll_->setWidget(body);
}
void CommandCard::setMessage(const QString& text, bool error) {
    message_->setText(text);
    message_->setProperty("error",error);
    message_->style()->unpolish(message_);
    message_->style()->polish(message_);
}
void CommandCard::fitToViewport(QPoint pos) {
    const QSize area=parentWidget()->size();
    const int width=std::min(360,area.width());
    const int height=std::min(area.height(), 140 + scroll_->widget()->sizeHint().height());
    setGeometry(std::clamp(pos.x(),0,area.width()-width),
                std::clamp(pos.y(),0,area.height()-height),width,height);
}
void CommandCard::openCard() {
    moving_=false;
    ensurePolished();
    fitToViewport({12,12});
    show();
    raise();
}
void CommandCard::wheelEvent(QWheelEvent* e) { e->accept(); }
bool CommandCard::eventFilter(QObject* obj,QEvent* e) {
    if(obj==parentWidget() && e->type()==QEvent::Resize && isVisible())
        fitToViewport(pos());
    if(obj==header_) {
        if(e->type()==QEvent::MouseButtonDblClick) {
            moving_=false;
            fitToViewport({12,12});
            return true;
        }
        if(e->type()==QEvent::MouseButtonPress) {
            auto* m=static_cast<QMouseEvent*>(e);
            moving_=m->button()==Qt::LeftButton;
            grab_=m->globalPosition().toPoint()-mapToGlobal(QPoint());
            return moving_;
        }
        if(e->type()==QEvent::MouseMove && moving_) {
            auto* m=static_cast<QMouseEvent*>(e);
            fitToViewport(parentWidget()->mapFromGlobal(m->globalPosition().toPoint()-grab_));
            return true;
        }
        if(e->type()==QEvent::MouseButtonRelease) moving_=false;
    }
    return QFrame::eventFilter(obj,e);
}
}

