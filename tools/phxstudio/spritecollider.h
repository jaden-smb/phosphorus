// Studio's sprite collider editor reads and edits Level's existing prefab table, not the sprite.
#ifndef PHX_TOOLS_PHXSTUDIO_SPRITECOLLIDER_H
#define PHX_TOOLS_PHXSTUDIO_SPRITECOLLIDER_H

#include "model.h"
#include "projectdoc.h"
#include "../phxentity/editor.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace phxstudio {

inline constexpr int kLevelColliderMax = 4096;

struct ColliderSize {
    int w = -1, h = -1;  // -1 means Level uses the sprite size (no numeric column)
    bool enabled = true;

    bool operator==(const ColliderSize& other) const {
        return w == other.w && h == other.h && enabled == other.enabled;
    }
    ColliderSize effective(int frame_w, int frame_h) const {
        return {w < 0 ? std::min(frame_w, kLevelColliderMax) : w,
                h < 0 ? std::min(frame_h, kLevelColliderMax) : h, enabled};
    }
};

// In doubled sprite pixels so odd collider sizes keep their half-pixel edges. Level draws the
// sprite at Transform - (frame_w/2, frame_h/2), with integer division even for odd frames.
struct ColliderBounds { int left, top, right, bottom; };
inline ColliderBounds collider_bounds(int frame_w, int frame_h, ColliderSize size) {
    const int cx = 2 * (frame_w / 2), cy = 2 * (frame_h / 2);
    return {cx - size.w, cy - size.h, cx + size.w, cy + size.h};
}

inline int resize_collider_axis(int start, int screen_delta, double zoom, int limit) {
    return int(std::clamp(std::round(start + 2.0 * screen_delta / zoom), 0.0, double(limit)));
}

struct ColliderPrefab {
    std::string file;  // workspace-relative author table
    std::string type;

    bool operator==(const ColliderPrefab& other) const { return file == other.file && type == other.type; }
};

namespace spritecollider_detail {
using phxtool::BinDoc;

inline size_t column(const BinDoc& table, const char* name) {
    for (size_t i = 0; i < table.fields.size(); ++i) if (table.fields[i].name == name) return i;
    return table.fields.size();
}

// phxbin stores strN cells with N-1 bytes of text and Level looks up the first matching type.
inline std::string_view baked_name(const BinDoc& table, size_t row, size_t col) {
    const std::string_view name = table.str_cell(row, col);
    return name.substr(0, std::min(name.find('\0'), BinDoc::str_capacity(table.fields[col].type)));
}

inline bool numeric(const BinDoc& table, size_t col) {
    return col < table.fields.size() && (BinDoc::valid_type(table.fields[col].type) || table.field_is_flt(col));
}

inline int32_t level_int(const BinDoc& table, size_t row, size_t col, int32_t fallback) {
    if (!numeric(table, col)) return fallback;
    // A declared but unset cell is zero-filled by phxbin, not a Level fallback.
    if (!table.has_cell(row, col)) return 0;
    if (table.field_is_flt(col)) {
        const double v = float(table.flt_cell(row, col));
        return std::isnan(v) ? 0 : int32_t(std::clamp(v, double(INT32_MIN), double(INT32_MAX)));
    }
    const auto& type = table.fields[col].type;
    int64_t lo, hi;
    BinDoc::type_range(type, lo, hi);
    // Bake writes the low bytes and TableView reads the declared signedness (u32 narrows to i32).
    const auto bits = (uint64_t(table.records[row][col]) - uint64_t(lo)) & uint64_t(hi - lo);
    const int64_t n = lo + int64_t(bits);
    return int32_t(n > INT32_MAX ? n - (int64_t(1) << 32) : n);
}

inline int dimension_limit(const BinDoc& table, size_t col) {
    if (!numeric(table, col)) return -1;
    if (table.field_is_flt(col)) return kLevelColliderMax;
    int64_t lo, hi;
    BinDoc::type_range(table.fields[col].type, lo, hi);
    return int(std::min<int64_t>(hi, kLevelColliderMax));
}
} // namespace spritecollider_detail

