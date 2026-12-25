#include "viewer/CadViewport.h"
#include "app/BoxDialog.h"
#include "app/Icons.h"
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>
#include <QRegularExpression>
#include <cmath>

namespace minicad {
BoxDialog::BoxDialog(CadViewport* viewport)
    : CommandCard(viewport,"长方体","part-box"), viewport_(viewport) {
    auto* body = new QWidget;
    auto* stack = new QVBoxLayout(body);
    stack->setContentsMargins(14,10,14,8);
    stack->setSpacing(9);
    auto section=[&](const QString& text){
        auto* line=new QHBoxLayout;
        auto* title=new QLabel(text,body);
        title->setProperty("textStyle","body");
        title->setStyleSheet("font-weight: bold;");
        line->addWidget(title);
        auto* rule=new QFrame(body);
        rule->setFixedHeight(1);
        rule->setStyleSheet("background: palette(mid); border: none;");
        line->addWidget(rule,1);
        stack->addLayout(line);
    };
    auto* method=new QHBoxLayout;
    method->addWidget(new QLabel("创建方式",body));
    method->addStretch();
    method->addWidget(new QLabel("原点和边长",body));
    stack->addLayout(method);
    section("原点");
    auto* origin=new QHBoxLayout;
    auto* label=new QLabel("指定点",body);
    label->setFixedWidth(92);
    origin->addWidget(label);
    auto* point=new QPushButton(fabricad::app::resourceIcon("construct-point"),"绝对原点 (0, 0, 0)",body);
    point->setProperty("selectionInput",true);
    point->setObjectName("BoxOrigin");
    point->setToolTip("当前使用绝对原点，暂不支持鼠标选点");
    point->setEnabled(false);
    origin->addWidget(point,1);
    stack->addLayout(origin);
    section("尺寸");
    auto* grid=new QGridLayout;
    grid->setColumnMinimumWidth(0,92);
    grid->setColumnStretch(1,1);
    grid->setVerticalSpacing(8);
    const QStringList labels{"长度 (XC)","宽度 (YC)","高度 (ZC)"};
    const QStringList keys{"BoxLength","BoxWidth","BoxHeight"};
    for(int i=0;i<3;++i) {
        auto* edit=dimensions_[i]=new QLineEdit(body);
        edit->setObjectName(keys[i]);
        edit->setAccessibleName(labels[i]);
        edit->setAlignment(Qt::AlignRight);
        edit->setMaxLength(18);
        grid->addWidget(new QLabel(labels[i],body),i,0);
        grid->addWidget(edit,i,1);
        grid->addWidget(new QLabel("mm",body),i,2);
        connect(edit,&QLineEdit::textChanged,this,[this]{validate();});
    }
    stack->addLayout(grid);
    stack->addStretch();
    setBody(body);
    result_->setToolTip("此版本暂不支持临时显示结果");
    connect(ok_, &QPushButton::clicked,this,&BoxDialog::submit);
    for(auto* field : dimensions_)
        connect(field,&QLineEdit::returnPressed,this,&BoxDialog::submit);
}
void BoxDialog::begin() {
    if(!isVisible()) {
        dimensions_[0]->setText("80");
        dimensions_[1]->setText("60");
        dimensions_[2]->setText("40");
        validate();
        openCard();
    }
    raise();
    dimensions_[0]->setFocus();
    dimensions_[0]->selectAll();
}
void BoxDialog::validate() {
    static const QRegularExpression number(R"(^([0-9]+(\.[0-9]*)?|\.[0-9]+)$)");
    bool error=false;
    for(auto* edit:dimensions_) {
        bool ok=false;
        const auto text=edit->text().trimmed();
        const double value=text.toDouble(&ok);
        const bool bad=!ok || !std::isfinite(value) || value<=0 || !number.match(text).hasMatch();
        if(edit->property("invalid").toBool()!=bad) {
            edit->setProperty("invalid",bad);
            edit->style()->unpolish(edit);
            edit->style()->polish(edit);
            edit->update();
        }
        error|=bad;
    }
    ok_->setEnabled(!error);
    setMessage(error ? "长、宽、高均须为大于 0 的数字。" : "从绝对原点沿 X、Y、Z 正方向创建。",error);
}
void BoxDialog::submit()
{
    if (!isVisible()) return;
    validate();
    if (!ok_->isEnabled()) return;
    const QString error=viewport_->createBox(
        dimensions_[0]->text().toDouble(),
        dimensions_[1]->text().toDouble(),
        dimensions_[2]->text().toDouble());
    if (!error.isEmpty()) {
        setMessage(error,true);
        return;
    }
    hide();
    viewport_->setFocus();
}
}
