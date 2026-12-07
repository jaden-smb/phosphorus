// tools/phxstudio/components.h — the game's reflected components (phx/ecs/reflect.h) as Phosphorus
// Studio sees them, and how the table editor's prefab inspector applies one to a prefab record.
// `make game` writes <project>/build/components.json from the built game itself (the engine's
// desktop entry, PHX_DUMP_COMPONENTS); this parses it. Headless, unit-tested in the editors suite.
// Before a project exports one, Studio uses the engine's stock behaviour schema.
//
// On a prefab record, component C with field f is: C's name in the record's `components` column
// (space separated, "Enemy Coin"), plus a column `C_f` holding the value (the level loader reads
// the same names; a spawn property `C_f` overrides it per placed spawn).
#ifndef PHX_TOOLS_PHXSTUDIO_COMPONENTS_H
#define PHX_TOOLS_PHXSTUDIO_COMPONENTS_H

#include "json.h"                  // tools/phxpack
#include "../phxentity/editor.h"   // BinDoc
#include "phx/runtime/behaviours.h"
#include "phx/runtime/field_schema.h"

#include <algorithm>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

namespace phxstudio {

struct CompSchema {
    struct Field {
        std::string name, type;  // i8 u8 i16 u16 i32 u32 bool scalar hash
        double def = 0;
        bool hash_default = true;  // older exports don't distinguish an unnamed C++ default from zero

        std::string default_text() const {
            if (type == "hash") return "";
            if (type == "scalar") return phxtool::BinDoc::fmt_float(def);
            return std::to_string(int64_t(def));
        }
    };
    struct Comp  { std::string name; std::vector<Field> fields; };
    std::vector<Comp> comps;

    static bool parse(const std::string& json, CompSchema& out, std::string* err = nullptr) {
        out = CompSchema{};
        phxtool::JsonValue root;
        std::string e;
        if (!phxtool::JsonParser::parse(json, root, &e)) { if (err) *err = e; return false; }
        const phxtool::JsonValue* cs = root.find("components");
        if (!cs || !cs->is_arr()) { if (err) *err = "no \"components\" array"; return false; }
        for (const phxtool::JsonValue& c : cs->arr) {
            Comp comp;
            comp.name = c.str_at("name");
            if (comp.name.empty()) continue;
            if (const phxtool::JsonValue* fs = c.find("fields"); fs && fs->is_arr())
                for (const phxtool::JsonValue& f : fs->arr) {
                    Field fl;
                    fl.name = f.str_at("name");
                    fl.type = f.str_at("type");
                    if (const phxtool::JsonValue* d = f.find("default")) fl.def = d->type == phxtool::JsonValue::Bool ? (d->boolean ? 1 : 0) : d->as_num();
                    if (const auto* d = f.find("has_default"); d && d->type == phxtool::JsonValue::Bool)
                        fl.hash_default = d->boolean;
                    if (!fl.name.empty()) comp.fields.push_back(fl);
                }
            out.comps.push_back(comp);
        }
        return true;
    }
    const Comp* find(const std::string& name) const {
        for (const Comp& c : comps) if (c.name == name) return &c;
        return nullptr;
    }
};

namespace component_detail {
template <class T>
CompSchema::Comp stock_component(const char* name, std::initializer_list<phx::FieldInfo> fields) {
    const T defaults{};
    CompSchema::Comp component{name, {}};
    component.fields.reserve(fields.size());
    for (const auto& f : fields) {
        const double value = phx::schema_detail::default_of(f, &defaults);
        const bool hash = f.type == phx::FieldType::Hash;
        component.fields.push_back({f.name, phx::schema_detail::type_name(f.type), hash ? 0 : value, !hash || value != 0});
    }
    return component;
}
} // namespace component_detail

inline const CompSchema& stock_component_schema() {
    static const CompSchema schema = [] {
        using namespace phx;
        CompSchema result;
#define PHX_ADD_STOCK_SCHEMA(T, ...) result.comps.push_back(component_detail::stock_component<T>(#T, {__VA_ARGS__}))
        PHX_STOCK_BEHAVIOUR_COMPONENTS(PHX_ADD_STOCK_SCHEMA)
#undef PHX_ADD_STOCK_SCHEMA
        return result;
    }();
    return schema;
}

// The phxbin column type that holds a reflected field (scalar is authored as a decimal, a hash as
// the text it is the hash of; bool as 0/1).
inline std::string comp_column_type(const std::string& field_type) {
    if (field_type == "scalar") return "f32";
    if (field_type == "hash")   return "str16";
    if (field_type == "bool")   return "u8";
    return field_type;                       // i8 u8 i16 u16 i32 u32 are phxbin types already
}
inline std::string comp_column(const std::string& comp, const std::string& field) { return comp + "_" + field; }

// The component names listed in a `components` cell.
inline std::vector<std::string> split_components(const std::string& cell) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : cell + " ") {
        if (c == ' ' || c == ',' || c == '\t') { if (!cur.empty()) out.push_back(cur); cur.clear(); }
        else cur += c;
    }
    return out;
}

