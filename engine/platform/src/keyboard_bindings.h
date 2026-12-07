// Shared by SDL and the scripted null keyboard. Physical keys use USB HID keyboard
// usages (the numbering SDL_Scancode uses), not the layout-aware desktop event codes.
#ifndef PHX_PLATFORM_KEYBOARD_BINDINGS_H
#define PHX_PLATFORM_KEYBOARD_BINDINGS_H

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string_view>

namespace phx::desktop_detail {

// Canonical bit order from phx_input_raw (see phx/input/input.h).
enum Btn { B_UP, B_DOWN, B_LEFT, B_RIGHT, B_A, B_B, B_X, B_Y, B_L, B_R, B_START, B_SELECT, B_COUNT };
enum Key : uint8_t {
    LetterA = 4, Digit1 = 30, Digit0 = 39,
    Enter = 40, Escape, Backspace, Tab, Space, Minus, Equals, LeftBracket, RightBracket, Backslash,
    Semicolon = 51, Quote, Grave, Comma, Period, Slash, CapsLock,
    F1 = 58, F10 = 67, F11, F12, PrintScreen, ScrollLock, Pause, Insert, Home, PageUp, Delete,
    End, PageDown, Right, Left, Down, Up, NumLock, KeypadDivide, KeypadMultiply, KeypadMinus,
    KeypadPlus, KeypadEnter, Keypad1, Keypad0 = 98, KeypadPeriod,
    LeftCtrl = 224, LeftShift, LeftAlt, LeftGui, RightCtrl, RightShift, RightAlt, RightGui
};
constexpr unsigned kKeyCount = RightGui + 1;

inline char lower(char c) { return c >= 'A' && c <= 'Z' ? char(c + 'a' - 'A') : c; }

inline bool key_eq(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) if (lower(a[i]) != b[i]) return false;
    return true; // the built-in name is already lowercase
}

inline uint8_t key_code(std::string_view s) {
    if (s.size() == 1) {
        const char c = lower(s[0]);
        if (c >= 'a' && c <= 'z') return uint8_t(LetterA + c - 'a');
        if (c >= '1' && c <= '9') return uint8_t(Digit1 + c - '1');
        if (c == '0') return Digit0;
    }
    if (s.size() == 2 && lower(s[0]) == 'f' && s[1] >= '1' && s[1] <= '9')
        return uint8_t(F1 + s[1] - '1');
    if (s.size() == 2 && lower(s[0]) == 'k' && s[1] >= '0' && s[1] <= '9')
        return s[1] == '0' ? uint8_t(Keypad0) : uint8_t(Keypad1 + s[1] - '1');
    constexpr struct { std::string_view name; Key code; } named[] = {
        {"up", Up}, {"down", Down}, {"left", Left}, {"right", Right}, {"enter", Enter},
        {"escape", Escape}, {"tab", Tab}, {"space", Space}, {"backspace", Backspace},
        {"insert", Insert}, {"delete", Delete}, {"home", Home}, {"end", End},
        {"pageup", PageUp}, {"pagedown", PageDown}, {"printscreen", PrintScreen},
        {"scrolllock", ScrollLock}, {"capslock", CapsLock}, {"pause", Pause}, {"numlock", NumLock},
        {"f10", F10}, {"f11", F11}, {"f12", F12},
        {"leftshift", LeftShift}, {"rightshift", RightShift}, {"leftctrl", LeftCtrl}, {"rightctrl", RightCtrl},
        {"leftalt", LeftAlt}, {"rightalt", RightAlt}, {"leftgui", LeftGui}, {"rightgui", RightGui},
        {"minus", Minus}, {"equals", Equals}, {"leftbracket", LeftBracket}, {"rightbracket", RightBracket},
        {"backslash", Backslash}, {"semicolon", Semicolon}, {"quote", Quote}, {"grave", Grave},
        {"comma", Comma}, {"period", Period}, {"slash", Slash},
        {"kdivide", KeypadDivide}, {"kmultiply", KeypadMultiply}, {"kminus", KeypadMinus},
        {"kplus", KeypadPlus}, {"kenter", KeypadEnter}, {"kperiod", KeypadPeriod},
    };
    for (const auto& entry : named) if (key_eq(s, entry.name)) return entry.code;
    return 0;
}

class KeyboardBindings {
    static constexpr unsigned kAliases = 4;
    uint8_t keys_[B_COUNT][kAliases] = {
        {Up, LetterA + 'w' - 'a'}, {Down, LetterA + 's' - 'a'}, {Left, LetterA}, {Right, LetterA + 'd' - 'a'},
        {LetterA + 'z' - 'a', Space}, {LetterA + 'x' - 'a'}, {LetterA + 'c' - 'a'}, {LetterA + 'v' - 'a'},
        {LetterA + 'q' - 'a'}, {LetterA + 'e' - 'a'}, {Enter}, {RightShift, Tab},
    };

    static std::string_view trim(std::string_view s) {
        const auto first = s.find_first_not_of(" \t\r\n");
        return first == s.npos ? std::string_view{} : s.substr(first, s.find_last_not_of(" \t\r\n") - first + 1);
    }

    bool read_line(std::string_view s) {
        constexpr std::string_view names[B_COUNT] = {"up", "down", "left", "right", "a", "b", "x", "y", "l", "r", "start", "select"};
        s = trim(s.substr(0, s.find('#')));
        if (s.empty()) return true;
        const auto sep = s.find('=');
        if (sep == s.npos) return false;
        const auto name = trim(s.substr(0, sep));
        unsigned b = 0;
        while (b < B_COUNT && !key_eq(name, names[b])) ++b;
        if (b == B_COUNT) return false;
        auto& aliases = keys_[b];
        for (auto& key : aliases) key = 0;
        s = trim(s.substr(sep + 1));
        for (unsigned i = 0; !s.empty(); ++i) {
            const auto comma = s.find(',');
            const auto key = key_code(trim(s.substr(0, comma)));
            if (!key || i == kAliases) return false;
            aliases[i] = key;
            if (comma == s.npos) break;
            s = trim(s.substr(comma + 1));
            if (s.empty()) return false;
        }
        return true;
    }

public:
    // All changes are validated before they replace the live table.
    bool load(const char* path) {
        KeyboardBindings next;
        if (path && *path) {
            FILE* f = std::fopen(path, "r");
            if (!f) return false;
            bool ok = true;
            char line[128];
            while (std::fgets(line, sizeof(line), f)) {
                const std::string_view s(line);
                if ((s.size() == sizeof(line) - 1 && s.back() != '\n') || !next.read_line(s)) { ok = false; break; }
            }
            ok = ok && !std::ferror(f);
            std::fclose(f);
            if (!ok) return false;
        }
        *this = next;
        return true;
    }

    void boot() {
        *this = KeyboardBindings{};
        if (const char* path = std::getenv("PHX_KEY_BINDINGS"); path && *path && !load(path))
            std::fprintf(stderr, "[phx.desktop] cannot load keyboard bindings '%s'; using defaults\n", path);
    }

    uint32_t buttons(const uint8_t* held) const {
        uint32_t b = 0;
        for (unsigned i = 0; i < B_COUNT; ++i) {
            for (const auto key : keys_[i]) {
                if (!key) break;
                if (held[key]) { b |= 1u << i; break; }
            }
        }
        return b;
    }
};

} // namespace phx::desktop_detail
#endif // PHX_PLATFORM_KEYBOARD_BINDINGS_H
