// Host-only writer for Studio author files. Replace only after stdio has flushed successfully.
#ifndef PHX_TOOLS_AUTHOR_SAVE_H
#define PHX_TOOLS_AUTHOR_SAVE_H

#include <cerrno>
#include <cstdio>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>

namespace phxtool {

inline bool save_author_file(const std::string& path, const void* data, size_t size, std::string* err = nullptr) {
    namespace fs = std::filesystem;
    const auto fail = [&](const char* action, const std::error_code& ec) {
        if (err) *err = std::string(action) + " " + path + ": " + ec.message();
        return false;
    };
    std::error_code ec;
    const fs::path dest = fs::weakly_canonical(path, ec);
    if (ec) return fail("cannot resolve", ec);
    const auto status = fs::status(dest, ec);
    if (ec && ec != std::errc::no_such_file_or_directory) return fail("cannot inspect", ec);
    const bool replacing = fs::exists(status);
    if (replacing && !fs::is_regular_file(status))
        return fail("cannot replace", std::make_error_code(std::errc::invalid_argument));
    constexpr auto write_bits = fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write;
    if (replacing && (status.permissions() & write_bits) == fs::perms::none)
        return fail("cannot replace", std::make_error_code(std::errc::permission_denied));

    // Exclusive directory creation keeps simultaneous saves and stale staging files separate.
    // Stay on the destination filesystem so rename is an atomic replacement.
    fs::path stage;
    for (unsigned slot = 0;; ++slot) {
        stage = dest.parent_path() / (".phx-save-" + std::to_string(slot));
        if (fs::create_directory(stage, ec)) break;
        if (ec && ec != std::errc::file_exists) return fail("cannot stage save for", ec);
    }
    struct Cleanup {
        fs::path dir;
        fs::path file;
        ~Cleanup() {
            std::error_code ignored;
            fs::remove(file, ignored);
            fs::remove(dir, ignored);
        }
    } staged{ stage, stage / "data" };

    FILE* f = std::fopen(staged.file.string().c_str(), "wb");
    if (!f) return fail("cannot stage save for", { errno, std::generic_category() });
    const bool wrote = std::fwrite(data, 1, size, f) == size;
    const int write_error = errno;
    const bool closed = std::fclose(f) == 0;  // also flushes buffered output
    if (!wrote) return fail("cannot write", { write_error, std::generic_category() });
    if (!closed) return fail("cannot finish writing", { errno, std::generic_category() });
    if (replacing) {
        fs::permissions(staged.file, status.permissions(), ec);
        if (ec) return fail("cannot preserve permissions for", ec);
    }
    fs::rename(staged.file, dest, ec);
    if (ec) return fail("cannot replace", ec);
    return true;
}

inline bool save_author_text(const std::string& path, std::string_view text, std::string* err = nullptr) {
    return save_author_file(path, text.data(), text.size(), err);
}

} // namespace phxtool
#endif // PHX_TOOLS_AUTHOR_SAVE_H