// The index of the `components` column (fields.size() when there is none).
inline size_t components_field(const phxtool::BinDoc& d) {
    for (size_t f = 0; f < d.fields.size(); ++f) if (d.fields[f].name == "components") return f;
    return d.fields.size();
}

inline bool record_has_component(const phxtool::BinDoc& d, size_t rec, const std::string& comp) {
    const size_t cf = components_field(d);
    if (cf == d.fields.size() || rec >= d.records.size()) return false;
    const std::string& cell = d.str_cell(rec, cf);
    for (size_t start = cell.find_first_not_of(" ,\t"); start != std::string::npos;) {
        size_t end = cell.find_first_of(" ,\t", start);
        if (end == std::string::npos) end = cell.size();
        if (end - start == comp.size() && cell.compare(start, comp.size(), comp) == 0) return true;
        start = cell.find_first_not_of(" ,\t", end);
    }
    return false;
}

inline size_t component_field_index(const phxtool::BinDoc& d, const std::string& column) {
    for (size_t i = 0; i < d.fields.size(); ++i) if (d.fields[i].name == column) return i;
    return d.fields.size();
}

// Numeric phxbin columns are dense after baking. Populate only missing cells of records that
// use the component before writing a value, so introducing a column cannot replace C++ defaults
// with baked zeroes. For hashes, an empty string keeps the C++ default.
inline size_t ensure_component_field(phxtool::BinDoc& d, const CompSchema::Comp& c,
                                     const CompSchema::Field& f, const std::string& column) {
    const size_t fi = component_field_index(d, column);
    if (fi == d.fields.size() && !d.add_field(column, comp_column_type(f.type))) return fi;
    if (f.type != "hash") {
        const std::string value = f.default_text();
        for (size_t r = 0; r < d.records.size(); ++r)
            if (!d.has_cell(r, fi) && record_has_component(d, r, c.name)) d.set_cell_text(r, fi, value);
    }
    return fi;
}

// Turn component `c` on or off for record `rec`. Enabling fills missing numeric defaults
// for every record using it.
// Turning off preserves the columns and authored values. False when nothing changed.
inline bool set_record_component(phxtool::BinDoc& d, size_t rec, const CompSchema::Comp& c, bool on) {
    if (rec >= d.records.size() || record_has_component(d, rec, c.name) == on) return false;
    size_t cf = components_field(d);
    if (cf == d.fields.size()) {
        if (!on) return false;
        d.add_field("components", "str64");
        cf = components_field(d);
    }
    std::vector<std::string> names = split_components(d.str_cell(rec, cf));
    if (on) names.push_back(c.name);
    else names.erase(std::remove(names.begin(), names.end(), c.name), names.end());
    std::string cell;
    for (const std::string& n : names) cell += (cell.empty() ? "" : " ") + n;
    d.set_str(rec, cf, cell);
    if (!on) return true;

    for (const auto& f : c.fields) ensure_component_field(d, c, f, comp_column(c.name, f.name));
    return true;
}

} // namespace phxstudio
#endif // PHX_TOOLS_PHXSTUDIO_COMPONENTS_H
