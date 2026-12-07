#ifndef PHX_TOOLS_PHXSTUDIO_COLLISION_LAYERS_H
#define PHX_TOOLS_PHXSTUDIO_COLLISION_LAYERS_H

#include <array>
#include <cstdint>
#include <cstdio>
#include <string>

namespace phxstudio {

using CollisionLayers = std::array<std::string, 16>;

inline bool collision_bits_field(const std::string& name) { return name == "layer" || name == "mask"; }

inline std::string collision_bit_label(const CollisionLayers& names, size_t bit) {
    char mask[7];
    std::snprintf(mask, sizeof(mask), "0x%04X", unsigned(uint16_t(1u << bit)));
    return std::string(mask) + "  " + (names[bit].empty() ? "Unnamed bit " + std::to_string(bit) : names[bit]);
}

inline uint16_t collision_editable_bits(int64_t lo, int64_t hi) {
    const int64_t bits = hi - lo;
    return bits >= UINT16_MAX ? UINT16_MAX : uint16_t(bits);
}

// Clip edits to the field's stored width, keep unrelated upper bits, and represent the high
// bit of a signed 8/16-bit author column as the corresponding negative number (not a clamp).
inline int64_t collision_store_bits(int64_t old, uint16_t bits, int64_t lo, int64_t hi) {
    const int64_t width_mask = hi - lo;
    if (width_mask > UINT16_MAX) return old - uint16_t(old) + bits;
    const int64_t value = bits & width_mask;
    return value <= hi ? value : value - width_mask - 1;
}

} // namespace phxstudio
#endif
