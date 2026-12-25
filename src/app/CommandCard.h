#pragma once
#include <QFrame>
class QLabel;
class QPushButton;
class QScrollArea;

namespace minicad {
// One modeless overlay attached directly to the viewport.
class CommandCard : public QFrame {
public:
    CommandCard(QWidget* viewport, const QString& title, const QString& icon);
    void openCard();
protected:
    void setBody(QWidget* body);
    void setMessage(const QString& text, bool error = false);
    bool eventFilter(QObject* object, QEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    QPushButton *result_, *ok_;
private:
    void fitToViewport(QPoint pos);
    QWidget* header_;
    QLabel* message_;
    QScrollArea* scroll_;
    QPoint grab_;
    bool moving_ = false;
};
}
