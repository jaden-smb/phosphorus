// tools/phxpack/tiled.h — import a Tiled `.tmj` (JSON) map into engine-shaped data: tile layers
// (the engine's 0=empty, GID=tile+1 convention — which Tiled gives directly when firstgid==1)
// plus object groups as spawn points. Host-only (uses json.h).
//
// Shared collision tables live beside the tileset PNG, in local tile order. Without one,
// a map uses its embedded Tiled per-tile class/properties as before; without either table
// every non-empty tile on the gameplay layer is solid (TileGrid's solid_from fallback).
#ifndef PHX_TOOLS_TILED_H
#define PHX_TOOLS_TILED_H

#include "json.h"
#include "phx/resource/bundle.h"   // kTileFlag* — the baked per-tile collision flag values

#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace phxtool {

// A Tiled custom property on an object: `type` is Tiled's ("int", "float", "bool", "string",
// "color", "file", …); `value` is its text form ("12", "0.5", "true", "hello").
struct TiledProp {
    std::string name, type = "string", value;
    bool operator==(const TiledProp& o) const { return name == o.name && type == o.type && value == o.value; }
};

struct TiledSpawn {
    std::string name;        // object name
    std::string type;        // object type/class (-> spawn type hash at bake time)
    int x = 0, y = 0, w = 0, h = 0;
    std::vector<TiledProp> props;   // per-instance properties (baked into the spawn extension)
};

struct TiledMap {
    int width = 0, height = 0, tile_w = 0, tile_h = 0;
    std::string tileset;                       // name of the first tileset (-> texture ref)
    std::string tileset_image;
    int first_gid = 1, tileset_cols = 0, tileset_count = 0, tileset_img_w = 0, tileset_img_h = 0;
    int tileset_tile_w = 0, tileset_tile_h = 0;
    bool multiple_tilesets = false;
    std::vector<std::vector<uint16_t>> layers; // tile-layer GIDs (flip bits stripped)
    std::vector<std::string> layer_names;      // one per tile layer, same order as `layers`
    // Tiled's native per-layer parallax factors (parallaxx/parallaxy, default 1) — one pair
    // per tile layer, same order as `layers`. Carried into the baked Tilemap as Q16.
    std::vector<std::pair<double,double>> layer_parallax;
    // Per-tile collision flags (kTileFlag*), indexed by GID (0 = empty).
    std::vector<uint8_t> tile_flags;
    std::vector<TiledSpawn> spawns;            // flattened from every object group
    bool has_parallax() const {
        for (auto& p : layer_parallax) if (p.first != 1.0 || p.second != 1.0) return true;
        return false;
    }
    bool has_tile_flags() const { return !tile_flags.empty(); }
};

// Tiled GIDs carry flip/rotate flags in the top 4 bits; the index is the low 28.
inline uint32_t tiled_gid_index(double raw) { return uint32_t(int64_t(raw)) & 0x0FFFFFFFu; }

// Map a Tiled per-tile class string / property name to a collision flag bit (0 = not one).
inline uint8_t tiled_flag_of(const std::string& s) {
    if (s == "solid")                    return phx::kTileFlagSolid;
    if (s == "oneway" || s == "one_way") return phx::kTileFlagOneWay;
    if (s == "hazard")                   return phx::kTileFlagHazard;
    return 0;
}

// Use the full PNG name, so this is neither an independently baked asset nor a generic JSON
// document. The adjacent name also works when the same image is referenced from other folders.
inline std::string tiled_collision_path(const std::string& image) {
    if (image.size() < 4) return {};
    std::string ext = image.substr(image.size() - 4);
    for (char& c : ext) if (c >= 'A' && c <= 'Z') c = char(c + ('a' - 'A'));
    return ext == ".png" ? image + ".phxflags" : std::string{};
}

inline std::string tiled_image_path(const std::string& map, const std::string& image) {
    return (std::filesystem::path(map).parent_path() / image).lexically_normal().generic_string();
}

inline std::string tiled_tileset_name(const JsonValue& tileset) {
    std::string name = tileset.str_at("name");
    if (name.empty()) name = tileset.str_at("image");
    if (name.empty()) name = tileset.str_at("source");
    const size_t slash = name.find_last_of("/\\");
    if (slash != std::string::npos) name.erase(0, slash + 1);
    const size_t dot = name.find_last_of('.');
    if (dot != std::string::npos) name.resize(dot);
    return name;
}

inline std::string tiled_map_collision_path(const std::string& map, const std::string& image,
                                            const std::string& name) {
    if (image.empty() && name.empty()) return {};
    return tiled_collision_path(tiled_image_path(map, image.empty() ? name + ".png" : image));
}