// One candidate per runtime-resolvable type. Prioritize exact names, then Level's default table.
template <class CanRead>
std::vector<ColliderPrefab> find_collider_prefabs(const std::string& root, const std::vector<std::string>& files,
                                                 const std::string& asset, CanRead can_read) {
    using namespace spritecollider_detail;
    std::vector<ColliderPrefab> matches;
    for (const std::string& file : files) {
        if (lower_ext(file) != ".json" || starts_with(file, "build/") || file.find("/build/") != std::string::npos) continue;
        const std::string abs = join_path(root, file);
        std::string text;
        BinDoc table;
        if (!can_read(abs) || !read_text(abs, text) || kind_for(file, text) != FileKind::Table ||
            !BinDoc::load(text, table)) continue;
        const size_t tf = column(table, "type"), sf = column(table, "sprite");
        if (!table.field_is_str(tf) || !table.field_is_str(sf)) continue;
        std::set<std::string_view> seen;
        for (size_t r = 0; r < table.records.size(); ++r) {
            const std::string_view type = baked_name(table, r, tf);
            if (!type.empty() && seen.insert(type).second && baked_name(table, r, sf) == asset)
                matches.push_back({file, std::string(type)});
        }
    }
    std::sort(matches.begin(), matches.end(), [&](const ColliderPrefab& a, const ColliderPrefab& b) {
        if ((a.type == asset) != (b.type == asset)) return a.type == asset;
        const bool a_default = stem_of(a.file) == "prefabs", b_default = stem_of(b.file) == "prefabs";
        if (a_default != b_default) return a_default;
        return a.file != b.file ? a.file < b.file : a.type < b.type;
    });
    return matches;
}

class SpriteColliderDoc {
public:
    std::string path;
    ColliderSize size;
    int max_w = -1, max_h = -1;
    bool can_toggle = false;

    bool load(const std::string& abs, const std::string& type, const std::string& asset, Access access) {
        using namespace spritecollider_detail;
        BinDoc table;
        std::string source;
        if (access == Access::None || !read_text(abs, source) || !BinDoc::load(source, table)) return false;
        const size_t tf = column(table, "type"), sf = column(table, "sprite");
        if (!table.field_is_str(tf) || !table.field_is_str(sf)) return false;
        size_t row = 0;
        for (; row < table.records.size(); ++row) if (baked_name(table, row, tf) == type) break;
        if (row == table.records.size() || baked_name(table, row, sf) != asset) return false;
        const size_t w = column(table, "w"), h = column(table, "h"), collide = column(table, "collide");
        path = abs;
        resolved_ = canon_path(path);
        row_ = row;
        snapshot_ = std::move(source);
        max_w = dimension_limit(table, w);
        max_h = dimension_limit(table, h);
        can_toggle = collide == table.fields.size() || numeric(table, collide);
        size = saved_ = {max_w < 0 ? -1 : std::clamp(level_int(table, row, w, 0), 0, kLevelColliderMax),
                         max_h < 0 ? -1 : std::clamp(level_int(table, row, h, 0), 0, kLevelColliderMax),
                         level_int(table, row, collide, 1) != 0};
        return true;
    }

    bool dirty() const { return !(size == saved_); }
    void revert() { size = saved_; }
    void resize(int w, int h) {
        if (max_w >= 0) size.w = std::clamp(w, 0, max_w);
        if (max_h >= 0) size.h = std::clamp(h, 0, max_h);
    }
    void set_enabled(bool enabled) { if (can_toggle) size.enabled = enabled; }

    bool save(Access access, bool open, std::string* err = nullptr) {
        using namespace spritecollider_detail;
        if (!dirty()) return true;
        const auto fail = [&](const char* why) { if (err) *err = base_name(path) + why; return false; };
        if (access != Access::Write) return fail(" is not writable in this project");
        if (open) return fail(" is open in another tab - save and close that tab first");
        std::string current;
        if (canon_path(path) != resolved_ || !read_text(path, current) || current != snapshot_)
            return fail(" changed on disk - revert the collider draft and edit the new version");
        BinDoc table;
        if (!BinDoc::load(current, table, err)) return false;
        if (size.w != saved_.w) table.set_cell_text(row_, column(table, "w"), std::to_string(size.w));
        if (size.h != saved_.h) table.set_cell_text(row_, column(table, "h"), std::to_string(size.h));
        if (size.enabled != saved_.enabled) {
            size_t col = column(table, "collide");
            if (col == table.fields.size()) {
                table.add_field("collide", "u8");
                // The absent column used to enable every row; leaving cells unset would disable them.
                for (size_t r = 0; r < table.records.size(); ++r) if (r != row_) table.set_cell_text(r, col, "1");
            }
            table.set_cell_text(row_, col, size.enabled ? "1" : "0");
        }
        std::string output = table.save_json();
        if (!phxtool::save_author_text(path, output, err)) return false;
        snapshot_ = std::move(output);
        saved_ = size;
        return true;
    }

private:
    std::string resolved_, snapshot_;
    size_t row_ = 0;
    ColliderSize saved_;
};

} // namespace phxstudio
#endif // PHX_TOOLS_PHXSTUDIO_SPRITECOLLIDER_H
