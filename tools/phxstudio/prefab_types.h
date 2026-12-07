// Discover the prefab vocabulary offered by Studio's map editor. Host-only.
#ifndef PHX_TOOLS_PHXSTUDIO_PREFAB_TYPES_H
#define PHX_TOOLS_PHXSTUDIO_PREFAB_TYPES_H

#include "model.h"
#include "project.h"
#include "../phxentity/editor.h"

namespace phxstudio {

template <class CanRead, class Visit>
void visit_prefab_tables(const std::string& root, const std::vector<std::string>& files,
                         CanRead can_read, Visit visit) {
    for (const std::string& rel : files) {
        if (lower_ext(rel) != ".json" || rel.compare(0, 6, "build/") == 0) continue;
        const std::string abs = join_path(root, rel);
        if (!can_read(abs) || kind_for(rel, read_head(abs, 4096)) != FileKind::Table) continue;
        std::string text;
        if (!read_text(abs, text)) continue;
        phxtool::BinDoc table;
        if (!phxtool::BinDoc::load(text, table)) continue;
        // Only a string `type` column defines placeable prefabs, not other tables' `name`s.
        const size_t col = table.name_field();
        if (col < table.fields.size() && table.fields[col].name == "type" && visit(rel, table, col)) return;
    }
}

template <class CanRead>
std::vector<std::string> list_prefab_types(const FileTree& tree, const std::vector<std::string>& files,
                                          CanRead can_read) {
    std::vector<std::string> types;
    visit_prefab_tables(tree.root, files, can_read, [&](const std::string&, const phxtool::BinDoc& table, size_t) {
        for (std::string& name : table.name_column()) types.push_back(std::move(name));
        return false;
    });
    return types;
}

} // namespace phxstudio
#endif // PHX_TOOLS_PHXSTUDIO_PREFAB_TYPES_H