struct TiledCollisionGrid {
    int w, h;                // tile size in pixels; local IDs run left-to-right, top-to-bottom
    int first_gid;
    int atlas_w, atlas_h;    // declared tileset tile size (zero if omitted)
    bool multiple_tilesets;
};

// Missing is not an I/O error; an empty or broken file is. Also used when hashing the
// dependency in the packer's incremental input lock.
inline bool tiled_read_collision_source(const std::string& path, std::optional<std::string>& source,
                                        std::string* err = nullptr) {
    namespace fs = std::filesystem;
    auto fail = [&](const std::string& why) {
        if (err) *err = path + ": " + why;
        return false;
    };
    source.reset();
    if (path.empty()) return true;
    std::error_code ec;
    const auto entry = fs::symlink_status(path, ec);
    if (entry.type() == fs::file_type::not_found) return true;
    if (ec) return fail("cannot inspect collision flags: " + ec.message());
    if (!fs::is_regular_file(fs::status(path, ec))) return fail("cannot read collision flags (not a regular file)");
    FILE* file = std::fopen(path.c_str(), "rb");
    if (!file) return fail("cannot read collision flags");
    std::string& text = source.emplace();
    char buf[4096];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof(buf), file)) > 0) text.append(buf, n);
    const bool read_ok = !std::ferror(file);
    std::fclose(file);
    if (!read_ok) return fail("cannot finish reading collision flags");
    return true;
}

// Indexed by local tile ID + 1, like the engine. Empty means absent; {0} explicitly
// disables legacy all-solid behavior. The on-disk array begins at local tile ID zero.
inline bool tiled_read_collision(const std::string& path, const TiledCollisionGrid& grid,
                                 std::vector<uint8_t>& flags, std::string* err = nullptr) {
    std::optional<std::string> source;
    flags.clear();
    if (!tiled_read_collision_source(path, source, err)) return false;
    if (!source) return true;
    auto fail = [&](const std::string& why) {
        if (err) *err = path + ": " + why;
        return false;
    };
    JsonValue root;
    std::string why;
    if (!JsonParser::parse(*source, root, &why)) return fail("invalid collision JSON: " + why);
    const JsonValue* values = root.find("flags");
    if (!values || !values->is_arr()) return fail("expected a 'flags' array of collision masks");
    const JsonValue* w = root.find("tilewidth");
    const JsonValue* h = root.find("tileheight");
    if (!w || !h || w->as_num() != grid.w || h->as_num() != grid.h ||
        (grid.atlas_w && grid.atlas_w != grid.w) || (grid.atlas_h && grid.atlas_h != grid.h))
        return fail("collision tile grid does not match the map's " + std::to_string(grid.w) + "x" +
                    std::to_string(grid.h) + " tiles");
    if (grid.multiple_tilesets) return fail("shared collision flags require a single tileset");
    if (grid.first_gid < 1 || grid.first_gid > 0xFFFF || values->arr.size() > size_t(0x10000 - grid.first_gid))
        return fail("collision flags exceed the tileset's GID range");

    constexpr int mask = phx::kTileFlagSolid | phx::kTileFlagOneWay | phx::kTileFlagHazard;
    flags.reserve(values->arr.size() + 1);
    flags.push_back(0);
    for (const JsonValue& v : values->arr) {
        const double f = v.as_num(-1);
        if (!(f >= 0 && f <= mask) || int(f) != f) return fail("invalid collision mask at tile " + std::to_string(flags.size() - 1));
        flags.push_back(uint8_t(f));
    }
    while (flags.size() > 1 && !flags.back()) flags.pop_back();
    return true;
}

// A property value's text form: numbers print without a trailing ".0" when whole, bools as
// "true"/"false", strings as themselves.
inline std::string tiled_value_text(const JsonValue* v) {
    if (!v) return "";
    if (v->type == JsonValue::Bool) return v->boolean ? "true" : "false";
    if (v->type == JsonValue::Num) {
        const double n = v->number;
        if (n == double(int64_t(n)) && n > -1e15 && n < 1e15) return std::to_string(int64_t(n));
        char buf[40];
        std::snprintf(buf, sizeof(buf), "%.9g", n);
        return buf;
    }
    return v->as_str();
}

