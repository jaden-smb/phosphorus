// Column-aware choices for an author flow table, including asset stems and dialogue names.
#ifndef PHX_TOOLS_PHXSTUDIO_FLOW_CHOICES_H
#define PHX_TOOLS_PHXSTUDIO_FLOW_CHOICES_H

#include "projectdoc.h"
#include "../phxentity/editor.h"

#include <fstream>
#include <functional>
#include <iterator>

namespace phxstudio {

enum class FlowChoice { None, Kind, Map, Next, Music, Dialogue };

inline size_t flow_string_field(const phxtool::BinDoc& doc, const char* name) {
    for (size_t i = 0; i < doc.fields.size(); ++i)
        if (doc.fields[i].name == name && doc.field_is_str(i)) return i;
    return doc.fields.size();
}

inline bool is_flow_table(const phxtool::BinDoc& doc, const std::string& path) {
    const size_t n = doc.fields.size();
    if (flow_string_field(doc, "name") == n || flow_string_field(doc, "kind") == n) return false;
    if (stem_of(path) == "flow") return true;
    for (const char* key : {"map", "next", "music", "dialogue"})
        if (flow_string_field(doc, key) != n) return true;
    return false;
}

inline FlowChoice flow_choice_column(const phxtool::BinDoc& doc, size_t col) {
    if (!doc.field_is_str(col)) return FlowChoice::None;
    const auto& name = doc.fields[col].name;
    if (name == "kind") return FlowChoice::Kind;
    if (name == "map") return FlowChoice::Map;
    if (name == "next") return FlowChoice::Next;
    if (name == "music") return FlowChoice::Music;
    if (name == "dialogue") return FlowChoice::Dialogue;
    return FlowChoice::None;
}

inline std::vector<std::string> flow_asset_names(FlowChoice choice, const std::string& root,
    const std::vector<std::string>& files, const std::function<Access(const std::string&)>& access) {
    ProjectDoc project;
    const bool generic = access(join_path(root, ProjectDoc::kFile)) != Access::None &&
                         ProjectDoc::load(root, project) && project.build == "generic";
    std::vector<std::string> roots;
    if (generic) for (const auto& folder : project.assets) {
        const auto abs = join_path(root, folder);
        if (access(abs) != Access::None) roots.push_back(canon_path(abs));
    }
    std::vector<std::string> names;
    for (const auto& file : files) {
        const auto ext = lower_ext(file);
        const bool match = choice == FlowChoice::Map ? ext == ".tmj" || ext == ".tmcsv"
                         : choice == FlowChoice::Music ? ext == ".wav" || ext == ".sfx" || ext == ".song"
                         : choice == FlowChoice::Dialogue && ext == ".dlg";
        if (!match) continue;
        const auto abs = join_path(root, file);
        if (access(abs) == Access::None) continue;
        if (generic) {
            const auto path = canon_path(abs);
            if (std::none_of(roots.begin(), roots.end(), [&](const auto& r) { return path_within(path, r); })) continue;
        }
        if (choice != FlowChoice::Dialogue) { names.push_back(stem_of(file)); continue; }
        std::ifstream input(abs, std::ios::binary);
        if (!input) continue;
        phxtool::DlgDoc dialogue;
        const std::string text{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
        if (phxtool::dlg_from_json(text, dialogue))
            for (const auto& c : dialogue.convs) names.push_back(c.name);
    }
    return names;
}

inline std::vector<std::string> flow_choices(const phxtool::BinDoc& doc, size_t col,
                                              const std::vector<std::string>& assets = {}) {
    const FlowChoice choice = flow_choice_column(doc, col);
    if (choice == FlowChoice::None) return {};
    const size_t capacity = phxtool::BinDoc::str_capacity(doc.fields[col].type);
    std::vector<std::string> values;
    auto add = [&](const std::string& name) {
        if (!name.empty() && name.size() <= capacity) values.push_back(name);
    };
    if (choice == FlowChoice::Kind) {
        for (const char* kind : {"title", "level", "talk", "end"}) add(kind);
        return values;
    }
    values.emplace_back(); // blank keeps GameFlow's default for this column
    if (choice == FlowChoice::Next) {
        const size_t name = flow_string_field(doc, "name");
        for (size_t row = 0; row < doc.records.size(); ++row) add(doc.str_cell(row, name));
    } else {
        for (const auto& name : assets) add(name);
    }
    std::sort(values.begin(), values.end());
    values.erase(std::unique(values.begin(), values.end()), values.end());
    return values;
}

} // namespace phxstudio
#endif
