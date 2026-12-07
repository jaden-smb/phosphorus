// Host-only author asset operations and a fresh, schema-aware reference scan for Explorer.
#ifndef PHX_TOOLS_PHXSTUDIO_ASSET_FILES_H
#define PHX_TOOLS_PHXSTUDIO_ASSET_FILES_H

#include "projectdoc.h"
#include "builders.h"
#include "phx/ecs/reflect.h"

#include <functional>
#include <limits>
#include <map>
#include <set>
#include <tuple>

namespace phxstudio {

using AssetAccess = std::function<Access(const std::string&)>;

enum class AssetKind { Unknown, Texture, Sprite, Map, Table, Sound, Dialogue, Font, Conversation, Prefab, Screen };

inline const char* asset_name_kind(AssetKind kind) {
    switch (kind) {
    case AssetKind::Texture: return "texture";
    case AssetKind::Sprite: return "sprite or texture";
    case AssetKind::Map: return "map";
    case AssetKind::Sound: return "sound";
    case AssetKind::Conversation: return "conversation";
    case AssetKind::Prefab: return "prefab";
    case AssetKind::Screen: return "flow screen";
    default: return "asset";
    }
}

inline bool asset_extension(const std::string& ext) {
    for (const char* e : {".png", ".ppm", ".sprdef", ".tmj", ".tmcsv", ".json", ".wav", ".sfx", ".song", ".dlg", ".font", ".fnt"})
        if (ext == e) return true;
    return false;
}

inline AssetKind author_asset_kind(const std::string& ext, const phxtool::JsonValue& json) {
    if (ext == ".png" || ext == ".ppm") return AssetKind::Texture;
    if (ext == ".sprdef") return AssetKind::Sprite;
    if (ext == ".tmj" || ext == ".tmcsv") return AssetKind::Map;
    if (ext == ".wav" || ext == ".sfx" || ext == ".song") return AssetKind::Sound;
    if (ext == ".dlg") return AssetKind::Dialogue;
    if (ext == ".font" || ext == ".fnt") return AssetKind::Font;
    if (ext == ".json") {
        if (json.find("struct") || json.find("fields") || json.find("records")) return AssetKind::Table;
        if (json.find("animations") || json.find("image")) return AssetKind::Sprite;
    }
    return AssetKind::Unknown;
}

inline bool read_asset_json(const std::string& path, phxtool::JsonValue& json) {
    std::vector<uint8_t> bytes;
    return phxtool::read_file(path, bytes) &&
           phxtool::JsonParser::parse(std::string(bytes.begin(), bytes.end()), json) && json.is_obj();
}

struct AssetUse {
    std::string file, field;
    bool operator==(const AssetUse& o) const { return file == o.file && field == o.field; }
    bool operator<(const AssetUse& o) const { return std::tie(file, field) < std::tie(o.file, o.field); }
};

struct AssetProblem {
    AssetUse from;
    std::string message;
    bool error;
};

class AssetIndex {
public:
    // Names are typed (a sprite and a map can share a stem). Keep every candidate: the
    // workspace can contain multiple bundles, so no single bundle determines resolution here.
    using Key = std::pair<AssetKind, std::string>;
    std::map<Key, std::vector<std::string>> files;
    std::map<std::string, std::vector<AssetUse>> users; // root-relative target file -> users
    std::vector<AssetProblem> problems;                // errors first, then by file and field
    std::string scan_error;

    static AssetIndex scan(const std::string& root, const AssetAccess& access) {
        return scan_roots(root, access, nullptr);
    }

    // Generic builds bake only declared asset roots. In particular, staged imports and old build
    // outputs cannot resolve a missing baked name. Custom recipes have no authoritative roots.
    static AssetIndex scan_project(const ProjectDoc& project, const AssetAccess& access) {
        return scan_roots(project.dir, access, project.build == "generic" ? &project.assets : nullptr);
    }

    std::vector<AssetUse> used_by(const std::string& file) const {
        const auto it = users.find(file);
        return it == users.end() ? std::vector<AssetUse>{} : it->second;
    }

private:
    enum class Missing { Ignore, Warning, Error };
    struct NamedUse { Key to; AssetUse from; Missing missing; };

