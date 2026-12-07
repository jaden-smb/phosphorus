#ifndef PHX_TOOLS_PHXSTUDIO_COMPONENT_INSPECTOR_H
#define PHX_TOOLS_PHXSTUDIO_COMPONENT_INSPECTOR_H

#include "components.h"
#include "host.h"
#include "model.h"  // read_text

namespace phxstudio {

class ComponentSchemaCache {
public:
    const CompSchema& get(Host& h) {
        if (checked_ == ~uint64_t(0) || h.ticks() - checked_ >= 30) {
            checked_ = h.ticks();
            const std::string path = join_path(h.root(), "build/components.json");
            const int64_t stamp = h.access(path) == Access::None ? 0 : file_stamp(path);
            if (stamp != stamp_) {
                stamp_ = stamp;
                std::string text;
                has_export_ = stamp && read_text(path, text) && CompSchema::parse(text, schema_);
                if (!has_export_) schema_ = {};
            }
        }
        return has_export_ ? schema_ : stock_component_schema();
    }

private:
    CompSchema schema_;
    uint64_t checked_ = ~uint64_t(0);
    int64_t stamp_ = 0;
    bool has_export_ = false;
};

constexpr int kComponentRow = 15;
enum class FieldEdit { Unchanged, Set, Reset };

// `value` starts at the effective value, including inheritance. Only an edit writes an override.
inline FieldEdit component_field_widget(twk::Gui& g, const Rect& row, uint32_t id,
                                        const std::string& label, const CompSchema::Field& f,
                                        std::string& value, bool overridden, const char* reset_help) {
    using namespace twk;
    Rect field = row;
    Rect name;
    if (row.h > 13) {
        name = cut_top(field, row.h - 13);
    } else {
        name = cut_left(field, (field.w - 14) / 2);
    }
    const Rect reset = cut_right(field, 14);
    g.text(name.x, name.y + 3, label, overridden ? g.th.text : g.th.dim, kSubText, name.w - 2);
    g.tip(name, label);
    if (g.icon_button(reset, kIconRefresh, reset_help, false, overridden)) return FieldEdit::Reset;
    bool changed = false;
    if (f.type == "hash") {
        changed = g.text_field(id, field, value, f.hash_default ? "C++ default" : "none", kFieldSelectAll,
                               "Name to hash; type <none> to override with no name");
        if (changed && value.empty()) return FieldEdit::Reset;
    } else if (f.type == "bool") {
        const bool on = value != "0" && value != "false";
        changed = g.button(field, on ? "true" : "false", Btn{ on, true, false, 0, "Click to toggle" });
        if (changed) value = on ? "0" : "1";
    } else if (f.type == "scalar") {
        double v = std::strtod(value.c_str(), nullptr);
        changed = g.float_field(id, field, v, -32768.0, 32767.99998474121, 0.1);
        if (changed) value = phxtool::BinDoc::fmt_float(v);
    } else {
        int64_t lo, hi;
        phxtool::BinDoc::type_range(f.type, lo, hi);
        int64_t v = std::strtoll(value.c_str(), nullptr, 10);
        changed = g.int_field(id, field, v, lo, hi);
        if (changed) value = std::to_string(v);
    }
    return changed ? FieldEdit::Set : FieldEdit::Unchanged;
}

// Leave the value cells' wheel gestures to their widgets; use the track or labels to scroll.
inline Rect component_scroll_rows(twk::Gui& g, Rect list, uint32_t id, int rows, int& scroll,
                                  int row_height = kComponentRow) {
    const int visible = std::max(0, list.h / row_height);
    scroll = twk::clamp_scroll(scroll, rows, visible);
    if (rows > visible && visible > 0) {
        const Rect track = twk::cut_right(list, 7);
        g.scrollbar_v(id, track, rows, visible, scroll);
        g.wheel_scroll(track, scroll, rows, visible, 3);
        g.wheel_scroll(Rect{ list.x, list.y, list.w / 2 - 7, list.h }, scroll, rows, visible, 3);
    }
    return list;
}

} // namespace phxstudio
#endif
