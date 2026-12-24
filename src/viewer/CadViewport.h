#pragma once

#include <QVTKOpenGLNativeWidget.h>

namespace minicad {

    class CadViewport : public QVTKOpenGLNativeWidget {
    public:
        explicit CadViewport(QWidget* parent = nullptr);
    };

} // namespace minicad