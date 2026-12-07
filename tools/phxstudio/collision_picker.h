#ifndef PHX_TOOLS_PHXSTUDIO_COLLISION_PICKER_H
#define PHX_TOOLS_PHXSTUDIO_COLLISION_PICKER_H

#include "host.h"

namespace phxstudio {

inline void pick_collision_bits(Host& h, const std::string& title, uint16_t initial, uint16_t enabled,
                                std::function<void(uint16_t)> apply) {
    auto bits = std::make_shared<uint16_t>(initial);
    h.modal(title, 420, 185, [&h, initial, enabled, bits, apply = std::move(apply)](twk::Gui& g, Rect body) {
        const auto& names = h.collision_layers();
        for (size_t bit = 0; bit < names.size(); ++bit) {
            const uint16_t mask = uint16_t(1u << bit);
            const int w = body.w / 2;
            const Rect row{body.x + int(bit / 8) * w, body.y + int(bit % 8) * 16, w - 3, 13};
            const auto label = collision_bit_label(names, bit);
            if (!(enabled & mask)) { g.text(row.x + 3, row.y + 3, label, g.th.faint, twk::kSubText, row.w - 3); continue; }
            bool on = (*bits & mask) != 0;
            if (g.checkbox(row, label, on)) *bits ^= mask;
        }
        const int y = body.bottom() - 14;
        if (g.button({body.x, y, 76, 14}, "Apply", twk::Btn{true}) || g.key(PHX_KEY_ENTER)) {
            if (*bits != initial) apply(*bits);
            return false;
        }
        return !(g.button({body.x + 82, y, 76, 14}, "Cancel") || g.key(PHX_KEY_ESCAPE));
    });
}

} // namespace phxstudio
#endif