    static AssetIndex scan_roots(const std::string& root, const AssetAccess& access,
                                 const std::vector<std::string>* roots) {
        AssetIndex index;
        auto scan_failure = [&](const std::string& file, const std::string& message) {
            if (index.scan_error.empty()) index.scan_error = message + ": " + file;
            index.problems.push_back({{file, {}}, message, roots != nullptr});
        };
        FileTree tree;
        std::vector<std::string> source_files;
        tree.can_read = [&](const std::string& p) { return access(p) != Access::None; };
        auto collect = [&](const std::string& folder) {
            const std::string abs = join_path(root, folder);
            if (access(abs) == Access::None) {
                scan_failure(ProjectDoc::kFile, "Cannot access asset folder '" + folder + "'");
                return;
            }
            tree.root = canon_path(abs);
            if (!path_within(tree.root, root)) {
                scan_failure(ProjectDoc::kFile, "Asset folder is outside the project: '" + folder + "'");
                return;
            }
            const auto relative = tree.root == root ? "" : pfs::path(tree.root).lexically_relative(root).generic_string();
            std::error_code ec;
            for (const auto& file : tree.scan_files(std::numeric_limits<size_t>::max(), &ec))
                source_files.push_back(join_path(relative, file));
            if (ec) scan_failure(ProjectDoc::kFile, "Cannot scan asset folder '" + folder + "': " + ec.message());
        };
        if (roots) for (const auto& folder : *roots) collect(folder);
        else collect("");
        std::sort(source_files.begin(), source_files.end());
        source_files.erase(std::unique(source_files.begin(), source_files.end()), source_files.end());
        tree.root = root;
        std::map<std::string, std::set<std::string>> screens;
        std::vector<NamedUse> named;
        std::map<std::string, std::vector<AssetUse>> path_users;
        std::map<std::string, std::string> canon_files;
        for (const auto& file : source_files) {
            const std::string ext = lower_ext(file);
            if (!asset_extension(ext)) continue;
            const std::string abs = tree.abs(file);
            if (access(abs) == Access::None) continue;
            std::error_code ec;
            if (!pfs::is_regular_file(pfs::symlink_status(abs, ec))) continue;
            phxtool::JsonValue json;
            if ((ext == ".json" || ext == ".tmj" || ext == ".font") && !read_asset_json(abs, json)) {
                scan_failure(file, "Cannot read author JSON");
                continue;
            }
            const AssetKind kind = author_asset_kind(ext, json);
            if (kind == AssetKind::Unknown) continue;
            index.files[{kind, stem_of(file)}].push_back(file);
            canon_files.emplace(canon_path(abs), file);
            auto name = [&](AssetKind target, const std::string& id, std::string field, Missing missing = Missing::Error) {
                if (!id.empty()) named.push_back({{target, id}, {file, std::move(field)}, missing});
            };
            auto path = [&](const std::string& p, const char* field, bool sheet = false) {
                if (p.empty()) return;
                const std::string full = tree.abs(p);
                if (access(full) != Access::None) {
                    const std::string canonical = canon_path(full);
                    path_users[canonical].push_back({file, field});
                    // Sprite/font converters include their PNG even outside the declared asset roots.
                    if (sheet && roots && path_within(canonical, root) && lower_ext(p) == ".png" &&
                        pfs::is_regular_file(canonical, ec)) {
                        const std::string relative = pfs::path(canonical).lexically_relative(root).generic_string();
                        index.files[{AssetKind::Texture, stem_of(p)}].push_back(relative);
                        canon_files.emplace(canonical, relative);
                    }
                }
            };
            auto property = [&](const std::string& key, const std::string& value, const std::string& label) {
                if (key != "sprite" && value == phx::kReflectedHashNone) return;
                if (key == "sprite") name(AssetKind::Sprite, value, label);
                else if (key == "Talk_conversation") name(AssetKind::Conversation, value, label);
                else if (key == "Exit_target") name(AssetKind::Screen, value, label);
                else if (key == "PlatformerController_jump_sound" || key == "Pickup_sound" ||
                         key == "Hazard_sound" || key == "Checkpoint_sound") name(AssetKind::Sound, value, label);
            };
            bool ok = true;
            switch (kind) {
            case AssetKind::Sprite: {
                phxtool::SprDef def;
                if (ext == ".sprdef") { ok = phxtool::load_sprdef(abs, def); path(def.sheet, "sheet", true); }
                else path(phxtool::font_image_path(abs, json.str_at("image")), "image", true);
                break;
            }
            case AssetKind::Font:
                if (ext == ".font") path(phxtool::font_image_path(abs, json.str_at("image")), "image", true);
                else {
                    std::vector<uint8_t> bytes;
                    phxtool::BmFont font;
                    ok = phxtool::read_file(abs, bytes) &&
                         phxtool::load_bmfont(std::string(bytes.begin(), bytes.end()), abs, font);
                    path(phxtool::font_image_path(abs, font.page), "page file", true);
                }
                break;
            case AssetKind::Dialogue: {
                std::vector<uint8_t> bytes;
                phxtool::DlgDoc doc;
                ok = phxtool::read_file(abs, bytes) &&
                     phxtool::dlg_from_json(std::string(bytes.begin(), bytes.end()), doc);
                if (!ok) break;
                for (const auto& c : doc.convs)
                    if (!c.name.empty()) index.files[{AssetKind::Conversation, c.name}].push_back(file);
                for (const auto& s : doc.speakers)
                    name(AssetKind::Texture, s.portrait, "portrait (" + s.name + ")");
                for (auto& p : phxtool::dlg_validate(doc))
                    index.problems.push_back({{file, {}}, std::move(p.what), p.error});
                break;
            }
            case AssetKind::Table:
                if (const auto* rows = json.find("records")) {
                    auto is_flow_row = [](const auto& row) {
                        const auto& kind = row.str_at("kind");
                        return !row.str_at("name").empty() && (kind == "title" || kind == "level" || kind == "end" || kind == "talk");
                    };
                    const bool flow = std::any_of(rows->arr.begin(), rows->arr.end(), is_flow_row);
                    if (flow) {
                        auto& local = screens[file];
                        for (const auto& row : rows->arr)
                            if (!row.str_at("name").empty()) local.insert(row.str_at("name"));
                        for (const auto& row : rows->arr) {
                            const auto& next = row.str_at("next");
                            const auto& screen = row.str_at("name");
                            if (!screen.empty() && !next.empty() && !local.count(next))
                                index.problems.push_back({{file, "next (" + screen + ")"}, "Unknown flow screen '" + next + "'", true});
                        }
                    }
                    for (const auto& row : rows->arr) {
                        const std::string& type = row.str_at("type");
                        if (!type.empty()) index.files[{AssetKind::Prefab, type}].push_back(file);
                        const auto& screen = row.str_at("name");
                        const auto& flow_kind = row.str_at("kind");
                        if (is_flow_row(row)) {
                            name(AssetKind::Sound, row.str_at("music"), "music (" + screen + ")");
                            if (flow_kind == "level") {
                                const auto& map = row.str_at("map");
                                name(AssetKind::Map, map.empty() ? "level" : map, "map (" + screen + ")");
                                name(AssetKind::Table, "prefabs", "default prefab table (" + screen + ")", Missing::Ignore);
                            } else if (flow_kind == "talk") {
                                const auto& conv = row.str_at("dialogue");
                                name(AssetKind::Conversation, conv.empty() ? screen : conv, "dialogue (" + screen + ")");
                                name(AssetKind::Dialogue, "dialogue", "default dialogue asset (" + screen + ")", Missing::Ignore);
                            }
                        }
                        for (const auto& kv : row.members)
                            property(kv.first, kv.second.as_str(), type.empty() ? kv.first : kv.first + " (" + type + ")");
                    }
                }
                break;
            case AssetKind::Map:
                if (ext == ".tmcsv") {
                    std::vector<uint16_t> tiles;
                    uint16_t w, h; int tw, th;
                    std::string tileset;
                    ok = phxtool::load_tmcsv(abs, tiles, w, h, tileset, tw, th);
                    name(AssetKind::Texture, tileset, "tileset");
                    break;
                }
                if (const auto* sets = json.find("tilesets"); sets && !sets->arr.empty()) {
                    const auto& set = sets->arr.front();
                    const auto& image = set.str_at("image");
                    const auto& source = set.str_at("source");
                    const auto& id = set.str_at("name");
                    name(AssetKind::Texture, stem_of(!id.empty() ? id : !image.empty() ? image : source), "tileset name");
                    if (!image.empty()) path(join_path(dir_name(abs), image), "tileset image");
                }
                if (const auto* layers = json.find("layers")) for (const auto& layer : layers->arr) {
                    const auto* objects = layer.find("objects");
                    if (layer.str_at("type") != "objectgroup" || !objects) continue;
                    for (const auto& o : objects->arr) {
                        const auto& type = o.str_at("type");
                        const std::string label = "spawn #" + std::to_string(o.int_at("id"));
                        name(AssetKind::Prefab, type.empty() ? o.str_at("class") : type, label + " prefab", Missing::Warning);
                        if (const auto* props = o.find("properties")) for (const auto& p : props->arr) {
                            const auto& key = p.str_at("name");
                            property(key, p.str_at("value"), label + " " + key);
                        }
                    }
                }
                break;
            default: break;
            }
            if (!ok) scan_failure(file, "Cannot read author asset");
        }
        for (const auto& use : named) {
            if (use.to.first == AssetKind::Screen) {
                bool has_flow = false, found = false;
                for (const auto& table : screens) if (stem_of(table.first) == "flow") {
                    has_flow = true;
                    if (table.second.count(use.to.second)) { found = true; break; }
                }
                if (has_flow && !found)
                    index.problems.push_back({use.from, "Unknown flow screen '" + use.to.second + "'", true});
                continue;
            }
            auto add = [&](const Key& key) {
                const auto it = index.files.find(key);
                if (it == index.files.end()) return false;
                for (const auto& target : it->second) index.users[target].push_back(use.from);
                return true;
            };
            bool found = add(use.to);
            // A Level sprite field can also resolve to a bare texture. Keep it even when a
            // same-name sprite exists: they need not be mounted in the same bundle.
            if (use.to.first == AssetKind::Sprite) found = add({AssetKind::Texture, use.to.second}) || found;
            if (!found && use.missing != Missing::Ignore)
                index.problems.push_back({use.from, std::string("Unknown ") + asset_name_kind(use.to.first) +
                                           " '" + use.to.second + "'", use.missing == Missing::Error});
        }
        for (auto& entry : path_users) {
            const auto it = canon_files.find(entry.first);
            if (it == canon_files.end()) continue;
            auto& uses = index.users[it->second];
            uses.insert(uses.end(), entry.second.begin(), entry.second.end());
        }
        for (auto& entry : index.users) {
            auto& uses = entry.second;
            std::sort(uses.begin(), uses.end());
            uses.erase(std::unique(uses.begin(), uses.end()), uses.end());
        }
        std::sort(index.problems.begin(), index.problems.end(), [](const AssetProblem& a, const AssetProblem& b) {
            if (a.error != b.error) return a.error;
            return std::tie(a.from, a.message) < std::tie(b.from, b.message);
        });
        index.problems.erase(std::unique(index.problems.begin(), index.problems.end(), [](const auto& a, const auto& b) {
            return a.error == b.error && a.from == b.from && a.message == b.message;
        }), index.problems.end());
        return index;
    }

};

enum class AssetAction { Import, Rename, Delete };

// All operations affect one author file. They never follow a source symlink, overwrite a
// destination, or grant Import any access the project's normal file policy wouldn't allow.
inline std::string change_asset(const AssetAccess& access, AssetAction action, const std::string& source,
                                const std::string& destination = {}) {
    const bool copy = action == AssetAction::Import;
    const bool remove = action == AssetAction::Delete;
    const Access source_access = access(source);
    if (source_access == Access::None || (!copy && source_access != Access::Write))
        return "Source is outside the writable project";
    if (!remove && access(destination) != Access::Write) return "Destination is outside the writable project";
    if (!remove && access(dir_name(destination)) != Access::Write) return "Destination folder is outside the writable project";
    std::error_code ec;
    if (!pfs::is_regular_file(pfs::symlink_status(source, ec))) return "Source must be a regular file (not a symlink)";
    const std::string ext = lower_ext(source);
    phxtool::JsonValue json;
    if (ext == ".json" && !read_asset_json(source, json)) return "Cannot read asset JSON";
    if (author_asset_kind(ext, json) == AssetKind::Unknown) return "Source is not a supported author asset";
    if (remove) {
        if (!pfs::remove(source, ec) && !ec) return "Source no longer exists";
    } else {
        if (lower_ext(destination) != ext) return "Keep the original file extension";
        const auto status = pfs::symlink_status(destination, ec);
        if (ec && ec != std::errc::no_such_file_or_directory) return "Cannot inspect destination: " + ec.message();
        if (pfs::exists(status)) return "Destination already exists";
        if (copy) pfs::copy_file(source, destination, pfs::copy_options::none, ec);
        else pfs::rename(source, destination, ec);
    }
    return ec ? ec.message() : std::string{};
}

} // namespace phxstudio
#endif
