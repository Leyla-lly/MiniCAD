#pragma once
#include <QVTKOpenGLNativeWidget.h>
#include <memory>

namespace minicad {
class CadViewport : public QVTKOpenGLNativeWidget {
public:
    explicit CadViewport(QWidget* parent = nullptr);
    ~CadViewport() override;
    // 长宽高单位为 mm。空字符串代表成功，否则返回错误说明。
    QString createBox(double length, double width, double height);
private:
    struct Scene;
    std::unique_ptr<Scene> scene_;
    void refreshColors();
};
}