inline bool tiled_load(const std::string& text, TiledMap& out, std::string* err = nullptr) {
    auto fail = [&](const std::string& why) {
        if (err) *err = why;
        return false;
    };

    JsonValue root;
    std::string jerr;
    if (!JsonParser::parse(text, root, &jerr)) return fail("invalid JSON: " + jerr);
    if (!root.is_obj()) return fail("top level is not a JSON object (expected a Tiled map)");

    out.width  = root.int_at("width");
    out.height = root.int_at("height");
    out.tile_w = root.int_at("tilewidth");
    out.tile_h = root.int_at("tileheight");
    if (out.width <= 0 || out.height <= 0 || out.tile_w <= 0 || out.tile_h <= 0)
        return fail("missing/invalid map header (width, height, tilewidth, tileheight must be > 0)");

    // First tileset: its name (or image/source stem) -> the texture this map references, and
    // its per-tile metadata -> the collision flags table.
    if (const JsonValue* ts = root.find("tilesets"); ts && ts->is_arr() && !ts->arr.empty()) {
        out.multiple_tilesets = ts->arr.size() > 1;
        const JsonValue& t0 = ts->arr[0];
        out.tileset = tiled_tileset_name(t0);

        out.tileset_image = t0.str_at("image");
        out.first_gid = t0.int_at("firstgid", 1);
        out.tileset_cols = t0.int_at("columns");
        out.tileset_count = t0.int_at("tilecount");
        out.tileset_img_w = t0.int_at("imagewidth");
        out.tileset_img_h = t0.int_at("imageheight");
        out.tileset_tile_w = t0.int_at("tilewidth");
        out.tileset_tile_h = t0.int_at("tileheight");
        if (const JsonValue* tiles = t0.find("tiles"); tiles && tiles->is_arr()) {
            for (const JsonValue& tv : tiles->arr) {
                const JsonValue* idv = tv.find("id");
                if (!idv) continue;
                const int64_t gid = int64_t(out.first_gid) + idv->as_int();
                if (gid <= 0 || gid > 0xFFFF) continue;
                uint8_t f = 0;
                // Tiled 1.9+ per-tile "class" (older exports call it "type")
                f |= tiled_flag_of(tv.str_at("class"));
                f |= tiled_flag_of(tv.str_at("type"));
                if (const JsonValue* props = tv.find("properties"); props && props->is_arr())
                    for (const JsonValue& p : props->arr)
                        if (p.find("value") && p.find("value")->as_bool())
                            f |= tiled_flag_of(p.str_at("name"));
                if (!f) continue;
                if (int(out.tile_flags.size()) <= gid) out.tile_flags.resize(size_t(gid) + 1, 0);
                out.tile_flags[size_t(gid)] |= f;
            }
        }
    }

    const JsonValue* layers = root.find("layers");
    if (!layers || !layers->is_arr()) return fail("map has no \"layers\" array");
    const size_t cells = size_t(out.width) * size_t(out.height);

    for (const JsonValue& L : layers->arr) {
        const std::string& lt = L.str_at("type");
        if (lt == "tilelayer") {
            const std::string& lname = L.str_at("name");
            const JsonValue* data = L.find("data");
            if (!data || !data->is_arr())
                return fail("tile layer '" + lname + "' has no \"data\" array "
                            "(only CSV-encoded maps are supported — set Tile Layer Format to CSV in Tiled)");
            if (data->arr.size() != cells)
                return fail("tile layer '" + lname + "' has " + std::to_string(data->arr.size()) +
                            " cells, expected width*height = " + std::to_string(cells));
            std::vector<uint16_t> idx; idx.reserve(cells);
            for (const JsonValue& g : data->arr) {
                const uint32_t gi = tiled_gid_index(g.as_num());
                idx.push_back(uint16_t(gi));                  // small tilesets fit uint16
            }
            out.layers.push_back(std::move(idx));
            out.layer_names.push_back(lname.empty()
                                      ? "layer" + std::to_string(out.layers.size() - 1) : lname);
            const JsonValue* px = L.find("parallaxx");
            const JsonValue* py = L.find("parallaxy");
            out.layer_parallax.emplace_back(px ? px->as_num(1.0) : 1.0,
                                            py ? py->as_num(1.0) : 1.0);
        } else if (lt == "objectgroup") {
            const JsonValue* objs = L.find("objects");
            if (objs && objs->is_arr()) {
                for (const JsonValue& o : objs->arr) {
                    TiledSpawn sp;
                    sp.name = o.str_at("name");
                    sp.type = o.str_at("type");
                    if (sp.type.empty()) sp.type = o.str_at("class");   // Tiled 1.9+ renamed type->class
                    sp.x = o.int_at("x"); sp.y = o.int_at("y");
                    sp.w = o.int_at("width"); sp.h = o.int_at("height");
                    if (const JsonValue* props = o.find("properties"); props && props->is_arr())
                        for (const JsonValue& pv : props->arr) {
                            TiledProp tp;
                            tp.name = pv.str_at("name");
                            if (tp.name.empty()) continue;
                            if (!pv.str_at("type").empty()) tp.type = pv.str_at("type");
                            tp.value = tiled_value_text(pv.find("value"));
                            sp.props.push_back(std::move(tp));
                        }
                    out.spawns.push_back(std::move(sp));
                }
            }
        }
    }
    if (out.layers.empty()) return fail("map has no tile layers");
    return true;
}

} // namespace phxtool
#endif // PHX_TOOLS_TILED_H
