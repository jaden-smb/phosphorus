// New Project location selection. Browsing reads directory names only; only Create writes.
#ifndef PHX_TOOLS_PHXSTUDIO_NEW_PROJECT_H
#define PHX_TOOLS_PHXSTUDIO_NEW_PROJECT_H

#include "projectdoc.h"

#include <algorithm>
#include <cstdlib>
#include <initializer_list>
#include <utility>

namespace phxstudio {

inline std::string default_project_parent(const std::string& root,
                                          std::initializer_list<pfs::path> homes,
                                          const pfs::path& fallback) {
    auto location = [&](const pfs::path& base) -> std::string {
        if (!base.is_absolute()) return {};
        std::error_code ec;
        const pfs::path candidate = pfs::weakly_canonical(base / "Phosphorus", ec);
        if (ec) return {};
        const std::string path = candidate.generic_string();
        if (path_within(path, root)) return {};
        // Documents and Phosphorus can be absent, but an existing path must be a directory.
        for (pfs::path part = candidate;; part = part.parent_path()) {
            if (pfs::exists(part, ec)) return pfs::is_directory(part, ec) ? path : std::string{};
            if (ec || part == part.root_path()) return {};
        }
    };
    for (const auto& home : homes) {
        std::error_code ec;
        if (!home.is_absolute() || !pfs::is_directory(home, ec)) continue;
        if (auto path = location(home / "Documents"); !path.empty()) return path;
        if (auto path = location(home); !path.empty()) return path;
    }
    return location(fallback);
}

inline std::string default_project_parent(const std::string& root) {
    auto env = [](const char* name) -> std::string {
        const char* value = std::getenv(name);
        return value ? value : "";
    };
    std::string location;
#if defined(_WIN32)
    location = default_project_parent(root, {env("USERPROFILE"), env("HOMEDRIVE") + env("HOMEPATH"), env("HOME")},
                                      env("LOCALAPPDATA"));
#else
    location = default_project_parent(root, {env("HOME")}, env("XDG_DATA_HOME"));
#endif
    if (!location.empty()) return location;
    std::error_code ec;
    return default_project_parent(root, {}, pfs::temp_directory_path(ec));
}

// Typed relative locations keep their checkout-relative meaning. Don't silently treat an empty
// location as the checkout or resolve a Windows drive-relative path against an arbitrary CWD.
inline pfs::path new_project_parent_path(const std::string& root, const std::string& location) {
    if (location.empty()) return {};
    const pfs::path path(location);
    return path.has_root_name() ? path : pfs::path(root) / path;
}

inline std::string new_project_destination(const AccessPolicy& policy, const std::string& location,
                                           const std::string& slug, std::string& error) {
    const auto parent = new_project_parent_path(policy.engine_root, location);
    if (!parent.is_absolute()) {
        error = "Choose a parent folder or type its path";
        return {};
    }
    std::error_code ec;
    // Check and use the same path so missing segments followed by '..' aren't created on disk.
    const auto destination = pfs::weakly_canonical(parent / slug, ec);
    if (ec) {
        error = "Cannot resolve the project location: " + ec.message();
        return {};
    }
    std::string dir = destination.generic_string();
    error = policy.project_dir_problem(dir);
    if (!error.empty()) return {};
    return dir;
}

class ProjectFolderPicker {
public:
    const std::string& folder() const { return folder_; }
    const std::vector<std::string>& children() const { return children_; }
    const std::string& error() const { return error_; }
    bool can_go_up() const { return !parent_.empty(); }

    bool start(pfs::path path) {
        if (path.is_absolute()) {
            // The proposed location might not exist yet. Start browsing at its nearest ancestor.
            std::error_code ec;
            auto normalized = pfs::weakly_canonical(path, ec);
            if (!ec) path = std::move(normalized);
            for (;;) {
                if (pfs::is_directory(path, ec)) return browse(path);
                auto up = path.parent_path();
                if (up.empty() || up == path) break;
                path = std::move(up);
            }
        }
        error_ = "No folder found for this location";
        return false;
    }

    bool up() { return can_go_up() && browse(parent_); }
    bool enter(size_t child) { return child < children_.size() && browse(pfs::path(folder_) / children_[child]); }

private:
    bool browse(const pfs::path& path) {
        std::error_code ec;
        const pfs::path folder = pfs::canonical(path, ec);
        std::vector<std::string> children;
        if (!ec) {
            for (pfs::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec)) {
                std::error_code entry_error;
                if (it->is_directory(entry_error)) children.push_back(it->path().filename().string());
            }
        }
        if (ec) {
            error_ = "Cannot browse " + path.generic_string() + ": " + ec.message();
            return false;
        }
        std::sort(children.begin(), children.end());
        children_ = std::move(children);
        folder_ = folder.generic_string();
        parent_ = folder == folder.root_path() ? pfs::path{} : folder.parent_path();
        error_.clear();
        return true;
    }

    std::string folder_, error_;
    pfs::path parent_;
    std::vector<std::string> children_;
};

} // namespace phxstudio
#endif // PHX_TOOLS_PHXSTUDIO_NEW_PROJECT_H
