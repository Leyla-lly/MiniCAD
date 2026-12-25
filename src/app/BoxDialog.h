#pragma once
#include "app/CommandCard.h"
#include <array>
class QLineEdit;
namespace minicad {
class CadViewport;
class BoxDialog final : public CommandCard {
public:
    explicit BoxDialog(CadViewport* viewport);
    void begin();
private:
    CadViewport* viewport_;
    void submit();
    std::array<QLineEdit*,3> dimensions_{};
    void validate();
};
}
