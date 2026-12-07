// tests/suites/editors_test.cpp — the EDITORS suite: everything behind Phosphorus Studio and the
// standalone editors that can be proven without a window.
//
//   - the desktop seam extension over the null backend's scripted queue (phx/platform/desktop.h)
//   - the tool widget kit's logic, headless (twk.h: buttons, text fields, number fields,
//     dropdowns, menus, modal blocking, LineEdit)
//   - the code editor's document (textdoc.h) and lexers (syntax.h)
//   - the PNG writer round-tripped through the pipeline's own decoder (png_write.h / png.h)
//   - the sprite/pixel documents (pixeldoc.h), with every saved sprite def re-read by the BAKE's
//     loaders (builders.h) so "what the editor saves, phxsprite accepts" is a gate
//   - the new map/table model operations (tools/phxtmap/editor.h, tools/phxentity/editor.h),
//     again re-read by the bake (tiled_load, build_bin)
//   - the workspace helpers (project.h: kinds, tree, fuzzy match, compiler diagnostics) and the
//     zoom/pan canvas math (host.h)
//
// Self-registering PHX_TEST cases (tests/phx_test.h) with this binary's own runner. Fixtures go to
// literal build/ like the pipeline suite's.
#include "phx_test.h"

#include "phx/platform/desktop.h"
#include "phx/runtime/app.h"
#include "phx/platform/gfx_soft.h"
#include "phx/render/renderer.h"
#include "phx/input/input.h"
#include "phx/runtime/behaviours.h"
#include "phx/runtime/main.h"
#include "twk.h"
#include "ttf_text.h"                               // the Studio's TrueType text (tools/common)
#include "builders.h"                               // the bake's loaders (sprite defs, bin tables)
#include "tiled.h"
#include "png.h"
#include "png_write.h"
#include "editor.h"                                 // TmapDoc (tools/phxtmap on the include path)
#include "../../tools/phxentity/editor.h"           // BinDoc
#include "../../tools/phxstudio/flow_choices.h"
#include "../../tools/phxstudio/textdoc.h"
#include "../../tools/phxstudio/syntax.h"
#include "../../tools/phxstudio/pixeldoc.h"
#include "../../tools/phxstudio/spritecollider.h"
#include "../../tools/phxstudio/project.h"
#include "../../tools/phxstudio/host.h"
#include "../../tools/phxstudio/prefab_types.h"
#include "../../tools/phxstudio/projectdoc.h"
#include "../../tools/phxstudio/new_project.h"
#include "../../tools/phxstudio/asset_files.h"
#include "../../tools/phxstudio/components.h"
#include "../../tools/phxstudio/component_inspector.h"
#include "../../tools/phxstudio/spawnart.h"
#include "../../tools/phxstudio/settings.h"
#include "../../tools/phxstudio/budget.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <random>
#include <string>
#include <vector>
#if !defined(_WIN32)
#include <csignal>
#include <sys/resource.h>
#endif

extern "C" void phx_null_desktop_push(const phx_desktop_event* e);
extern "C" void phx_null_desktop_set_mouse(int x, int y, uint32_t buttons, uint16_t mods);
extern "C" int phx_null_desktop_set_key(const char* name, int down);
extern "C" void phx_null_set_buttons(uint32_t mask);
extern "C" const uint32_t* phx_null_overlay_peek(int* w, int* h);

using namespace phxstudio;

struct EditorTuning {
    phx::scalar strength = phx::s_from_q16(98304);
    bool enabled = true;
    int16_t delay = 6;
    phx::NameHash target = phx::fnv1a("home");
    phx::NameHash optional = 0;
    uint32_t mask = UINT32_MAX;
};
PHX_COMPONENT(EditorTuning, PHX_FIELD(EditorTuning, strength), PHX_FIELD(EditorTuning, enabled),
              PHX_FIELD(EditorTuning, delay), PHX_FIELD_HASH(EditorTuning, target),
              PHX_FIELD_HASH(EditorTuning, optional), PHX_FIELD(EditorTuning, mask));

namespace {

phx_desktop_event ev(uint8_t kind) { phx_desktop_event e{}; e.kind = kind; return e; }

void drain_desktop() { phx_desktop_event e; while (phx_desktop_poll(&e)) {} }

bool write_file(const std::string& p, const std::string& s) {
    FILE* f = std::fopen(p.c_str(), "wb");
    if (!f) return false;
    std::fwrite(s.data(), 1, s.size(), f);
    std::fclose(f);
    return true;
}

// One headless GUI frame: begin (no renderer), run `body`, end.
template <class F> void frame(twk::Gui& g, twk::Input& in, F body) {
    g.begin(nullptr, nullptr, in, 640, 360);
    body();
    g.end();
    in.reset_frame();
}

} // namespace

// =============================================================================================
// desktop seam (null backend = scripted queue)
// =============================================================================================
PHX_TEST(desktop_keyboard_reads_boot_bindings_and_remaps_held_keys) {
    namespace fs = std::filesystem;
    const auto dir = fs::temp_directory_path() / ("phx-keys-" + std::to_string(std::random_device{}()));
    std::error_code ec;
    const bool made = fs::create_directory(dir, ec);
    CHECK(made);
    if (!made) return;
    const std::string valid = (dir / "keys.cfg").string(), invalid = (dir / "invalid.cfg").string();
    CHECK(write_file(valid, "a = J, k # jump aliases\r\nSelect =\r\n"));
    CHECK(write_file(invalid, "A = Z\nB = NoSuchKey\n"));

    constexpr const char* var = "PHX_KEY_BINDINGS";
    const char* inherited = std::getenv(var);
    const std::string previous = inherited ? inherited : "";
    const auto set_path = [&](const char* path) {
#if defined(_WIN32)
        return _putenv_s(var, path) == 0;
#else
        return (*path ? setenv(var, path, 1) : unsetenv(var)) == 0;
#endif
    };
    const phx_platform* platform = phx_platform_get();
    phx_platform_desc desc{};
    desc.title = "desktop key bindings"; desc.width = 8; desc.height = 8;
    const auto buttons = [&] {
        phx_input_raw raw{};
        platform->poll_input(&raw);
        return raw.buttons;
    };
    constexpr uint32_t a = phx::button_bit(phx::Button::A), b = phx::button_bit(phx::Button::B),
                       right = phx::button_bit(phx::Button::Right), select = phx::button_bit(phx::Button::Select);

    CHECK(set_path(valid.c_str()));
    const int init = platform->init(&desc);
    CHECK(init == 0);
    if (init == 0) {
        CHECK(phx_null_desktop_set_key("z", 1) && phx_null_desktop_set_key("Space", 1) &&
              phx_null_desktop_set_key("Tab", 1) && phx_null_desktop_set_key("Right", 1));
        CHECK(buttons() == right);  // defaults replaced for A/Select, retained for Right
        CHECK(phx_null_desktop_set_key("J", 1) && phx_null_desktop_set_key("k", 1));
        phx_null_set_buttons(b);
        CHECK(buttons() == (a | b | right));  // independent canonical input still combines with keys
        CHECK(phx_null_desktop_set_key("J", 0) && buttons() == (a | b | right));
        CHECK(phx_null_desktop_set_key("k", 0) && buttons() == (b | right));
        CHECK(!phx_desktop_load_key_bindings(invalid.c_str()) && buttons() == (b | right));
        phx_null_set_buttons(0);
        platform->shutdown();
    }

    CHECK(set_path(""));
    const int reboot = platform->init(&desc);
    CHECK(reboot == 0);
    if (reboot == 0) {
        CHECK(buttons() == 0);  // no stale held keys or custom table across boots
        CHECK(phx_null_desktop_set_key("J", 1) && phx_null_desktop_set_key("LeftShift", 1) && buttons() == 0);
        CHECK(phx_null_desktop_set_key("Z", 1) && phx_null_desktop_set_key("RightShift", 1) && buttons() == (a | select));
        platform->shutdown();
    }
    CHECK(set_path(previous.c_str()));
    fs::remove_all(dir, ec);
    CHECK(!ec);
}

PHX_TEST(desktop_queue_order_and_overflow) {
    drain_desktop();
    phx_desktop_event e = ev(PHX_DEV_KEY_DOWN);
    e.key = 'a'; e.mods = PHX_MOD_CTRL;
    phx_null_desktop_push(&e);
    e = ev(PHX_DEV_TEXT);
    std::snprintf(e.text, sizeof(e.text), "hi");
    phx_null_desktop_push(&e);
    phx_desktop_event o;
    CHECK(phx_desktop_poll(&o) == 1 && o.kind == PHX_DEV_KEY_DOWN && o.key == 'a' && o.mods == PHX_MOD_CTRL);
    CHECK(phx_desktop_poll(&o) == 1 && o.kind == PHX_DEV_TEXT && std::strcmp(o.text, "hi") == 0);
    CHECK(phx_desktop_poll(&o) == 0);                          // empty
    // bounded ring: 300 pushes keep the NEWEST 256
    for (int i = 0; i < 300; ++i) { e = ev(PHX_DEV_KEY_DOWN); e.key = i; phx_null_desktop_push(&e); }
    int n = 0, first = -1;
    while (phx_desktop_poll(&o)) { if (first < 0) first = o.key; ++n; }
    CHECK_EQ(n, 256);
    CHECK_EQ(first, 300 - 256);
}

PHX_TEST(desktop_clipboard_mouse_and_available) {
    phx_desktop_clipboard_set("copied text");
    CHECK(std::strcmp(phx_desktop_clipboard_get(), "copied text") == 0);
    phx_null_desktop_set_mouse(12, 34, 1u << PHX_MOUSE_RIGHT, PHX_MOD_SHIFT);
    int x = 0, y = 0;
    uint32_t b = 0;
    phx_desktop_mouse(&x, &y, &b);
    CHECK(x == 12 && y == 34 && b == (1u << PHX_MOUSE_RIGHT));
    CHECK(phx_desktop_mods() == PHX_MOD_SHIFT);
    CHECK(phx_desktop_available() == 0);                       // null = scripted, no window
    phx_null_desktop_set_mouse(-1, -1, 0, 0);
}

PHX_TEST(twk_collect_desktop_translates_events) {
    drain_desktop();
    phx_desktop_event e = ev(PHX_DEV_MOUSE_DOWN);
    e.button = PHX_MOUSE_LEFT; e.clicks = 2;
    phx_null_desktop_push(&e);
    e = ev(PHX_DEV_MOUSE_UP); e.button = PHX_MOUSE_LEFT;
    phx_null_desktop_push(&e);
    e = ev(PHX_DEV_WHEEL); e.wheel_y = -2;
    phx_null_desktop_push(&e);
    e = ev(PHX_DEV_TEXT);
    std::snprintf(e.text, sizeof(e.text), "a\xC3\xA9z");          // UTF-8 e-acute is filtered (ASCII fonts)
    phx_null_desktop_push(&e);
    e = ev(PHX_DEV_KEY_DOWN); e.key = PHX_KEY_ENTER;
    phx_null_desktop_push(&e);
    e = ev(PHX_DEV_QUIT);
    phx_null_desktop_push(&e);
    phx_null_desktop_set_mouse(5, 6, 0, 0);
    twk::Input in;
    twk::collect_desktop(in);
    CHECK((in.pressed & twk::kMouseL) && (in.released & twk::kMouseL) && in.clicks == 2);
    CHECK_EQ(in.wheel_y, -2);
    CHECK(in.text == "az");
    CHECK(in.keys.size() == 1 && in.keys[0].key == PHX_KEY_ENTER);
    CHECK(in.quit);
    CHECK(in.mx == 5 && in.my == 6);
    phx_null_desktop_set_mouse(-1, -1, 0, 0);
}

// =============================================================================================
// widget kit (headless)
// =============================================================================================
PHX_TEST(twk_geometry_and_cut) {
    twk::Rect r{ 0, 0, 100, 50 };
    const twk::Rect l = twk::cut_left(r, 20);
    const twk::Rect t = twk::cut_top(r, 10);
    CHECK(l == (twk::Rect{ 0, 0, 20, 50 }) && t == (twk::Rect{ 20, 0, 80, 10 }) && r == (twk::Rect{ 20, 10, 80, 40 }));
    CHECK(twk::intersect(twk::Rect{ 0, 0, 10, 10 }, twk::Rect{ 5, 5, 10, 10 }) == (twk::Rect{ 5, 5, 5, 5 }));
    CHECK(twk::intersect(twk::Rect{ 0, 0, 10, 10 }, twk::Rect{ 20, 20, 5, 5 }).empty());
    CHECK_EQ(twk::clamp_scroll(50, 10, 4), 6);
    const twk::Rect f = twk::fit_rect(16, 8, twk::Rect{ 0, 0, 100, 100 }, 8);
    CHECK(f.w == 96 && f.h == 48);                                // 6x integer upscale, centred
}

PHX_TEST(twk_button_and_modal_blocking) {
    twk::Gui g;
    twk::Input in;
    const twk::Rect b{ 10, 10, 50, 12 };
    int hits = 0;
    in.click_at(20, 15);
    frame(g, in, [&] { if (g.button(b, "ok")) ++hits; });
    CHECK_EQ(hits, 1);
    // a modal drawn this frame blocks the button beneath it from the NEXT frame on
    in.mx = 20; in.my = 15;
    frame(g, in, [&] {
        (void)g.button(b, "ok");
        (void)g.begin_modal("dialog", 200, 100);
        g.end_modal();
    });
    in.click_at(20, 15);
    frame(g, in, [&] { if (g.button(b, "ok")) ++hits; (void)g.begin_modal("dialog", 200, 100); g.end_modal(); });
    CHECK_EQ(hits, 1);                                              // swallowed by the modal
    // without the modal the click lands again
    in.mx = -1; in.my = -1;
    frame(g, in, [&] {});
    in.click_at(20, 15);
    frame(g, in, [&] { if (g.button(b, "ok")) ++hits; });
    CHECK_EQ(hits, 2);
}

PHX_TEST(twk_text_field_edit_commit_and_escape) {
    twk::Gui g;
    twk::Input in;
    const uint32_t id = 77;
    const twk::Rect r{ 0, 0, 120, 13 };
    std::string s = "abc";
    in.click_at(200, 5);                                            // (outside)
    frame(g, in, [&] { g.text_field(id, r, s); });
    CHECK(g.focus() == 0);
    in.click_at(100, 5);                                            // click inside: focus, caret at the end
    frame(g, in, [&] { g.text_field(id, r, s); });
    CHECK(g.focus() == id && g.text_focus());
    in.type("de");
    in.key(PHX_KEY_BACKSPACE);                                      // keys run before the typed text
    bool changed = false;
    frame(g, in, [&] { changed = g.text_field(id, r, s); });
    CHECK(!changed && s == "abc");                                  // not committed yet
    CHECK(g.edit().buf == "abde");
    in.key(PHX_KEY_ENTER);
    frame(g, in, [&] { changed = g.text_field(id, r, s); });
    CHECK(changed && s == "abde" && g.focus() == 0);
    // Esc reverts
    in.click_at(100, 5);
    frame(g, in, [&] { g.text_field(id, r, s); });
    in.type("zzz");
    frame(g, in, [&] { g.text_field(id, r, s); });
    in.key(PHX_KEY_ESCAPE);
    frame(g, in, [&] { changed = g.text_field(id, r, s); });
    CHECK(!changed && s == "abde" && g.focus() == 0);
    // live fields write every keystroke
    std::string q;
    in.click_at(10, 5);
    frame(g, in, [&] { g.text_field(9, r, q, "find", twk::kFieldLive); });
    in.type("x");
    frame(g, in, [&] { changed = g.text_field(9, r, q, "find", twk::kFieldLive); });
    CHECK(changed && q == "x");
}

PHX_TEST(twk_line_edit_ops) {
    twk::LineEdit e;
    e.set("hello world_2 x", false);
    e.move_to(e.word_left(e.caret), false);
    CHECK_EQ(e.caret, 14);                                          // before "x"
    e.move_to(e.word_left(e.caret), false);
    CHECK_EQ(e.caret, 6);                                           // before "world_2" (underscore = word)
    e.move_to(e.word_right(e.caret), true);
    CHECK(e.selection() == "world_2");
    e.insert("W");
    CHECK(e.buf == "hello W x");
    e.backspace(true);
    CHECK(e.buf == "hello  x");
    e.select_all(); e.insert("new\x01text");                        // control chars are dropped
    CHECK(e.buf == "newtext");
    e.select_word_at(1);
    CHECK(e.selection() == "newtext");
}

PHX_TEST(twk_int_field_type_wheel_and_clamp) {
    twk::Gui g;
    twk::Input in;
    const twk::Rect r{ 0, 0, 60, 13 };
    int64_t v = 5;
    in.mx = 10; in.my = 5; in.wheel_y = 3;
    frame(g, in, [&] { g.int_field(3, r, v, 0, 7, 1); });
    CHECK_EQ(v, 7);                                                 // wheel, clamped to the range
    // a click without dragging switches to typing; typed values clamp too
    in.mx = 10; in.my = 5; in.pressed = twk::kMouseL; in.held = twk::kMouseL;
    frame(g, in, [&] { g.int_field(3, r, v, 0, 7, 1); });
    in.mx = 10; in.my = 5; in.released = twk::kMouseL; in.held = 0;
    frame(g, in, [&] { g.int_field(3, r, v, 0, 7, 1); });
    CHECK(g.focus() == 3);
    in.type("99"); in.key(PHX_KEY_ENTER);
    bool ch = false;
    frame(g, in, [&] { ch = g.int_field(3, r, v, 0, 7, 1); });
    CHECK(!ch || v == 7);
    CHECK_EQ(v, 7);
    in.click_at(10, 5);
    frame(g, in, [&] { g.int_field(3, r, v, -100, 100, 1); });
    in.released = twk::kMouseL;
    frame(g, in, [&] { g.int_field(3, r, v, -100, 100, 1); });
    in.type("-42"); in.key(PHX_KEY_ENTER);
    frame(g, in, [&] { g.int_field(3, r, v, -100, 100, 1); });
    CHECK_EQ(v, -42);
}

PHX_TEST(twk_dropdown_and_menu) {
    twk::Gui g;
    twk::Input in;
    const std::vector<std::string> items = { "red", "green", "blue" };
    int sel = 0;
    const twk::Rect r{ 10, 10, 80, 12 };
    in.click_at(20, 15);                                            // open
    frame(g, in, [&] { g.dropdown(5, r, items, sel); });
    CHECK(g.popup_open(5));
    bool changed = false;
    frame(g, in, [&] { changed = g.dropdown(5, r, items, sel); });  // draws the list (rows at y 24..)
    in.click_at(20, 24 + 12 + 4);                                   // the second row
    frame(g, in, [&] { changed = g.dropdown(5, r, items, sel); });
    CHECK(changed && sel == 1 && !g.popup_open(5));
    // a menu: an outside click closes it and is swallowed
    g.open_popup(9, twk::Rect{ 100, 100, 30, 12 });
    int hit = -2, under = 0;
    frame(g, in, [&] { hit = g.menu(9, { twk::MenuItem{ "one" }, twk::MenuItem{ "two" } }); });
    CHECK_EQ(hit, -1);
    in.click_at(400, 300);
    frame(g, in, [&] { if (g.clicked(twk::Rect{ 390, 290, 30, 30 })) ++under; hit = g.menu(9, { twk::MenuItem{ "one" } }); });
    CHECK(!g.popup_open(9) && under == 0);
    // choosing an item returns its index and closes
    g.open_popup(9, twk::Rect{ 100, 100, 30, 12 });
    frame(g, in, [&] { g.menu(9, { twk::MenuItem{ "one" }, twk::MenuItem{ "two" } }); });
    in.click_at(110, 112 + 2 + 13 + 3);                             // row 2
    frame(g, in, [&] { hit = g.menu(9, { twk::MenuItem{ "one" }, twk::MenuItem{ "two" } }); });
    CHECK_EQ(hit, 1);
    // Esc closes an open menu even when an editor's Esc hotkey (clear the selection) runs first
    g.open_context(9);
    bool canvas_esc = false;
    in.key(PHX_KEY_ESCAPE);
    frame(g, in, [&] { canvas_esc = g.hotkey(PHX_KEY_ESCAPE); hit = g.menu(9, { twk::MenuItem{ "one" } }); });
    CHECK(!canvas_esc && hit == -1 && !g.popup_open(9));
    in.key(PHX_KEY_ESCAPE);                                         // no menu: the hotkey gets it
    frame(g, in, [&] { canvas_esc = g.hotkey(PHX_KEY_ESCAPE); });
    CHECK(canvas_esc);
}

PHX_TEST(twk_key_matching_folds_cmd_into_ctrl) {
    twk::Gui g;
    twk::Input in;
    in.key('s', PHX_MOD_GUI);                                       // Cmd+S on a Mac
    bool saved = false;
    frame(g, in, [&] { saved = g.key('s', twk::kCtrl); });
    CHECK(saved);
    in.key('s');
    frame(g, in, [&] { saved = g.key('s', twk::kCtrl); });
    CHECK(!saved);                                                  // exact modifiers
}

// =============================================================================================
// native-resolution text: the TrueType rasterizer + twk::Gui's overlay path
// =============================================================================================
PHX_TEST(ttf_text_rasterizes_on_the_canvas_grid) {
    phxtool::TtfText t;
    CHECK(t.ok());
    for (int scale = 1; scale <= 4; ++scale) {
        const twk::RasterGlyph* a = t.glyph('A', scale);
        CHECK(a && a->cov && a->w > 0 && a->h > 0);
        if (!a) continue;
        // em = 10 canvas px: a capital is ~7.3 px tall, sits on the baseline, and fits the 6 px advance
        CHECK(a->h >= 7 * scale - 1 && a->h <= 8 * scale + 1);
        CHECK(a->top < 0 && a->top + a->h <= 1);
        CHECK(a->left >= 0 && a->left + a->w <= twk::kAdv * scale);
        int lit = 0;
        for (int i = 0; i < a->w * a->h; ++i) lit += a->cov[i] != 0;
        CHECK(lit > a->w);                                          // has ink, and is anti-aliased (not a box)
        const twk::RasterGlyph* g = t.glyph('g', scale);
        CHECK(g && g->top + g->h > 1);                              // descenders drop below the baseline
    }
    CHECK(t.glyph(' ', 2) == nullptr);                              // nothing to draw
    CHECK(t.glyph(200, 2) != nullptr && t.glyph(-5, 2) != nullptr); // outside ASCII: the missing-glyph box
    CHECK(t.glyph('A', 2) == t.glyph('A', 2));                      // cached
    CHECK(t.glyph('A', 0) == nullptr);
}

namespace {
// Lit-pixel count and max alpha of the null backend's overlay inside a window-pixel rect.
struct Ink { int lit = 0; int max_a = 0; };
Ink overlay_ink(int x0, int y0, int x1, int y1) {
    int w = 0, h = 0;
    const uint32_t* px = phx_null_overlay_peek(&w, &h);
    Ink k;
    if (!px) return k;
    for (int y = std::max(0, y0); y < std::min(h, y1); ++y)
        for (int x = std::max(0, x0); x < std::min(w, x1); ++x) {
            const int a = int(px[size_t(y) * size_t(w) + size_t(x)] >> 24);
            if (a) { ++k.lit; k.max_a = std::max(k.max_a, a); }
        }
    return k;
}
} // namespace

PHX_TEST(twk_native_text_draws_at_window_resolution_and_respects_covers) {
    const phx_platform* plat = phx_platform_get();
    phx_platform_desc desc{};
    desc.title = "editors_test"; desc.width = 128; desc.height = 64;
    CHECK_EQ(plat->init(&desc), 0);
    phx_desktop_set_scale(2);
    static uint8_t arena_buf[8 << 20];
    phx::ArenaAllocator arena;
    arena.init(arena_buf, sizeof(arena_buf));
    auto rr = phx::Renderer::create(plat->gfx(), arena, phx::caps());
    CHECK(rr.ok());
    if (!rr.ok()) { plat->shutdown(); return; }
    phx::Renderer* r = rr.unwrap();

    phxtool::TtfText ttf;
    twk::Gui g;
    twk::Input in;
    phx::InputState app_in{};
    g.init(*r);
    const phx::Rgba white = phx::rgba(255, 255, 255);
    const phx::Rgba dark = phx::rgba(20, 20, 30);
    auto draw = [&](int w, int h, auto body) {
        r->begin_frame(phx::Camera2D{});
        g.begin(r, &app_in, in, w, h);
        body();
        g.end();
        r->end_frame();
        in.reset_frame();
    };

    // no rasterizer set: the bitmap font, no overlay use
    draw(128, 64, [&] { CHECK(!g.native_text()); });

    g.set_text_raster(&ttf);
    // "HI" at canvas (4,4): window (scale 2) cells x 8..32, baseline y = (4+8)*2 = 24, no descenders
    draw(128, 64, [&] { CHECK(g.native_text()); g.text(4, 4, "HI", white); });
    int w = 0, h = 0;
    CHECK(phx_null_overlay_peek(&w, &h) != nullptr && w == 256 && h == 128);   // one pixel per WINDOW pixel
    const Ink text = overlay_ink(0, 0, 256, 128);
    CHECK(text.lit > 40 && text.max_a == 255);
    CHECK_EQ(overlay_ink(8, 8, 32, 26).lit, text.lit);              // nothing outside the cells / below the baseline

    // the clip rect trims glyphs in window pixels: a 6 px (canvas) clip keeps only the start of the 'H'
    draw(128, 64, [&] { g.push_clip(twk::Rect{ 0, 0, 6, 64 }); g.text(4, 4, "HI", white); g.pop_clip(); });
    const Ink clipped = overlay_ink(0, 0, 256, 128);
    CHECK(clipped.lit > 0 && clipped.lit < text.lit / 2 && overlay_ink(12, 0, 256, 128).lit == 0);

    // an opaque rect on a HIGHER plane hides the text under it, with no leftover pixels
    draw(128, 64, [&] {
        g.text(4, 4, "HI", white);
        g.set_plane(1);
        g.rect(twk::Rect{ 0, 0, 20, 64 }, dark, twk::kSubFill);
        g.set_plane(0);
    });
    CHECK_EQ(overlay_ink(0, 0, 256, 128).lit, 0);
    // ... text ON that plane, above the rect's sub-layer, is shown
    draw(128, 64, [&] {
        g.set_plane(1);
        g.rect(twk::Rect{ 0, 0, 20, 64 }, dark, twk::kSubFill);
        g.text(4, 4, "HI", white);
        g.set_plane(0);
    });
    CHECK_EQ(overlay_ink(0, 0, 256, 128).lit, text.lit);
    // same plane: a rect on a HIGHER sub-layer (a bar over a scrolling body) covers the text too ...
    draw(128, 64, [&] {
        g.text(4, 4, "HI", white);
        g.rect(twk::Rect{ 0, 0, 20, 64 }, dark, twk::kSubTop);
    });
    CHECK_EQ(overlay_ink(0, 0, 256, 128).lit, 0);
    // ... and one on a LOWER sub-layer (a panel behind it) does not
    draw(128, 64, [&] {
        g.text(4, 4, "HI", white);
        g.rect(twk::Rect{ 0, 0, 20, 64 }, dark, twk::kSubFill);
    });
    CHECK_EQ(overlay_ink(0, 0, 256, 128).lit, text.lit);
    // only the covered part goes: a rect over the 'I' (canvas x >= 10) leaves the 'H'
    draw(128, 64, [&] {
        g.text(4, 4, "HI", white);
        g.set_plane(1);
        g.rect(twk::Rect{ 10, 0, 20, 64 }, dark, twk::kSubFill);
        g.set_plane(0);
    });
    const Ink half = overlay_ink(0, 0, 256, 128);
    CHECK(half.lit > 0 && half.lit < text.lit && overlay_ink(20, 0, 256, 128).lit == 0);

    // a modal's stipple backdrop dims what is under it to half strength
    draw(128, 64, [&] {
        g.text(4, 4, "HI", white);
        g.begin_modal("m", 60, 30);                                 // centred: x 34..94, clear of the text
        g.end_modal();
    });
    const Ink dimmed = overlay_ink(8, 8, 32, 26);
    CHECK(dimmed.lit == text.lit && dimmed.max_a > 0 && dimmed.max_a <= 128);

    // a canvas size that disagrees with the overlay (mid-resize) falls back to the bitmap font
    draw(100, 64, [&] { CHECK(!g.native_text()); });

    g.set_text_raster(nullptr);
    draw(128, 64, [&] { CHECK(!g.native_text()); });
    plat->shutdown();
}

// =============================================================================================
// TextDoc
// =============================================================================================
PHX_TEST(textdoc_load_save_round_trip) {
    TextDoc d = TextDoc::from_text("a\r\nb\r\n");
    CHECK(d.crlf && d.final_newline && d.line_count() == 2);
    CHECK(d.to_text() == "a\r\nb\r\n");
    TextDoc e = TextDoc::from_text("x\ny");
    CHECK(!e.final_newline && e.to_text() == "x\ny");
    TextDoc z = TextDoc::from_text("");
    CHECK(z.line_count() == 1 && z.to_text().empty());
    CHECK(!d.dirty);
}

PHX_TEST(textdoc_typing_undo_groups_and_dirty) {
    TextDoc d = TextDoc::from_text("int x;\n");
    d.move_to(TextPos{ 0, 3 }, false);
    for (char c : std::string(" foo")) d.insert(std::string(1, c));
    CHECK(d.line(0) == "int foo x;");
    CHECK(d.dirty);
    CHECK(d.undo());                                                // the word " foo" is one step
    CHECK(d.line(0) == "int x;");
    CHECK(!d.dirty);                                                // back at the saved state
    CHECK(d.redo() && d.line(0) == "int foo x;");
    d.mark_saved();
    d.insert("!");
    CHECK(d.dirty);
    d.undo();
    CHECK(!d.dirty);
}

PHX_TEST(textdoc_newline_indent_and_braces) {
    TextDoc d = TextDoc::from_text("    if (x) {}\n");
    d.move_to(TextPos{ 0, 12 }, false);                             // between { and }
    d.newline();
    CHECK(d.line_count() == 3);
    CHECK(d.line(1) == "        ");                                 // one level deeper
    CHECK(d.line(2) == "    }");                                    // closer at the outer indent
    CHECK(d.caret == (TextPos{ 1, 8 }));
    d.backspace();                                                  // back to the previous indent stop
    CHECK(d.line(1) == "    ");
}

PHX_TEST(textdoc_tab_comment_duplicate_move) {
    TextDoc d = TextDoc::from_text("a\nb\nc\n");
    d.anchor = TextPos{ 0, 0 }; d.caret = TextPos{ 1, 1 };
    d.tab(false);
    CHECK(d.line(0) == "    a" && d.line(1) == "    b" && d.line(2) == "c");
    d.tab(true);
    CHECK(d.line(0) == "a" && d.line(1) == "b");
    d.toggle_comment("//");
    CHECK(d.line(0) == "// a" && d.line(1) == "// b");
    d.toggle_comment("//");
    CHECK(d.line(0) == "a" && d.line(1) == "b");
    d.move_to(TextPos{ 2, 0 }, false);
    d.duplicate_lines();
    CHECK(d.line_count() == 4 && d.line(3) == "c");
    d.move_to(TextPos{ 0, 0 }, false);
    d.move_lines(1);
    CHECK(d.line(0) == "b" && d.line(1) == "a" && d.caret.line == 1);
    d.delete_lines();
    CHECK(d.line_count() == 3 && d.line(1) == "c");
}

PHX_TEST(textdoc_find_replace) {
    TextDoc d = TextDoc::from_text("foo Foo food\nbar foo\n");
    CHECK_EQ(d.count("foo", false, false), 4);
    CHECK_EQ(d.count("foo", true, false), 3);
    CHECK_EQ(d.count("foo", false, true), 3);                       // whole word: not "food"
    CHECK(d.find("bar", true, false, false) && d.selected_text() == "bar");
    CHECK(d.find("foo", true, true, false) && d.sel_lo() == (TextPos{ 1, 4 }));
    CHECK(d.find("foo", true, true, false) && d.sel_lo() == (TextPos{ 0, 0 }));   // wraps
    const int k = d.replace_all("foo", "x", false, true);
    CHECK_EQ(k, 3);
    CHECK(d.line(0) == "x x food" && d.line(1) == "bar x");
    CHECK(d.undo() && d.line(0) == "foo Foo food");                 // replace-all is one step
}

PHX_TEST(textdoc_utf8_and_tabs) {
    TextDoc d = TextDoc::from_text("a\xE2\x80\x94" "b\n\tx\n");     // a EM-DASH b
    CHECK_EQ(d.display_col(0, 5), 3);                               // 5 bytes, 3 columns
    d.move_to(TextPos{ 0, 1 }, false);
    d.right(false, false);
    CHECK_EQ(d.caret.col, 4);                                       // over the whole code point
    d.left(false, false);
    CHECK_EQ(d.caret.col, 1);
    d.move_to(TextPos{ 0, 4 }, false);
    d.backspace();
    CHECK(d.line(0) == "ab");                                       // deleted the code point
    CHECK_EQ(d.display_col(1, 1), 4);                               // tab to the next stop
    CHECK_EQ(d.col_from_display(1, 3), 1);                          // nearer the tab's right edge
    CHECK_EQ(d.col_from_display(1, 1), 0);
}

// =============================================================================================
// syntax
// =============================================================================================
PHX_TEST(syntax_cpp_tokens_and_block_state) {
    std::vector<Span> sp;
    auto tok_at = [&](int col) { for (const Span& s : sp) if (col >= s.start && col < s.start + s.len) return s.tok; return Tok::Text; };
    int st = highlight_line(Lang::Cpp, "int x = 42; // hi", 0, sp);
    CHECK(st == 0 && tok_at(0) == Tok::Type && tok_at(8) == Tok::Number && tok_at(13) == Tok::Comment);
    st = highlight_line(Lang::Cpp, "return \"s\" /* open", 0, sp);
    CHECK(st == 1 && tok_at(0) == Tok::Keyword && tok_at(7) == Tok::String && tok_at(12) == Tok::Comment);
    st = highlight_line(Lang::Cpp, "still */ foo(1)", st, sp);
    CHECK(st == 0 && tok_at(0) == Tok::Comment && tok_at(9) == Tok::Func);
    highlight_line(Lang::Cpp, "#include <vector>", 0, sp);
    CHECK(tok_at(0) == Tok::Preproc && tok_at(10) == Tok::String);
    highlight_line(Lang::Cpp, "PHX_ASSERT(kMax)", 0, sp);
    CHECK(tok_at(0) == Tok::Constant && tok_at(11) == Tok::Constant);
}

PHX_TEST(syntax_other_languages) {
    std::vector<Span> sp;
    auto tok_at = [&](int col) { for (const Span& s : sp) if (col >= s.start && col < s.start + s.len) return s.tok; return Tok::Text; };
    highlight_line(Lang::Json, "{ \"hp\": 3, \"n\": \"x\", \"ok\": true }", 0, sp);
    CHECK(tok_at(2) == Tok::Key && tok_at(8) == Tok::Number && tok_at(16) == Tok::String && tok_at(27) == Tok::Keyword);
    highlight_line(Lang::Make, "studio: $(OBJ) # build", 0, sp);
    CHECK(tok_at(0) == Tok::Func && tok_at(8) == Tok::Variable && tok_at(16) == Tok::Comment);
    int st = highlight_line(Lang::Python, "x = \"\"\"doc", 0, sp);
    CHECK_EQ(st, 2);
    st = highlight_line(Lang::Python, "end\"\"\" # c", st, sp);
    CHECK(st == 0 && tok_at(0) == Tok::String && tok_at(7) == Tok::Comment);
    st = highlight_line(Lang::Markdown, "```cpp", 0, sp);
    CHECK_EQ(st, 4);
    highlight_line(Lang::Markdown, "# Title", 0, sp);
    CHECK(tok_at(2) == Tok::Heading);
    highlight_line(Lang::Sprdef, "clip walk 0 4 10 1", 0, sp);
    CHECK(tok_at(0) == Tok::Keyword && tok_at(10) == Tok::Number);
    CHECK(lang_for_path("a/b/Makefile") == Lang::Make && lang_for_path("x.HPP") == Lang::Cpp &&
          lang_for_path("t.tmj") == Lang::Json && lang_for_path("hero.sprdef") == Lang::Sprdef);
    CHECK(std::string(comment_prefix(Lang::Cpp)) == "//" && std::string(comment_prefix(Lang::Json)).empty());
}

PHX_TEST(syntax_bracket_matching) {
    const std::vector<std::string> lines = { "f(a[1], {", "  x", "})" };
    int ml = -1, mc = -1;
    CHECK(match_bracket(lines, 0, 1, ml, mc) && ml == 2 && mc == 1);
    CHECK(match_bracket(lines, 0, 8, ml, mc) && ml == 2 && mc == 0);
    CHECK(match_bracket(lines, 2, 0, ml, mc) && ml == 0 && mc == 8);
    CHECK(!match_bracket(lines, 1, 2, ml, mc));
}

// =============================================================================================
// PNG writer
// =============================================================================================
PHX_TEST(png_write_round_trips_indexed_and_rgba) {
    // few colours -> indexed; transparent pixels come back as 0
    std::vector<uint32_t> px(size_t(37) * 19);
    for (size_t i = 0; i < px.size(); ++i) px[i] = (i % 7 == 0) ? 0x00123456u : (i % 3 ? 0xFF2040E0u : 0x80FFFFFFu);
    std::vector<uint8_t> png = phxtool::png_encode(px.data(), 37, 19);
    CHECK(png.size() > 8 && png[25] == 3);                          // IHDR colour type 3 (indexed)
    std::vector<uint32_t> back;
    uint16_t w = 0, h = 0;
    CHECK(phxtool::png_decode(png.data(), png.size(), back, w, h) && w == 37 && h == 19);
    bool same = back.size() == px.size();
    for (size_t i = 0; same && i < px.size(); ++i) same = back[i] == ((px[i] >> 24) ? px[i] : 0u);
    CHECK(same);
    // many colours -> RGBA with filters
    std::vector<uint32_t> g(size_t(64) * 48);
    for (int y = 0; y < 48; ++y) for (int x = 0; x < 64; ++x) g[size_t(y) * 64 + size_t(x)] = px_rgba(x * 4, y * 5, (x * y) & 255, 255);
    png = phxtool::png_encode(g.data(), 64, 48);
    CHECK(png[25] == 6);
    CHECK(phxtool::png_decode(png.data(), png.size(), back, w, h) && back == g);
    CHECK(png.size() < g.size() * 4);                               // actually compressed
    // deterministic
    CHECK(phxtool::png_encode(g.data(), 64, 48) == png);
}

// =============================================================================================
// PixelDoc / SprDoc
// =============================================================================================
PHX_TEST(pixeldoc_tools) {
    const uint32_t R = px_rgba(255, 0, 0), B = px_rgba(0, 0, 255);
    PixelDoc d = PixelDoc::blank(16, 16);
    d.dab(5, 5, R, 3);
    int n = 0;
    for (uint32_t p : d.px) n += p == R;
    CHECK_EQ(n, 9);
    d = PixelDoc::blank(16, 16);
    d.line(0, 0, 15, 15, R);
    CHECK(d.get(7, 7) == R && d.get(15, 15) == R && d.get(1, 0) == 0u);
    d = PixelDoc::blank(8, 8);
    d.rect(1, 1, 6, 4, R, false);
    CHECK(d.get(1, 1) == R && d.get(6, 4) == R && d.get(3, 3) == 0u);
    d.rect(1, 1, 6, 4, R, true);
    CHECK(d.get(3, 3) == R);
    CHECK_EQ(d.fill(0, 0, B, true), 64 - 24);                       // the connected outside
    CHECK_EQ(d.fill(3, 3, B, false), 24);                           // global replace of red
    d = PixelDoc::blank(9, 9);
    d.ellipse(0, 0, 8, 8, R, false);
    CHECK(d.get(4, 0) == R && d.get(0, 4) == R && d.get(8, 4) == R && d.get(4, 8) == R && d.get(4, 4) == 0u);
    for (int y = 0; y < 9; ++y) for (int x = 0; x < 9; ++x) CHECK(d.get(x, y) == d.get(8 - x, y));   // symmetric
}

PHX_TEST(pixeldoc_regions_transforms_undo) {
    const uint32_t R = px_rgba(255, 0, 0), G = px_rgba(0, 255, 0);
    PixelDoc d = PixelDoc::blank(4, 4);
    d.set(0, 0, R); d.set(1, 0, G);
    d.push_undo();
    d.flip_h(0, 0, 4, 4);
    CHECK(d.get(3, 0) == R && d.get(2, 0) == G);
    d.flip_v(0, 0, 4, 4);
    CHECK(d.get(3, 3) == R);
    CHECK(d.undo() && d.get(0, 0) == R && d.get(3, 3) == 0u);
    CHECK(d.redo() && d.get(3, 3) == R);
    d = PixelDoc::blank(4, 4);
    d.set(0, 0, R);
    CHECK(d.rotate90(0, 0, 4, true) && d.get(3, 0) == R);
    d.shift(0, 0, 4, 4, 1, 1);                                      // wraps around
    CHECK(d.get(0, 1) == R);
    PixelDoc::Region reg = d.copy(0, 1, 2, 2);
    d.clear_rect(0, 0, 4, 4);
    d.paste(reg, 2, 2, true);
    CHECK(d.get(2, 2) == R);
    d.resize(6, 6, 1, 1);                                           // centred: (2,2) -> (3,3)
    CHECK(d.w == 6 && d.get(3, 3) == R);
    d.scale_up(2);
    CHECK(d.w == 12 && d.get(6, 6) == R && d.get(7, 7) == R);
    d.push_undo();
    CHECK(d.same_as_last_snapshot());
    d.set(0, 0, G);
    CHECK(!d.same_as_last_snapshot());
}

PHX_TEST(pixeldoc_gba_checks_and_colour_math) {
    CHECK(snap555(px_rgba(255, 128, 7)) == px_rgba(255, 132, 0));
    CHECK(snap555(snap555(px_rgba(90, 91, 92))) == snap555(px_rgba(90, 91, 92)));
    uint32_t c = 0;
    CHECK(parse_hex_rgb("#1A2B3C", c) && c == px_rgba(0x1A, 0x2B, 0x3C) && hex_rgb(c) == "1A2B3C");
    CHECK(!parse_hex_rgb("xyz", c));
    int h, s, v;
    rgb_to_hsv(hsv_to_rgb(120, 255, 255), h, s, v);
    CHECK(h == 120 && s == 255 && v == 255);
    PixelDoc d = PixelDoc::blank(16, 8);
    for (int i = 0; i < 20; ++i) d.set(i % 8, i / 8, px_rgba(i * 12, 0, 0));   // 20 colours in tile 0
    CHECK(d.tile_colors(0, 0) == 20 && d.tile_colors(1, 0) == 0);
    CHECK_EQ(d.tiles_over_budget(), 1);
    CHECK_EQ(int(d.unique_colors().size()), 20);
}

PHX_TEST(pixeldoc_png_file_round_trip) {
    PixelDoc d = PixelDoc::blank(24, 10);
    d.rect(2, 2, 20, 7, px_rgba(10, 200, 30), true);
    std::string err;
    CHECK(d.save_png("build/e_pixel.png", &err));
    PixelDoc r;
    CHECK(PixelDoc::load_png("build/e_pixel.png", r, &err) && r.w == 24 && r.h == 10 && r.px == d.px && !r.dirty);
}

PHX_TEST(studio_settings_round_trip_and_environment) {
    using phxstudio::StudioSettings;
    StudioSettings s;
    s.scale = 3; s.restore_session = false;
    s.devkitarm = "/opt/dkp/devkitARM"; s.pspdev = "/opt/pspdev"; s.mgba = "/usr/bin/mgba-qt";
    const StudioSettings r = StudioSettings::parse(s.to_text());
    CHECK(r.scale == 3 && !r.restore_session && r.devkitarm == s.devkitarm && r.pspdev == s.pspdev && r.mgba == s.mgba &&
          r.devkitpro.empty() && r.ppsspp.empty());
    CHECK(StudioSettings::parse("# comment\r\nscale=99\r\nnonsense\r\n").scale == 8);   // clamped, CRLF-tolerant
    CHECK(StudioSettings{}.env().empty() && s.env().size() == 3 && s.env()[0].first == "DEVKITARM");
    StudioSettings e;
    e.devkitpro = "/phx/test/devkitpro"; e.pspdev = "/phx/test/pspdev";
    e.apply_env();
    const char* dkp = std::getenv("DEVKITPRO");
    const char* path = std::getenv("PATH");
    CHECK(dkp && std::string(dkp) == "/phx/test/devkitpro" && path && std::string(path).find("/phx/test/pspdev/bin") != std::string::npos);
    e.apply_env();                                                 // idempotent: PATH gains the bin once
    const std::string p2 = std::getenv("PATH");
    CHECK(p2.find("/phx/test/pspdev/bin") == p2.rfind("/phx/test/pspdev/bin"));
}

PHX_TEST(sprdoc_round_trips_through_the_bake) {
    SprDoc s;
    s.sheet = "e_sheet.png"; s.frame_w = 8; s.frame_h = 8;
    s.clips = { SprClip{ "walk", 0, 4, 10, true }, SprClip{ "jump", 4, 2, 12, false } };
    PixelDoc sheet = PixelDoc::blank(48, 8, px_rgba(1, 2, 3));
    std::string err;
    CHECK(sheet.save_png("build/e_sheet.png", &err));
    // .sprdef
    CHECK(s.save("build/e_sprite.sprdef", &err));
    SprDoc r;
    CHECK(SprDoc::load("build/e_sprite.sprdef", r, &err) && r.clips.size() == 2 && r.clips[1].name == "jump" && !r.clips[1].loop);
    phxtool::SprDef bake;
    CHECK(phxtool::load_sprdef("build/e_sprite.sprdef", bake) && bake.fw == 8 && bake.clips.size() == 2 &&
          bake.clips[0].name == phx::fnv1a("walk") && bake.clips[0].count == 4 && bake.clips[1].fps == 12);
    // .json sidecar
    s.json = true;
    CHECK(s.save("build/e_sprite.json", &err));
    CHECK(SprDoc::load("build/e_sprite.json", r, &err) && r.json && r.clips[0].name == "walk" && r.clips[0].count == 4);
    phxtool::SprDef bj;
    CHECK(phxtool::load_sprjson("build/e_sprite.json", bj, &err) && bj.clips.size() == 2 && bj.clips[1].first == 4);
    // helpers + validation
    CHECK_EQ(s.frame_count(48, 8), 6);
    int fx, fy;
    s.frame_xy(5, 48, fx, fy);
    CHECK(fx == 40 && fy == 0);
    CHECK(s.fresh_name("walk") == "walk2" && s.fresh_name("run") == "run");
    CHECK(s.validate(48, 8).empty());
    s.clips.push_back(SprClip{ "bad", 5, 3, 0, true });
    CHECK(s.validate(48, 8).size() == 2);                           // past the end + fps 0
    CHECK(SprDoc::resolve_sheet("a/b/x.sprdef", "s.png") == "a/b/s.png" && SprDoc::resolve_sheet("a/x.sprdef", "art/s.png") == "art/s.png");
}

PHX_TEST(sprdoc_transitions_round_trip_and_follow_clip_edits) {
    SprDoc s;
    s.sheet = "e_sheet.png"; s.frame_w = 8; s.frame_h = 8;
    s.clips = { SprClip{ "idle", 0, 1, 1, true }, SprClip{ "walk", 1, 3, 10, true }, SprClip{ "hit", 4, 2, 12, false } };
    s.trans = { SprEdge{ "idle", "walk", "move" }, SprEdge{ "*", "hit", "hurt" }, SprEdge{ "hit", "idle", "done" } };
    std::string err;
    PixelDoc sheet = PixelDoc::blank(48, 8, px_rgba(1, 2, 3));
    CHECK(sheet.save_png("build/e_sheet.png", &err));
    for (int js = 0; js < 2; ++js) {                                // .sprdef, then the .json sidecar
        s.json = js != 0;
        const std::string path = js ? "build/e_trans.json" : "build/e_trans.sprdef";
        CHECK(s.save(path, &err));
        SprDoc r;
        CHECK(SprDoc::load(path, r, &err) && r.trans.size() == 3 && r.trans[1] == s.trans[1] && r.trans[2] == s.trans[2]);
        phxtool::SprDef bake;                                        // the bake reads what the Studio wrote
        CHECK(js ? phxtool::load_sprjson(path, bake, &err) : phxtool::load_sprdef(path, bake));
        std::vector<phx::SpriteTransDef> tr;
        CHECK(phxtool::sprite_transitions(bake, tr, &err) && tr.size() == 3 && tr[0].from == 0 && tr[0].to == 1 &&
              tr[0].trigger == phx::fnv1a("move") && tr[1].from == phx::kSpriteTransAny && tr[1].to == 2);
        phxtool::BundleWriter w(2);                                  // and builds the sprite with them
        CHECK(phxtool::build_sprite(w, path, "e_trans"));
    }
    CHECK(s.validate(48, 8).empty());
    s.rename_clip(2, "ouch");                                        // edges follow a rename...
    CHECK(s.trans[1].to == "ouch" && s.trans[2].from == "ouch" && s.validate(48, 8).empty());
    s.remove_clip(0);                                                // ...and go with a removed clip
    CHECK(s.trans.size() == 1 && s.trans[0].to == "ouch");
    s.trans.push_back(SprEdge{ "walk", "nope", "" });
    CHECK(s.validate(48, 8).size() == 2);                            // unknown clip + no trigger
    phxtool::SprDef bad;                                             // the bake refuses a dangling edge
    bad.clip_names = { "idle" }; bad.trans = { phxtool::SprTrans{ "idle", "run", "move" } };
    std::vector<phx::SpriteTransDef> tr;
    CHECK(!phxtool::sprite_transitions(bad, tr, &err) && err.find("run") != std::string::npos);
    CHECK(s.suggest_edge(1).from == "ouch" && s.suggest_edge(1).trigger == "done");   // a one-shot: "done"
}

PHX_TEST(sprite_collider_prefabs_match_baked_sprite_and_named_type) {
    const std::string root = "build/e_collider_discovery";
    std::error_code ec;
    pfs::create_directories(root + "/build", ec);
    CHECK(!ec);
    const std::string start = R"({"struct":"Prefab","fields":[{"name":"name","type":"str16"},
        {"name":"sprite","type":"str16"},{"name":"type","type":"str16"}],"records":[)";
    const std::string exact = start + R"({"type":"hero","sprite":"hero"}]})";
    CHECK(write_file(root + "/denied.json", exact));
    CHECK(write_file(root + "/build/copied.json", exact));
    CHECK(write_file(root + "/encounters.json", exact));
    CHECK(write_file(root + "/prefabs.json", start + R"(
        {"type":"player","sprite":"hero"},{"type":"token","sprite":"coin"},
        {"type":"duplicate","sprite":"other"},{"type":"duplicate","sprite":"hero"},
        {"name":"hero","sprite":"hero"},{"type":"decoration","sprite":"other"}]})"));
    const std::vector<std::string> files{"prefabs.json", "denied.json", "build/copied.json", "encounters.json"};
    const auto can_read = [&](const std::string& p) { return p != root + "/denied.json"; };
    const std::vector<ColliderPrefab> hero{{"encounters.json", "hero"}, {"prefabs.json", "player"}};
    CHECK(find_collider_prefabs(root, files, stem_of("art/hero.sprdef"), can_read) == hero);
    const std::vector<ColliderPrefab> coin{{"prefabs.json", "token"}};
    CHECK(find_collider_prefabs(root, files, stem_of("art/coin.png"), can_read) == coin);
}

PHX_TEST(sprite_collider_centers_on_level_origin_and_preserves_prefab_defaults) {
    const std::string path = "build/e_collider_aabb.json";
    CHECK(write_file(path, R"({"struct":"Prefab","fields":[{"name":"type","type":"str16"},
        {"name":"sprite","type":"str16"},{"name":"w","type":"u8"},{"name":"components","type":"str64"}],
        "records":[{"type":"hero","sprite":"hero","components":"PlatformerController CameraFollow"},
                   {"type":"coin","sprite":"coin","w":7,"components":"Pickup"}]})"));
    SpriteColliderDoc d;
    const bool loaded = d.load(path, "hero", "hero", Access::Write);
    CHECK(loaded);
    if (!loaded) return;
    // An omitted cell in the declared width column bakes as 0; no height column uses the frame.
    const ColliderSize inherited = d.size.effective(11, 9);
    CHECK(inherited.w == 0 && inherited.h == 9 && inherited.enabled);
    d.resize(resize_collider_axis(0, 15, 4.0, d.max_w), 30);
    const ColliderSize edited = d.size.effective(11, 9);
    CHECK(edited.w == 8 && edited.h == 9);
    const ColliderBounds bounds = collider_bounds(11, 9, edited);
    CHECK(bounds.left == 2 && bounds.top == -1 && bounds.right == 18 && bounds.bottom == 17);
    CHECK_EQ(resize_collider_axis(8, -30, 4.0, d.max_w), 0);
    CHECK_EQ(resize_collider_axis(8, 800, 4.0, d.max_w), 255);  // u8 cannot store 4096
    d.set_enabled(false);
    CHECK(d.save(Access::Write, false));
    phxtool::BundleWriter writer(2);
    const std::string bundle = "build/e_collider_aabb.phxp";
    const bool baked = phxtool::build_bin(writer, path, "prefabs") && writer.write(bundle);
    CHECK(baked);
    if (!baked) return;
    std::string bytes;
    phx::BundleHeader header{};
    phx::TocEntry entry{};
    const bool has_header = read_text(bundle, bytes) && bytes.size() >= sizeof(header);
    CHECK(has_header);
    if (!has_header) return;
    std::memcpy(&header, bytes.data(), sizeof(header));
    const bool has_entry = header.asset_count == 1 && size_t(header.toc_offset) + sizeof(entry) <= bytes.size();
    CHECK(has_entry);
    if (!has_entry) return;
    std::memcpy(&entry, bytes.data() + header.toc_offset, sizeof(entry));
    const bool has_blob = size_t(entry.offset) + entry.size <= bytes.size();
    CHECK(has_blob);
    if (!has_blob) return;
    phx::TableView t;
    const bool parsed = t.parse({bytes.data() + entry.offset, entry.size});
    CHECK(parsed);
    if (!parsed) return;
    const auto hash = [](const char* s) { return phx::fnv1a(s); };
    CHECK(t.count() == 2 && t.find(hash("type"), hash("hero")) == 0 && t.find(hash("type"), hash("coin")) == 1);
    CHECK(t.get_int(0, hash("w")) == 8 && t.get_int(0, hash("h"), 9) == 9 && t.get_int(0, hash("collide"), 1) == 0);
    CHECK(t.get_int(1, hash("w")) == 7 && t.get_int(1, hash("collide"), 1) == 1);
    CHECK(t.get_hash(0, hash("components")) == hash("PlatformerController CameraFollow"));
    CHECK(t.get_hash(1, hash("components")) == hash("Pickup"));
}

PHX_TEST(sprite_collider_refuses_open_and_externally_changed_prefabs) {
    const std::string path = "build/e_collider_write_conflict.json";
    const std::string before = R"({"struct":"Prefab","fields":[{"name":"type","type":"str8"},
        {"name":"sprite","type":"str8"},{"name":"w","type":"u8"},{"name":"collide","type":"i8"}],
        "records":[{"type":"hero","sprite":"hero","w":7}]})";
    CHECK(write_file(path, before));
    SpriteColliderDoc d;
    CHECK(!d.load(path, "hero", "hero", Access::None));
    const bool loaded = d.load(path, "hero", "hero", Access::Read);
    CHECK(loaded);
    if (!loaded) return;
    CHECK(!d.size.enabled);  // omitted collide cell in an existing numeric column is zero
    d.resize(4, 8);
    CHECK(!d.save(Access::Read, false));
    CHECK(!d.save(Access::Write, true));
    std::string contents;
    CHECK(read_text(path, contents) && contents == before);
    std::string changed = before;
    changed[changed.rfind('7')] = '5';
    std::error_code ec;
    const auto stamp = pfs::last_write_time(path, ec);
    CHECK(!ec && write_file(path, changed));
    pfs::last_write_time(path, stamp, ec);  // even without a distinguishable timestamp change
    CHECK(!ec && !d.save(Access::Write, false) && d.dirty());
    CHECK(read_text(path, contents) && contents == changed);
}

// =============================================================================================
// TmapDoc (new operations) — re-read by the bake's tiled_load
// =============================================================================================
PHX_TEST(tmapdoc_tileset_image_layers_resize) {
    using phxtool::TmapDoc;
    TmapDoc d = TmapDoc::blank(4, 3, 8, 8, "tiles");
    d.tileset_image = "../art/tiles.png";
    d.tileset_cols = 4; d.tileset_count = 8; d.tileset_img_w = 32; d.tileset_img_h = 16;
    d.add_layer("front");
    d.rename_layer(0, "sky");
    d.set_parallax(0, 0.25, 0.5);
    d.set_tile(1, 3, 2, 5);
    d.add_spawn("coin", 24, 16);
    CHECK(d.move_layer(0, 1) && d.layer_names[1] == "sky" && d.layer_parallax[1].first == 0.25);
    CHECK(!d.remove_layer(5));
    TmapDoc r;
    std::string err;
    CHECK(TmapDoc::load(d.save_tmj(), r, &err));
    CHECK(r.tileset_image == "../art/tiles.png" && r.tileset_cols == 4 && r.tileset_count == 8 && r.tileset == "tiles");
    CHECK(r.layer_names[1] == "sky" && r.layer_parallax[1].second == 0.5 && r.tile(0, 3, 2) == 5);
    phxtool::TiledMap tm;                                            // the bake still accepts it
    CHECK(phxtool::tiled_load(d.save_tmj(), tm, &err) && tm.tileset == "tiles" && tm.layers.size() == 2);
    // resize anchored bottom-right: old (3,2) -> (5,4); the spawn moves with it
    d.push_undo();
    d.resize(6, 5, 2, 2);
    CHECK(d.width == 6 && d.height == 5 && d.tile(0, 5, 4) == 5 && d.spawns[0].x == 40 && d.spawns[0].y == 32);
    CHECK(d.undo() && d.width == 4 && d.tile(0, 3, 2) == 5);        // resize is undoable
    d.resize(2, 2, 0, 0);                                            // shrink drops the far spawn
    CHECK(d.spawns.empty());
}

PHX_TEST(tmapdoc_stamps_spawns_usage) {
    using phxtool::TmapDoc;
    TmapDoc d = TmapDoc::blank(6, 4, 8, 8, "tiles");
    d.set_tile(0, 0, 0, 1); d.set_tile(0, 1, 0, 2); d.set_tile(0, 0, 1, 3);
    TmapDoc::Stamp st = d.copy_stamp(0, 1, 1, 0, 0);                 // either corner order
    CHECK(st.w == 2 && st.h == 2 && st.gids[0] == 1 && st.gids[1] == 2 && st.gids[2] == 3 && st.gids[3] == 0);
    CHECK_EQ(d.paint_stamp(0, 4, 2, st, true), 3);                  // the 0 cell is transparent
    CHECK(d.tile(0, 5, 2) == 2 && d.tile(0, 5, 3) == 0);
    CHECK_EQ(d.replace_gid(-1, 2, 7), 2);
    const std::vector<int> u = d.gid_usage(0);
    CHECK(u.size() == 8 && u[7] == 2 && u[1] == 2);
    d.add_spawn("coin", 16, 8);
    d.spawns.back().w = 16;
    CHECK(d.spawn_at(20, 10) == 0 && d.spawn_at(31, 10) == 0 && d.spawn_at(33, 10) == -1);
    d.move_spawn(0, 0, 0);
    CHECK(d.spawn_at(1, 1) == 0);
    d.spawns[0].name = "coin";
    CHECK(d.fresh_spawn_name("coin") == "coin2" && d.fresh_spawn_name("key") == "key");
    d.remove_spawn(0);
    CHECK(d.spawns.empty());
}

PHX_TEST(tile_collision_inherits_across_maps_and_clears_without_legacy_collision) {
    using namespace phx;
    using phxtool::TmapDoc;
    const std::string dir = "build/e_shared_tiles";
    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
    CHECK(!ec && std::filesystem::create_directories(dir + "/maps", ec));
    const std::string image = dir + "/atlas.png", sidecar = image + ".phxflags";
    const std::string path_a = dir + "/first.tmj", path_b = dir + "/maps/second.tmj";
    CHECK(PixelDoc::blank(16, 8, 0).save_png(image));
    const std::string map_b = R"({"width":1,"height":1,"tilewidth":8,"tileheight":8,
        "tilesets":[{"firstgid":31,"name":"atlas","image":"../atlas.png","tiles":[{"id":1,"class":"hazard"}]}],
        "layers":[{"type":"tilelayer","name":"main","data":[32]}]})";
    TmapDoc a = TmapDoc::blank(1, 1, 8, 8, "atlas"), b;
    a.tileset_image = "atlas.png";
    a.set_tile(0, 0, 0, 2);
    CHECK(a.save_file(path_a) && write_file(path_b, map_b));
    phxtool::BundleWriter bundle(2);
    CHECK(phxtool::build_tmj(bundle, path_a, "legacy_empty") &&
          phxtool::build_tmj(bundle, path_b, "legacy_embedded"));
    CHECK(a.sync_tileset_collision(sidecar) && TmapDoc::load(map_b, b) &&
          b.sync_tileset_collision(sidecar));
    CHECK(b.tile_flag(32) == kTileFlagHazard);

    a.set_tile_flag(2, kTileFlagOneWay);
    CHECK(a.save_file(path_a) && b.sync_tileset_collision(sidecar));
    CHECK(b.first_gid == 31 && b.tile(0, 0, 0) == 32 && b.tile_flag(32) == kTileFlagOneWay && b.tile_flag(31) == 0);
    phxtool::TiledMap mirror;
    std::string text;
    CHECK(read_text(path_a, text) && phxtool::tiled_load(text, mirror) &&
          mirror.tile_flags.size() == 3 && mirror.tile_flags[2] == kTileFlagOneWay);
    CHECK(phxtool::build_tmj(bundle, path_b, "inherited"));

    b.set_tile_flag(32, kTileFlagSolid); // unsaved conflicting edit in a second map
    a.push_undo();
    a.set_tile_flag(2, 0);
    CHECK(a.undo() && a.tile_flag(2) == kTileFlagOneWay);
    CHECK(a.redo() && a.has_tile_flags() && a.tile_flag(2) == 0);
    CHECK(a.save_file(path_a) && phxtool::build_tmj(bundle, path_b, "cleared"));
    std::string err;
    CHECK(!b.save_file(path_b, &err) && err.find("changed") != std::string::npos && b.dirty);
    CHECK(read_text(path_b, text) && text == map_b);
    CHECK(TmapDoc::load(map_b, b) && b.sync_tileset_collision(sidecar) &&
          b.has_tile_flags() && b.tile_flag(32) == 0);

    CHECK(write_file(sidecar, R"({"tilewidth":16,"tileheight":8,"flags":[1]})"));
    CHECK(!b.sync_tileset_collision(sidecar, &err) && err.find("grid") != std::string::npos);
    CHECK(!phxtool::build_tmj(bundle, path_b, "wrong_grid"));
    CHECK(write_file(sidecar, R"({"tilewidth":8,"tileheight":8,"flags":[1.5]})"));
    CHECK(!b.sync_tileset_collision(sidecar, &err) && err.find("mask at tile 0") != std::string::npos);

    struct CollisionGame final : Game {
        const std::string path;
        explicit CollisionGame(std::string p) : path(std::move(p)) {}
        void on_start(App& app) override {
            app.request_quit();
            auto cache = ResourceCache::create(app.mem().persistent());
            const bool mounted = cache && cache.val->mount(app.platform(), path.c_str()) == Status::Ok;
            CHECK(mounted);
            if (!mounted) return;
            auto expect = [&](const char* name, uint16_t index, uint8_t flags, bool has_table) {
                const auto result = cache.val->tilemap(fnv1a(name));
                CHECK(result.ok());
                if (!result.ok()) return;
                const TilemapView m = result.unwrap();
                TileGrid grid;
                grid.tiles = m.indices; grid.w = m.width; grid.h = m.height;
                grid.flags = m.tile_flags; grid.flag_count = m.tile_flag_count;
                CHECK(m.indices[0] == index && (m.tile_flags != nullptr) == has_table);
                CHECK_EQ(grid.flags_at(0, 0), flags);
            };
            expect("legacy_empty", 2, kTileSolid, false);
            expect("legacy_embedded", 32, kTileHazard, true);
            expect("inherited", 2, kTileOneWay, true);
            expect("cleared", 2, 0, true);
            cache.val->unmount_all(app.platform());
        }
    } game(dir + "/result.phxp");
    const bool baked = bundle.write(game.path);
    CHECK(baked);
    if (!baked) return;
    Config cfg = Config::from_defaults();
    cfg.width = 32; cfg.height = 16; cfg.total_ram = 8u << 20;
    cfg.max_entities = 16; cfg.frame_scratch = 64u << 10;
    App app(cfg);
    CHECK(app.run(&game) == 0);
}

// =============================================================================================
// BinDoc (new operations) — re-read by the bake's build_bin
// =============================================================================================
PHX_TEST(table_float_cells_show_decimals_without_losing_f32_precision) {
    phxtool::BinDoc table;
    CHECK(phxtool::BinDoc::blank("Tuning", {"speed:f32"}, table));
    table.add_record(0);
    CHECK(table.set_cell_text(0, 0, "3e+01") && table.cell_text(0, 0) == "30.0");
    CHECK(table.set_cell_text(0, 0, "-1e-4") && table.cell_text(0, 0) == "-0.0001");
    CHECK(table.set_cell_text(0, 0, "1e-20") && table.cell_text(0, 0).find('e') != std::string::npos);
    for (const char* value : {"-0.00010000001", "1.0000001", "999999.94", "3.4028234e38"}) {
        CHECK(table.set_cell_text(0, 0, value));
        phxtool::BinDoc reloaded;
        CHECK(phxtool::BinDoc::load(table.save_json(), reloaded));
        CHECK(float(reloaded.flt_cell(0, 0)) == float(table.flt_cell(0, 0)));
    }
}

PHX_TEST(console_summary_keeps_results_and_diagnostics_and_raw_keeps_details) {
    LogRing log;
    const char output[] =
        "$ make game-assets\n"
        "g++ -c src/game.cpp\n"
        "  + texture tiles 64x8\n"
        "src/game.cpp:2:4: warning: unused variable\n"
        "make[1]: *** [game] Interrupted\n"
        "== Build: stopped (exit 143) in 0.1 s ==\n"
        "== Bake assets: PASS (exit 0) in 0.2 s ==\n";
    log.feed(output, sizeof(output) - 1);
    std::vector<std::string> summary, raw;
    for (size_t i = 0; i < log.size(); ++i) {
        const auto& line = log.at(i);
        if (show_console_line(line, false)) summary.push_back(line.text);
        if (show_console_line(line, true)) raw.push_back(line.text);
    }
    CHECK(summary == std::vector<std::string>({
        "src/game.cpp:2:4: warning: unused variable", "make[1]: *** [game] Interrupted",
        "== Build: stopped (exit 143) in 0.1 s ==", "== Bake assets: PASS (exit 0) in 0.2 s =="}));
    CHECK(raw == std::vector<std::string>({
        "$ make game-assets", "g++ -c src/game.cpp", "  + texture tiles 64x8",
        "src/game.cpp:2:4: warning: unused variable", "make[1]: *** [game] Interrupted",
        "== Build: stopped (exit 143) in 0.1 s ==", "== Bake assets: PASS (exit 0) in 0.2 s =="}));
}

PHX_TEST(bindoc_typed_cells_and_schema_edits) {
    using phxtool::BinDoc;
    BinDoc d;
    std::string err;
    CHECK(BinDoc::blank("Enemy", { "type:str8", "hp:u8", "speed:f32" }, d, &err));
    d.add_record(size_t(-1));
    CHECK(d.set_cell_text(0, 0, "a-very-long-name"));               // clips to char[8] - 1
    CHECK(d.str_cell(0, 0) == "a-very-");
    CHECK(d.set_cell_text(0, 1, "300") && d.records[0][1] == 255);  // clamps to u8
    CHECK(d.set_cell_text(0, 1, "0x10") && d.records[0][1] == 16);
    CHECK(!d.set_cell_text(0, 1, "fast"));
    CHECK(d.set_cell_text(0, 2, "1.5") && d.flt_cell(0, 2) == 1.5);
    CHECK(d.cell_text(0, 2) == "1.5");
    CHECK(d.rename_field(1, "health") && !d.rename_field(1, "speed") && !d.rename_field(1, "2bad"));
    CHECK(d.move_field(2, -1) && d.fields[1].name == "speed" && d.flt_cell(0, 1) == 1.5);
    CHECK(d.set_field_type(1, "i16") && d.records[0][1] == 1);       // 1.5 -> integer
    CHECK(d.set_field_type(1, "str16") && d.str_cell(0, 1) == "1");
    d.push_undo();
    d.insert_record(0, false);
    CHECK(d.records.size() == 2 && d.str_cell(1, 0) == "a-very-");
    CHECK(d.move_record(0, 1) && d.str_cell(0, 0) == "a-very-");
    CHECK(d.undo() && d.records.size() == 1);
    CHECK(d.redo() && d.records.size() == 2);
    CHECK(BinDoc::valid_ident("_ok9") && !BinDoc::valid_ident("9no") && !BinDoc::valid_ident("a-b"));
    CHECK(d.fresh_field_name("health") == "health2");
}

PHX_TEST(bindoc_f32_round_trip_and_bake) {
    using phxtool::BinDoc;
    BinDoc d;
    std::string err;
    CHECK(BinDoc::blank("Tune", { "name:str16", "gravity:f32", "jumps:u8" }, d, &err));
    d.add_record(size_t(-1));
    d.set_cell_text(0, 0, "hero");
    d.set_cell_text(0, 1, "-9.81");
    d.set_cell_text(0, 2, "2");
    d.add_record(0);
    d.set_cell_text(1, 0, "hero");
    CHECK(d.duplicate_names().size() == 1 && d.duplicate_names()[0] == "hero");
    BinDoc r;
    CHECK(BinDoc::load(d.save_json(), r, &err));
    CHECK(float(r.flt_cell(0, 1)) == -9.81f && r.records[0][2] == 2);   // f32 survives (it was truncated before)
    CHECK(write_file("build/e_tune.json", d.save_json()));
    phxtool::BundleWriter w(2);
    CHECK(phxtool::build_bin(w, "build/e_tune.json", "e_tune", "build/e_tune.gen.h"));
    CHECK(r.name_field() == 0 && r.name_column().size() == 2);
}

// =============================================================================================
// project helpers + canvas math
// =============================================================================================
PHX_TEST(project_kinds_fuzzy_and_diagnostics) {
    CHECK(kind_for("a.png") == FileKind::Image && kind_for("x.sprdef") == FileKind::Sprite && kind_for("m.tmj") == FileKind::Map);
    CHECK(kind_for("t.json", "{\"struct\":\"A\",\"fields\":[],\"records\":[]}") == FileKind::Table);
    CHECK(kind_for("s.json", "{\"image\":\"a.png\",\"animations\":{}}") == FileKind::Sprite);
    CHECK(kind_for("p.json", "{\"a\":1}") == FileKind::Code && kind_for("Makefile") == FileKind::Code);
    CHECK(kind_for("README.md") == FileKind::Text && kind_for("b.phxp") == FileKind::Bundle);
    CHECK(fuzzy_score("rend", "engine/render/src/renderer.cpp") > fuzzy_score("rend", "docs/03-rendering-notes-and-more.md"));
    CHECK(fuzzy_score("xyz", "engine/render.cpp") < 0 && fuzzy_score("", "a") == 0);
    Diag dg;
    CHECK(parse_diag("tools/phxstudio/ed_map.cpp:12:5: error: expected ';'", dg) && dg.line == 12 && dg.col == 5 &&
          dg.severity == 2 && dg.file == "tools/phxstudio/ed_map.cpp" && dg.msg == "expected ';'");
    CHECK(parse_diag("a.h:7: warning: unused", dg) && dg.line == 7 && dg.col == 0 && dg.severity == 1);
    CHECK(parse_diag("x.cpp:3:1: fatal error: y.h: No such file", dg) && dg.severity == 2);
    CHECK(!parse_diag("make: *** [Makefile:12: studio] Error 1", dg) && !parse_diag("PASS 12 checks", dg));
    CHECK(code_template("engine/core/include/phx/core/foo.h").find("#ifndef ENGINE_CORE_INCLUDE_PHX_CORE_FOO_H") != std::string::npos);
    CHECK(stem_of("a/b/hero.sheet.png") == "hero.sheet" && dir_name("a/b/c.txt") == "a/b" && join_path("a", "b") == "a/b");
}

PHX_TEST(debug_console_shows_crash_and_links_source_frames) {
    for (const char* signal : {"Program received signal SIGSEGV, Segmentation fault.",
                               "Thread 2 \"game\" received signal SIGSEGV, Segmentation fault."})
        CHECK(show_console_line({signal, classify_line(signal)}, false));

    const std::string frame = "#12 0x123 in main () at /home/me/My Game/src/main.cpp:42";
    Diag dg;
    CHECK(parse_gdb_frame(frame, dg) && dg.file == "/home/me/My Game/src/main.cpp" && dg.line == 42 && dg.col == 0);
    CHECK(parse_gdb_frame("#0  crash () at C:/work/src/main.cpp:8", dg) &&
          dg.file == "C:/work/src/main.cpp" && dg.line == 8);
    CHECK(!parse_gdb_frame("#0  raise () from /usr/lib/libc.so.6", dg));
    CHECK(!parse_gdb_frame("#0  crash () at src/main.cpp:0", dg));
    CHECK(!parse_gdb_frame("#0  crash () at src/main.cpp:9999999999999", dg));
    CHECK(!parse_gdb_frame("# comment at src/main.cpp:8", dg));
}

PHX_TEST(project_file_tree) {
    namespace fs = std::filesystem;
    const std::string root = fs::absolute("build/e_tree").string();
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root + "/zeta/inner", ec);
    fs::create_directories(root + "/.git", ec);
    fs::create_directories(root + "/obj-pc-r0", ec);
    write_file(root + "/b.cpp", "x");
    write_file(root + "/a.png", "x");
    write_file(root + "/zeta/inner/t.json", "{\"struct\":\"T\",\"fields\":[{\"name\":\"a\",\"type\":\"u8\"}],\"records\":[]}");
    FileTree t;
    t.open(root);
    const auto rows = t.rows();
    CHECK(rows.size() == 3);                                        // .git + obj-* hidden
    CHECK(rows[0].node->name == "zeta" && rows[0].node->dir);       // folders first
    CHECK(rows[1].node->name == "a.png" && rows[1].node->kind == FileKind::Image);
    t.reveal("zeta/inner/t.json");
    const auto rows2 = t.rows();
    CHECK(rows2.size() == 5 && rows2[2].node->kind == FileKind::Table && rows2[2].depth == 2);
    const auto all = t.all_files();
    CHECK(all.size() == 3 && all[2] == "zeta/inner/t.json");
}

PHX_TEST(asset_source_matches_stem_and_editor_kind) {
    namespace fs = std::filesystem;
    const std::string root = fs::absolute("build/e_src").string();
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root + "/assets/sfx", ec);
    fs::create_directories(root + "/build/intermediate", ec);
    const std::string table = "{\"struct\":\"T\",\"fields\":[{\"name\":\"a\",\"type\":\"u8\"}],\"records\":[]}";
    const std::string sprite = "{\"image\":\"hero.png\",\"frame_w\":16,\"frame_h\":16,\"animations\":{}}";
    write_file(root + "/assets/hero.sprdef", "sheet hero.png\n");
    write_file(root + "/assets/hero.png", "x");
    write_file(root + "/build/hero.png", "x");                      // a staged copy
    write_file(root + "/hero.ppm", "x");                            // a screenshot
    write_file(root + "/assets/items.json", table);
    write_file(root + "/assets/boss.json", sprite);
    write_file(root + "/assets/level.tmj", "{}");
    write_file(root + "/assets/sfx/jump.wav", "x");
    FileTree t;
    t.open(root);
    const auto files = t.all_files();
    using V = std::vector<std::string>;
    CHECK(asset_source_candidates(files, root, "hero", FileKind::Image) == V({ "assets/hero.png", "build/hero.png" }));
    CHECK(asset_source_candidates(files, root, "hero", FileKind::Sprite) == V({ "assets/hero.sprdef" }));
    CHECK(asset_source_candidates(files, root, "boss", FileKind::Sprite) == V({ "assets/boss.json" }));   // JSON sidecar
    CHECK(asset_source_candidates(files, root, "items", FileKind::Table) == V({ "assets/items.json" }));
    CHECK(asset_source_candidates(files, root, "items", FileKind::Sprite).empty());                       // a table isn't a sprite
    CHECK(asset_source_candidates(files, root, "level", FileKind::Map) == V({ "assets/level.tmj" }));
    CHECK(asset_source_candidates(files, root, "jump", FileKind::Sound) == V({ "assets/sfx/jump.wav" }));
    CHECK(asset_source_candidates(files, root, "nope", FileKind::Image).empty());
}

PHX_TEST(canvas_zoom_math) {
    Canvas c;
    c.zoom = 4; c.ox = 100; c.oy = 50;
    CHECK(c.to_cx(100) == 0 && c.to_cx(103) == 0 && c.to_cx(104) == 1 && c.to_cx(99) == -1);
    const int cx = c.to_cx(140), cy = c.to_cy(90);
    c.zoom_at(140, 90, 8);                                          // the point under the pointer stays
    CHECK(c.zoom == 8 && c.to_cx(140) == cx && c.to_cy(90) == cy);
    CHECK(Canvas::step_zoom(4, 1) == 5 && Canvas::step_zoom(4, -1) == 3 &&
          Canvas::step_zoom(64, 1) == 64 && Canvas::step_zoom(1, -1) == .5);
    c.fit(twk::Rect{ 0, 0, 200, 100 }, 16, 8, 16);
    CHECK(c.zoom == 10 && c.fitted);                                // 16*(10+1) fits 184, 8*11 overflows 84
}

PHX_TEST(wide_canvases_paint_the_same_spot_after_reopen) {
    using namespace phx;
    struct PanelHost final : Host {
        Renderer& r;
        twk::Gui g;
        twk::Input in;
        const std::string dir = canon_path("build");
        explicit PanelHost(Renderer& renderer) : r(renderer) { g.init(r); }
        twk::Gui& gui() override { return g; }
        Renderer& renderer() override { return r; }
        const std::string& root() const override { return dir; }
        uint64_t ticks() const override { return g.frame; }
        void toast(const std::string&, Toast) override {}
        void modal(const std::string&, int, int, std::function<bool(twk::Gui&, twk::Rect)>) override {}
        bool modal_open() const override { return false; }

        void draw(DocView& view, int width = 640) {
            r.begin_frame(Camera2D{});
            g.begin(&r, nullptr, in, 640, 360);
            view.draw(*this, {0, 0, width, 360});
            g.end();
            r.end_frame();
            in.reset_frame();
        }
        void stroke(DocView& view, int y, uint32_t button) {
            in.mx = 470; in.my = y;
            in.held = in.pressed = button;
            draw(view);
            in.held = 0; in.released = button;
            draw(view);
        }
    };
    struct CanvasGame final : Game {
        void on_start(App& app) override {
            app.request_quit();
            PanelHost h(app.render());
            const std::string map_path = join_path(h.root(), "e_fit.tmj");
            auto map = phxtool::TmapDoc::blank(100, 4, 8, 8, "e_fit_tiles");
            auto view = make_map_view_new(h, map_path, map);
            h.draw(*view, 560);                         // initial layout before the workspace expands
            h.stroke(*view, 181, twk::kMouseL);         // rightmost tile, invisible at 1x
            CHECK(view->save(h, nullptr));
            view->release(h);
            CHECK(phxtool::TmapDoc::load(read_head(map_path, 65536), map) && map.tile(0, 99, 0) == 1);
            view = make_map_view(h, map_path, nullptr);
            CHECK(bool(view));
            if (!view) return;
            h.stroke(*view, 181, twk::kMouseR);
            CHECK(view->save(h, nullptr));
            view->release(h);
            CHECK(phxtool::TmapDoc::load(read_head(map_path, 65536), map) && map.tile(0, 99, 0) == 0);

            const std::string png = join_path(h.root(), "e_fit.png"), def = join_path(h.root(), "e_fit.sprdef");
            auto img = PixelDoc::blank(800, 16, 0);
            CHECK(img.save_png(png) && write_file(def, "sheet e_fit.png 16 16\nclip idle 0 50 8 1\n"));
            view = make_sprite_view(h, def, nullptr);
            CHECK(bool(view));
            if (!view) return;
            h.draw(*view, 560);
            h.stroke(*view, 158, twk::kMouseL);
            CHECK(view->save(h, nullptr));
            view->release(h);
            const auto painted = [](const PixelDoc& p) {
                return std::count_if(p.px.begin(), p.px.end(), [](uint32_t colour) { return px_a(colour) != 0; });
            };
            CHECK(PixelDoc::load_png(png, img) && painted(img) == 1 && px_a(img.get(796, 5)) != 0);
            view = make_sprite_view(h, def, nullptr);
            CHECK(bool(view));
            if (!view) return;
            h.stroke(*view, 158, twk::kMouseR);
            CHECK(view->save(h, nullptr));
            view->release(h);
            CHECK(PixelDoc::load_png(png, img) && painted(img) == 0);
        }
    } game;
    Config cfg = Config::from_defaults();
    cfg.title = "editors canvas fit"; cfg.width = 640; cfg.height = 360;
    cfg.total_ram = 16u << 20; cfg.frame_scratch = 64u << 10; cfg.max_entities = 16;
    App app(cfg);
    CHECK(app.run(&game) == 0);
}

// =============================================================================================
// game projects + the project boundary (projectdoc.h)
// =============================================================================================
PHX_TEST(projectdoc_parse_save_round_trip) {
    ProjectDoc p;
    std::string err;
    CHECK(ProjectDoc::parse("{ \"name\": \"Ember\", \"assets\": [\"art\", \"maps\"], \"bundles\": [\"build/e.phxp\"],"
                            " \"launches\": [ { \"label\": \"Play\", \"command\": \"make play\", \"needs\": [\"sdl2-config\"],"
                            " \"windowed\": true }, { \"label\": \"Test\", \"group\": \"test\", \"command\": \"make t\" } ] }",
                            "/tmp/ember", p, &err));
    CHECK(p.name == "Ember" && p.dir == "/tmp/ember" && p.assets.size() == 2 && p.source.size() == 1 && p.source[0] == "src");
    CHECK(p.launches.size() == 2 && p.launches[0].group == "play" && p.launches[0].windowed && p.launches[0].needs[0] == "sdl2-config");
    CHECK(p.launches[1].group == "test" && !p.launches[1].windowed);
    ProjectDoc r;
    CHECK(ProjectDoc::parse(p.to_json(), p.dir, r, &err) && r.name == "Ember" && r.bundles == p.bundles &&
          r.launches.size() == 2 && r.launches[1].command == "make t" && r.launches[0].windowed);
    CHECK(!ProjectDoc::parse("{ \"launches\": [ { \"label\": \"x\" } ] }", "/tmp/a", r, &err) && !err.empty());   // no command
    CHECK(!ProjectDoc::parse("[1]", "/tmp/a", r, &err));
    CHECK(ProjectDoc::parse("{}", "/tmp/untitled", r, &err) && r.name == "untitled");                           // folder name
    CHECK(project_slug("My Game 2!") == "my_game_2" && project_slug("") .empty());
}

PHX_TEST(named_collision_layers_round_trip_without_changing_masks) {
    ProjectDoc p, saved;
    CHECK(ProjectDoc::parse(R"({"collision_layers":["Player","","Door"]})", "/tmp/example", p));
    p.collision_layers[15] = "Hidden";
    CHECK(ProjectDoc::parse(p.to_json(), p.dir, saved));
    CHECK(saved.collision_layers[0] == "Player" && saved.collision_layers[1].empty() &&
          saved.collision_layers[2] == "Door" && saved.collision_layers[15] == "Hidden");
    CHECK(collision_bit_label(saved.collision_layers, 1) == "0x0002  Unnamed bit 1");
    CHECK(collision_bit_label(saved.collision_layers, 2) == "0x0004  Door");
    CHECK(collision_bit_label(saved.collision_layers, 15) == "0x8000  Hidden");
    CHECK(!ProjectDoc::parse(R"({"collision_layers":[5]})", p.dir, saved));
    const auto signed_mask = collision_store_bits(1, 0x8001, INT16_MIN, INT16_MAX);
    CHECK(signed_mask == -32767 && uint16_t(signed_mask) == 0x8001);
    CHECK(collision_store_bits(0x10203040, 0x8001, INT32_MIN, INT32_MAX) == 0x10208001);
    CHECK(collision_editable_bits(0, UINT8_MAX) == 0x00ff &&
          collision_store_bits(0, 0x8001, 0, UINT8_MAX) == 1);
}

PHX_TEST(access_policy_is_the_project_boundary) {
    namespace fs = std::filesystem;
    std::error_code ec;
    const std::string base = canon_path("build/e_access");
    fs::remove_all(base, ec);
    for (const char* d : { "engine/render/include/phx/render", "engine/render/src", "tools/phxstudio", "docs",
                           "tests", "examples/game/src", "examples/other" })
        fs::create_directories(base + "/" + d, ec);
    for (const char* f : { "engine/render/include/phx/render/renderer.h", "engine/render/src/renderer.cpp",
                           "tools/phxstudio/instructions.md", "tools/phxstudio/main.cpp", "docs/03-rendering.md",
                           "Makefile", "README.md", "examples/game/src/main.cpp", "examples/other/x.cpp" })
        write_file(base + "/" + f, "x");
    AccessPolicy pol;
    pol.engine_root = base;
    pol.project_dir = base + "/examples/game";
    CHECK(pol.access(base + "/examples/game/src/main.cpp") == Access::Write);
    CHECK(pol.access(base + "/examples/game/src/new_file.cpp") == Access::Write);                  // not yet on disk
    CHECK(pol.access(base + "/engine/render/include/phx/render/renderer.h") == Access::Read);      // public API
    CHECK(pol.access(base + "/docs/03-rendering.md") == Access::Read);
    CHECK(pol.access(base + "/tools/phxstudio/instructions.md") == Access::Read);
    CHECK(pol.access(base + "/README.md") == Access::Read);
    CHECK(pol.access(base + "/engine/render/src/renderer.cpp") == Access::None);                   // engine source
    CHECK(pol.access(base + "/tools/phxstudio/main.cpp") == Access::None);
    CHECK(pol.access(base + "/Makefile") == Access::None);
    CHECK(pol.access(base + "/examples/other/x.cpp") == Access::None);                              // another project
    CHECK(pol.access(base + "/examples/game/../../engine/render/src/renderer.cpp") == Access::None); // traversal
    CHECK(pol.access("/etc/passwd") == Access::None);
    fs::create_directory_symlink(base + "/engine/render/src", base + "/examples/game/src/engine_src", ec);
    if (!ec) CHECK(pol.access(base + "/examples/game/src/engine_src/renderer.cpp") == Access::None);   // symlink escape
    AccessPolicy none = pol;
    none.project_dir.clear();                                                                       // picker: nothing
    CHECK(none.access(base + "/examples/game/src/main.cpp") == Access::None);
    AccessPolicy dev = pol;
    dev.engine_dev = true;                                                                          // --engine-dev
    CHECK(dev.access(base + "/engine/render/src/renderer.cpp") == Access::Write);
    // where a project may live
    CHECK(pol.project_dir_problem(base + "/examples/game").empty());
    CHECK(pol.project_dir_problem("/tmp/elsewhere").empty());
    CHECK(!pol.project_dir_problem(base).empty());                                                  // the checkout itself
    CHECK(!pol.project_dir_problem(base + "/engine/render").empty());
    CHECK(!pol.project_dir_problem(base + "/tools").empty() && !pol.project_dir_problem(base + "/tests").empty());
    CHECK(!pol.project_dir_problem(fs::path(base).parent_path().string()).empty());                // contains the engine
    CHECK(path_within("/a/bc", "/a/b") == false && path_within("/a/b/c", "/a/b") && path_within("/a/b", "/a/b"));
}

PHX_TEST(asset_index_resolves_names_paths_and_spawn_overrides) {
    namespace fs = std::filesystem;
    const std::string root = canon_path("build/e_asset_index");
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root + "/art", ec);
    fs::create_directories(root + "/other", ec);
    CHECK(write_file(root + "/flow.json", R"({"records":[
        {"name":"stage","kind":"level","map":"hero","music":"jump","text":"portrait"},
        {"name":"intro","kind":"talk"}]})"));
    CHECK(write_file(root + "/prefabs.json", R"({"records":[
        {"type":"npc","sprite":"hero","Pickup_sound":"jump","Talk_conversation":"intro"}]})"));
    CHECK(write_file(root + "/hero.tmj", R"({
        "tilesets":[{"name":"tiles","image":"art/tiles.png"}],
        "layers":[{"type":"objectgroup","objects":[{"id":8,"class":"npc","properties":[
            {"name":"sprite","value":"frame"},{"name":"Checkpoint_sound","value":"jump"},
            {"name":"label","value":"portrait"}]}]}]})"));
    CHECK(write_file(root + "/dialogue.dlg", R"({
        "speakers":[{"name":"Guide","portrait":"portrait"}],"conversations":[{"name":"intro"}]})"));
    CHECK(write_file(root + "/art/hero.sprdef", "sheet frame.png 8 8\n"));
    CHECK(write_file(root + "/art/sidecar.json", R"({"image":"frame.png","animations":{}})"));
    for (const char* file : {"/art/frame.png", "/other/frame.png", "/art/portrait.png", "/art/tiles.png", "/jump.wav"})
        CHECK(write_file(root + file, "x"));
    AccessPolicy policy; policy.project_dir = root;
    const auto index = AssetIndex::scan(root, [&](const std::string& p) { return policy.access(p); });
    using Uses = std::vector<AssetUse>;
    CHECK(index.scan_error.empty());
    CHECK(index.used_by("hero.tmj") == Uses({{"flow.json", "map (stage)"}}));
    CHECK(index.used_by("art/hero.sprdef") == Uses({{"prefabs.json", "sprite (npc)"}}));
    CHECK(index.used_by("art/frame.png") == Uses({{"art/hero.sprdef", "sheet"}, {"art/sidecar.json", "image"},
                                                 {"hero.tmj", "spawn #8 sprite"}}));
    CHECK(index.used_by("other/frame.png") == Uses({{"hero.tmj", "spawn #8 sprite"}}));
    CHECK(index.used_by("art/portrait.png") == Uses({{"dialogue.dlg", "portrait (Guide)"}}));
    CHECK(index.used_by("art/tiles.png") == Uses({{"hero.tmj", "tileset image"}, {"hero.tmj", "tileset name"}}));
    CHECK(index.used_by("prefabs.json") == Uses({{"flow.json", "default prefab table (stage)"}, {"hero.tmj", "spawn #8 prefab"}}));
    CHECK(index.used_by("dialogue.dlg") == Uses({{"flow.json", "default dialogue asset (intro)"},
                                                {"flow.json", "dialogue (intro)"}, {"prefabs.json", "Talk_conversation (npc)"}}));
    CHECK(index.used_by("jump.wav") == Uses({{"flow.json", "music (stage)"}, {"hero.tmj", "spawn #8 Checkpoint_sound"},
                                             {"prefabs.json", "Pickup_sound (npc)"}}));
}

PHX_TEST(asset_operations_preserve_files_and_enforce_project_access) {
    namespace fs = std::filesystem;
    const std::string base = canon_path("build/e_asset_ops");
    const std::string root = base + "/project";
    const std::string outside = base + "/other/hero.png";
    const std::string staged = root + "/incoming/hero.png";
    const std::string imported = root + "/assets/hero.png";
    const std::string renamed = root + "/assets/hero2.png";
    std::error_code ec;
    fs::remove_all(base, ec);
    fs::create_directories(base + "/other", ec);
    fs::create_directories(root + "/incoming", ec);
    fs::create_directories(root + "/assets", ec);
    CHECK(write_file(outside, "outside"));
    CHECK(write_file(staged, "inside"));
    CHECK(write_file(root + "/assets/hero.sprdef", "sheet hero.png 8 8\n"));
    CHECK(write_file(base + "/other/hidden.json", R"({"records":[{"type":"outside","sprite":"hero"}]})"));
    AccessPolicy policy; policy.engine_root = base; policy.project_dir = root;
    const AssetAccess access = [&](const std::string& p) { return policy.access(p); };
    CHECK(!change_asset(access, AssetAction::Import, outside, imported).empty());
    CHECK(!change_asset(access, AssetAction::Import, staged, root + "/../other/escape.png").empty());
    CHECK(!change_asset(access, AssetAction::Rename, outside, imported).empty());
    CHECK(!change_asset(access, AssetAction::Delete, outside).empty());
    CHECK(!fs::exists(imported) && !fs::exists(base + "/other/escape.png") && read_head(outside) == "outside");
    fs::create_symlink(outside, root + "/assets/alias.png", ec);
    if (!ec) {
        const std::string alias = root + "/assets/alias.png";
        CHECK(!change_asset(access, AssetAction::Import, alias, imported).empty());
        CHECK(!change_asset(access, AssetAction::Import, staged, alias).empty());
        CHECK(!change_asset(access, AssetAction::Delete, alias).empty());
        CHECK(fs::is_symlink(alias) && read_head(outside) == "outside");
    }
    fs::create_directory_symlink(base + "/other", root + "/escape", ec);
    if (!ec) CHECK(!change_asset(access, AssetAction::Import, staged, root + "/escape/new.png").empty());
    fs::create_symlink(base + "/other/hidden.json", root + "/assets/hidden.json", ec);
    CHECK(change_asset(access, AssetAction::Import, staged, imported).empty());
    CHECK(read_head(imported) == "inside" && read_head(staged) == "inside");
    CHECK(!change_asset(access, AssetAction::Import, staged, imported).empty());
    CHECK(!change_asset(access, AssetAction::Rename, imported, staged).empty());
    CHECK(read_head(imported) == "inside" && read_head(staged) == "inside");
    CHECK(!change_asset(access, AssetAction::Rename, imported, root + "/assets/hero.wav").empty());
    const auto before = AssetIndex::scan(root, access);
    CHECK(before.used_by("assets/hero.png") == std::vector<AssetUse>({{"assets/hero.sprdef", "sheet"}}));
    CHECK(before.files.count({AssetKind::Table, "hidden"}) == 0);
    CHECK(change_asset(access, AssetAction::Rename, imported, renamed).empty());
    CHECK(!fs::exists(imported) && read_head(renamed) == "inside");
    CHECK(read_head(root + "/assets/hero.sprdef") == "sheet hero.png 8 8\n");
    CHECK(AssetIndex::scan(root, access).used_by("assets/hero2.png").empty());
    CHECK(change_asset(access, AssetAction::Delete, renamed).empty());
    CHECK(!fs::exists(renamed) && read_head(staged) == "inside" && read_head(outside) == "outside");
}

PHX_TEST(asset_problems_resolve_scoped_links_and_report_the_source) {
    namespace fs = std::filesystem;
    const std::string root = canon_path("build/e_asset_problems");
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root + "/assets", ec);
    CHECK(write_file(root + "/assets/flow.json", R"({"records":[
        {"name":"stage","kind":"level","next":"other","music":"missing_music"},
        {"name":"intro","kind":"talk"}]})"));
    CHECK(write_file(root + "/assets/other_flow.json", R"({"records":[{"name":"other","kind":"end"}]})"));
    CHECK(write_file(root + "/assets/level.tmj", R"({"layers":[{"type":"objectgroup","objects":[
        {"id":4,"class":"marker","properties":[{"name":"sprite","value":"missing_spawn_sprite"},
            {"name":"Exit_target","value":"other"},{"name":"Checkpoint_sound","value":"<none>"}]},
        {"id":5,"type":"npc"}]}]})"));
    CHECK(write_file(root + "/assets/prefabs.json", R"({"records":[
        {"type":"npc","sprite":"plain_png","Talk_conversation":"missing_talk","Pickup_sound":"missing_pickup"}]})"));
    CHECK(write_file(root + "/assets/plain_png.png", "x"));
    CHECK(write_file(root + "/assets/dialogue.dlg", R"({
        "speakers":[{"name":"Guide","portrait":"missing_portrait"}],
        "conversations":[
            {"name":"intro","nodes":[{"id":"start","speaker":"Implicit","text":"Hi","next":"end",
                "choices":[{"text":"Go","next":"lost"}]}]},
            {"name":"separate","nodes":[{"id":"lost","text":"This cannot resolve intro's link"}]}]})"));
    ProjectDoc project; project.dir = root;
    AccessPolicy policy; policy.project_dir = root;
    const auto index = AssetIndex::scan_project(project, [&](const std::string& p) { return policy.access(p); });
    auto has = [&](bool error, const char* file, const char* field, const char* message) {
        return std::any_of(index.problems.begin(), index.problems.end(), [&](const AssetProblem& p) {
            return p.error == error && p.from == AssetUse{file, field} && p.message.find(message) != std::string::npos;
        });
    };
    CHECK(index.problems.size() == 9);
    CHECK(has(true, "assets/flow.json", "next (stage)", "'other'"));
    CHECK(has(true, "assets/flow.json", "music (stage)", "'missing_music'"));
    CHECK(has(true, "assets/prefabs.json", "Talk_conversation (npc)", "'missing_talk'"));
    CHECK(has(true, "assets/prefabs.json", "Pickup_sound (npc)", "'missing_pickup'"));
    CHECK(has(true, "assets/level.tmj", "spawn #4 sprite", "'missing_spawn_sprite'"));
    CHECK(has(true, "assets/level.tmj", "spawn #4 Exit_target", "'other'"));
    CHECK(has(true, "assets/dialogue.dlg", "portrait (Guide)", "'missing_portrait'"));
    CHECK(has(true, "assets/dialogue.dlg", "", "choice 1: next 'lost'"));
    CHECK(has(false, "assets/level.tmj", "spawn #4 prefab", "'marker'"));
    project.assets.push_back("missing_root");
    const auto failed_scan = AssetIndex::scan_project(project, [&](const std::string& p) { return policy.access(p); });
    CHECK(std::any_of(failed_scan.problems.begin(), failed_scan.problems.end(), [](const AssetProblem& p) {
        return p.error && p.from.file == ProjectDoc::kFile && p.message.find("missing_root") != std::string::npos;
    }));
}

PHX_TEST(project_launch_command_and_discovery) {
    ProjectLaunch l;
    l.label = "Play"; l.command = "make -C \"$PHX_ROOT\" play PROJECT=\"$PHX_PROJECT\"";
    const std::string c = launch_shell_command(l, "/src/phosphorus", "/games/it's mine");
    CHECK(c.find("export PHX_ROOT='/src/phosphorus' PHX_PROJECT='/games/it'\\''s mine'") == 0);
    CHECK(c.find("cd '/games/it'\\''s mine' && make -C") != std::string::npos);
    namespace fs = std::filesystem;
    std::error_code ec;
    const std::string base = canon_path("build/e_disc");
    fs::remove_all(base, ec);
    fs::create_directories(base + "/examples/a", ec);
    fs::create_directories(base + "/examples/b", ec);
    write_file(base + "/examples/a/phxproject.json", "{ \"name\": \"A\" }");
    const std::vector<std::string> found = discover_projects(base);
    CHECK(found.size() == 1 && found[0] == base + "/examples/a");
    CHECK(ProjectDoc::is_project_dir(base + "/examples/a") && !ProjectDoc::is_project_dir(base + "/examples/b"));
    const std::vector<ProjectLaunch> std_l = ProjectDoc::standard_launches();
    CHECK(std_l.size() == 11 && std_l[0].windowed && std_l[0].command.find("play PROJECT=") != std::string::npos &&
          std_l[5].label == "Export for PC" && std_l[5].command.find("game-export PROJECT=") != std::string::npos &&
          std_l[5].command.find("EXPORT=pc") != std::string::npos && std_l[8].label == "Measure budgets" &&
          std_l[8].command.find("project-budget PROJECT=") != std::string::npos);
    CHECK(std_l[3].group == "console" && std_l[3].command.find("play-gba PROJECT=") != std::string::npos &&
          std_l[4].group == "console" && std_l[4].command.find("play-psp PROJECT=") != std::string::npos);
}

PHX_TEST(flow_choices_offer_typed_bake_names_and_live_screen_names) {
    phxtool::BinDoc flow;
    CHECK(phxtool::BinDoc::blank("Screen", {"name:str16", "kind:str8", "map:str8", "next:str16",
                                            "music:str16", "dialogue:str16", "text:str64"}, flow));
    flow.add_record(0);
    flow.set_str(0, 0, "new_screen");
    namespace fs = std::filesystem;
    const std::string root = canon_path("build/e_flow_choices");
    std::error_code ec;
    fs::create_directories(root + "/assets", ec);
    CHECK(write_file(root + "/phxproject.json", R"({"name":"Choices","assets":["assets"]})"));
    CHECK(write_file(root + "/assets/dialogue.dlg", R"({"conversations":[{"name":"greeting"}]})"));
    const std::vector<std::string> files{"assets/stage.tmj", "assets/too_long_to_fit.tmj", "assets/tile_art.png",
                                         "incoming/not_staged.tmj", "assets/theme.song", "assets/theme.wav", "assets/dialogue.dlg"};
    const auto names = [&](FlowChoice kind) {
        const auto access = [&](const std::string& p) { return path_within(p, root) ? Access::Write : Access::None; };
        return flow_asset_names(kind, root, files, access);
    };
    using List = std::vector<std::string>;
    CHECK(is_flow_table(flow, "story.json"));
    CHECK(flow_choices(flow, 1) == List({"title", "level", "talk", "end"}));
    CHECK(flow_choices(flow, 2, names(FlowChoice::Map)) == List({"", "stage"}));
    CHECK(flow_choices(flow, 3) == List({"", "new_screen"}));
    flow.set_str(0, 0, "renamed");
    CHECK(flow_choices(flow, 3) == List({"", "renamed"}));
    CHECK(flow_choices(flow, 4, names(FlowChoice::Music)) == List({"", "theme"}));
    CHECK(flow_choices(flow, 5, names(FlowChoice::Dialogue)) == List({"", "greeting"}));
    CHECK(flow_choices(flow, 6).empty());
    phxtool::BinDoc inventory;
    CHECK(phxtool::BinDoc::blank("Inventory", {"name:str16", "kind:str8", "price:u16"}, inventory));
    CHECK(!is_flow_table(inventory, "inventory.json"));
}

PHX_TEST(map_editor_draws_spawns_as_their_prefab_sprites) {
    namespace fs = std::filesystem;
    std::error_code ec;
    const std::string dir = canon_path("build/e_spawnart");
    fs::remove_all(dir, ec);
    std::string err;
    CHECK(create_project(dir, "Art Check", &err));
    std::vector<std::string> files;                          // root-relative, like the Studio's list
    for (fs::recursive_directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
        if (it->is_regular_file(ec)) files.push_back(fs::relative(it->path(), dir, ec).generic_string());
    const std::map<std::string, SpawnArt> art = resolve_spawn_art(dir, files);
    CHECK(art.size() == 5 && art.count("player") && art.count("coin") && art.count("slime") && art.count("door") && art.count("sign"));
    if (art.count("door")) CHECK(art.at("door").w == 16 && art.at("door").h == 16);   // a plain PNG: the whole image
    if (art.count("player")) {
        const SpawnArt& p = art.at("player");                // hero.sprdef: 16x16 frames, "idle" starts at 0
        CHECK(p.sheet == dir + "/assets/hero.png" && p.sx == 0 && p.sy == 0 && p.w == 16 && p.h == 16);
    }
    if (art.count("coin")) CHECK(art.at("coin").sheet == dir + "/assets/coin.png" && art.at("coin").w == 8);
    // a prefab whose sprite is a plain PNG draws the whole image; a type with no sprite has no art
    const std::string pj = "{ \"struct\":\"P\", \"fields\":[{\"name\":\"type\",\"type\":\"str16\"},{\"name\":\"sprite\",\"type\":\"str16\"}],"
                           " \"records\":[{\"type\":\"crate\",\"sprite\":\"tiles\"},{\"type\":\"ghost\",\"sprite\":\"\"}] }";
    if (FILE* f = std::fopen((dir + "/assets/more.json").c_str(), "wb")) { std::fwrite(pj.data(), 1, pj.size(), f); std::fclose(f); }
    files.push_back("assets/more.json");
    const std::map<std::string, SpawnArt> art2 = resolve_spawn_art(dir, files);
    CHECK(art2.count("crate") && art2.at("crate").w == 64 && art2.at("crate").h == 8 && !art2.count("ghost"));
}

namespace {

struct InspectorHost final : Host {
    phx::Renderer& r;
    twk::Gui g;
    twk::Input in;
    std::string dir;
    InspectorHost(phx::Renderer& renderer, const std::string& root) : r(renderer), dir(root) { g.init(r); }
    twk::Gui& gui() override { return g; }
    phx::Renderer& renderer() override { return r; }
    const std::string& root() const override { return dir; }
    uint64_t ticks() const override { return g.frame; }
    void toast(const std::string&, Toast) override {}
    void modal(const std::string&, int, int, std::function<bool(twk::Gui&, Rect)>) override {}
    bool modal_open() const override { return false; }
    std::vector<std::string> files_with(const std::vector<std::string>&) override { return {"assets/prefabs.json"}; }

    void draw(DocView& view) {
        r.begin_frame(phx::Camera2D{});
        g.begin(&r, nullptr, in, 640, 360);
        view.draw(*this, {0, 0, 640, 360});
        g.end();
        r.end_frame();
        in.reset_frame();
    }
    void click(DocView& view, int x, int y) {
        in.mx = x; in.my = y;
        in.held = in.pressed = twk::kMouseL;
        draw(view);
        in.held = 0; in.released = twk::kMouseL;
        draw(view);
    }
    void enter(DocView& view, const char* text) {
        in.text = text;
        in.keys.push_back({PHX_KEY_ENTER, 0});
        draw(view);
    }
};

template <class F>
void run_inspector_test(const char* schema, const char* prefabs, const F& run) {
    namespace fs = std::filesystem;
    using namespace phx;
    const fs::path dir = fs::temp_directory_path() /
                        ("phx-inspector-" + std::to_string(std::random_device{}()));
    std::error_code ec;
    const bool made = fs::create_directory(dir, ec);
    CHECK(made);
    if (!made) return;
    const std::string root = dir.generic_string();
    const bool ready = fs::create_directory(dir / "build", ec) && fs::create_directory(dir / "assets", ec) &&
                       (!schema || write_file(root + "/build/components.json", schema)) &&
                       write_file(root + "/assets/prefabs.json", prefabs);
    CHECK(ready);
    if (ready) {
        struct InspectorGame final : Game {
            const std::string& root;
            const F& run;
            InspectorGame(const std::string& path, const F& callback) : root(path), run(callback) {}
            void on_start(App& app) override {
                app.request_quit();
                InspectorHost h(app.render(), root);
                run(h);
            }
        } game(root, run);
        Config cfg = Config::from_defaults();
        cfg.width = 640; cfg.height = 360;
        cfg.total_ram = 16u << 20; cfg.frame_scratch = 1u << 20;
        App app(cfg);
        CHECK(app.run(&game) == 0);
    }
    fs::remove_all(dir, ec);
    CHECK(!ec);
}

} // namespace

PHX_TEST(prefab_inspector_uses_stock_components_until_the_project_exports_its_own) {
    run_inspector_test(nullptr,
        R"({"struct":"Prefab","fields":[{"name":"type","type":"str16"}],"records":[{"type":"player"}]})",
        [](InspectorHost& h) {
            const std::string path = join_path(h.root(), "assets/prefabs.json");
            auto view = make_table_view(h, path, nullptr);
            CHECK(bool(view));
            if (!view) return;

            ComponentSchemaCache cache;
            const auto& stock = cache.get(h);
            CHECK(stock.comps.size() == 8 && stock.find("Patrol") && stock.find("Talk") && !stock.find("EditorTuning"));
            const auto* controller = stock.find("PlatformerController");
            CHECK(controller && controller->fields.size() == 6 && controller->fields[2].hash_default);
            h.click(*view, 500, 38);  // attach PlatformerController without having built the game
            CHECK(view->dirty() && view->save(h, nullptr));
            phxtool::BinDoc d;
            CHECK(phxtool::BinDoc::load(read_head(path, 65536), d));
            CHECK(record_has_component(d, 0, "PlatformerController"));
            CHECK(d.cell_text(0, component_field_index(d, "PlatformerController_speed")) ==
                  phxtool::BinDoc::fmt_float(phx::s_to_double(phx::PlatformerController{}.speed)));

            CHECK(write_file(join_path(h.root(), "build/components.json"),
                R"({"components":[{"name":"Health","fields":[{"name":"hp","type":"i16","default":3}]}]})"));
            for (int i = 0; i < 30; ++i) h.draw(*view);
            const auto& project = cache.get(h);
            CHECK(project.comps.size() == 1 && project.find("Health") && !project.find("PlatformerController"));
            h.click(*view, 500, 38);  // same open inspector now offers Health, not the stock list
            CHECK(view->save(h, nullptr) && phxtool::BinDoc::load(read_head(path, 65536), d));
            CHECK(record_has_component(d, 0, "PlatformerController") && record_has_component(d, 0, "Health"));
            CHECK(d.cell_text(0, component_field_index(d, "Health_hp")) == "3");
        });
}

PHX_TEST(prefab_inspector_edits_missing_columns_and_resets_inline) {
    run_inspector_test(R"({"components":[{"name":"Health","fields":[{"name":"hp","type":"i16","default":3}]}]})",
        R"({"struct":"Prefab","fields":[{"name":"type","type":"str16"},{"name":"components","type":"str64"}],
            "records":[{"type":"player","components":"Health"},{"type":"other","components":"Health"},{"type":"empty"}]})",
        [](InspectorHost& h) {
            const std::string path = join_path(h.root(), "assets/prefabs.json");
            auto view = make_table_view(h, path, nullptr);
            CHECK(bool(view));
            if (!view) return;
            h.click(*view, 575, 54);  // Health > hp: missing column, C++ default of 3
            CHECK(h.g.text_focus() && h.g.edit().buf == "3");
            h.enter(*view, "4");
            CHECK(view->dirty() && view->save(h, nullptr));
            phxtool::BinDoc d;
            CHECK(phxtool::BinDoc::load(read_head(path, 65536), d));
            const size_t column = component_field_index(d, "Health_hp");
            CHECK(d.cell_text(0, column) == "4" && d.cell_text(1, column) == "3" && !d.has_cell(2, column));
            h.click(*view, 629, 54);  // reset
            CHECK(view->save(h, nullptr) && phxtool::BinDoc::load(read_head(path, 65536), d));
            CHECK(d.cell_text(0, column) == "3");
            CHECK(view->undo() && view->save(h, nullptr) && phxtool::BinDoc::load(read_head(path, 65536), d));
            CHECK(d.cell_text(0, column) == "4");
        });
}

PHX_TEST(map_inspector_authors_reflected_spawn_properties_by_name) {
    run_inspector_test(
        R"({"components":[{"name":"Stompable","fields":[{"name":"bounce","type":"scalar","default":160},
             {"name":"score","type":"i16","default":10},{"name":"sound","type":"hash","has_default":false}]}]})",
        R"({"struct":"Prefab","fields":[{"name":"type","type":"str16"},{"name":"components","type":"str64"},
             {"name":"Stompable_score","type":"i16"}],
             "records":[{"type":"ember","components":"Stompable","Stompable_score":12}]})",
        [](InspectorHost& h) {
            const std::string path = join_path(h.root(), "assets/level.tmj");
            auto map = phxtool::TmapDoc::blank(4, 2, 8, 8, "tiles");
            map.add_spawn("ember", 4, 4);
            map.set_prop(0, "custom", "string", "keep");
            auto view = make_map_view_new(h, path, map);
            h.click(*view, 592, 7);  // Spawns
            h.click(*view, 512, 40); // the ember row
            h.click(*view, 548, 197); // Stompable_score value, inherited from the prefab
            CHECK(h.g.text_focus() && h.g.edit().buf == "12");
            h.enter(*view, "25");
            h.click(*view, 548, 227);
            h.enter(*view, phx::kReflectedHashNone);
            CHECK(view->save(h, nullptr) && phxtool::TmapDoc::load(read_head(path, 65536), map));
            const std::vector<phxtool::TiledProp> overrides{
                {"custom", "string", "keep"}, {"Stompable_score", "int", "25"},
                {"Stompable_sound", "string", phx::kReflectedHashNone}};
            CHECK(map.spawns.size() == 1 && map.spawns[0].props == overrides);
            h.click(*view, 629, 197);
            h.click(*view, 629, 227);
            CHECK(view->save(h, nullptr) && phxtool::TmapDoc::load(read_head(path, 65536), map));
            CHECK(map.spawns.size() == 1 && map.spawns[0].props.size() == 1 && map.spawns[0].props[0] == overrides[0]);
            view->release(h);
        });
}

PHX_TEST(reflected_hash_schema_distinguishes_cpp_default_from_none) {
    const char* path = "build/e_hash_defaults.json";
    CompSchema schema;
    CHECK(phx::write_component_schema(path) && CompSchema::parse(read_head(path, 65536), schema));
    const auto* tuning = schema.find("EditorTuning");
    CHECK(tuning && tuning->fields.size() == 6);
    if (!tuning || tuning->fields.size() != 6) return;
    CHECK(tuning->fields[3].hash_default && !tuning->fields[4].hash_default);
    CHECK(tuning->fields[5].default_text() == "4294967295");
}

PHX_TEST(prefab_inspector_applies_reflected_components) {
    // what component_schema.cpp writes for a game's PHX_COMPONENTs
    const char* json = "{ \"components\": [\n"
                       "  { \"name\": \"Enemy\", \"size\": 8, \"fields\": [\n"
                       "    { \"name\": \"range\", \"type\": \"i16\", \"default\": 24 },\n"
                       "    { \"name\": \"speed\", \"type\": \"scalar\", \"default\": 1.5 },\n"
                       "    { \"name\": \"angry\", \"type\": \"bool\", \"default\": 1 },\n"
                       "    { \"name\": \"target\", \"type\": \"hash\", \"default\": 0 } ] },\n"
                       "  { \"name\": \"Coin\", \"size\": 2, \"fields\": [ { \"name\": \"value\", \"type\": \"i16\", \"default\": 1 } ] } ] }";
    CompSchema s;
    CHECK(CompSchema::parse(json, s) && s.comps.size() == 2 && s.find("Enemy") && s.find("Enemy")->fields.size() == 4);
    CHECK(s.find("Enemy")->fields[1].type == "scalar" && s.find("Enemy")->fields[1].def == 1.5 && !s.find("Nope"));
    CHECK(!CompSchema::parse("{}", s) && !CompSchema::parse("nope", s));
    CompSchema::parse(json, s);
    CHECK(comp_column_type("scalar") == "f32" && comp_column_type("hash") == "str16" && comp_column_type("bool") == "u8" &&
          comp_column_type("i16") == "i16");
    CHECK(split_components(" Enemy,Coin  X ").size() == 3 && split_components("").empty());

    phxtool::BinDoc d;
    CHECK(phxtool::BinDoc::load("{ \"struct\":\"Prefab\", \"fields\":[{\"name\":\"type\",\"type\":\"str16\"}],"
                                " \"records\":[{\"type\":\"enemy\"},{\"type\":\"coin\"}] }", d));
    const CompSchema::Comp& enemy = *s.find("Enemy");
    CHECK(set_record_component(d, 0, enemy, true));                   // adds `components` + 4 typed columns
    CHECK(!set_record_component(d, 0, enemy, true));                  // already on: no change
    CHECK(d.fields.size() == 6 && components_field(d) == 1 && d.str_cell(0, 1) == "Enemy");
    CHECK(d.fields[2].name == "Enemy_range" && d.fields[2].type == "i16" && d.records[0][2] == 24);
    CHECK(d.fields[3].type == "f32" && d.flt_cell(0, 3) == 1.5 && d.fields[4].type == "u8" && d.records[0][4] == 1);
    CHECK(d.fields[5].name == "Enemy_target" && d.fields[5].type == "str16");
    CHECK(!d.has_cell(1, 2) && !record_has_component(d, 1, "Enemy"));
    CHECK(set_record_component(d, 0, *s.find("Coin"), true) && d.str_cell(0, 1) == "Enemy Coin" && d.fields.size() == 7);
    CHECK(set_record_component(d, 0, enemy, false) && d.str_cell(0, 1) == "Coin" && d.fields.size() == 7);  // columns stay
    CHECK(!set_record_component(d, 1, enemy, false));                 // not on: no change
    // the result still bakes through phxbin's own dialect
    phxtool::BinDoc back;
    CHECK(phxtool::BinDoc::load(d.save_json(), back) && back.fields.size() == 7 && back.str_cell(0, 1) == "Coin");
}

PHX_TEST(prefab_toggle_preserves_defaults_and_overrides_in_baked_level) {
    using namespace phx;
    const char* schema_path = "build/e_toggle_components.json";
    const char* table_path = "build/e_toggle_prefabs.json";
    const char* map_path = "build/e_toggle_level.tmj";
    const char* tiles_path = "build/e_toggle_tiles.png";
    const char* bundle_path = "build/e_toggle.phxp";
    CompSchema schema;
    CHECK(write_component_schema(schema_path) && CompSchema::parse(read_head(schema_path, 65536), schema));
    const auto* patrol = schema.find("Patrol");
    const auto* tuning = schema.find("EditorTuning");
    CHECK(patrol && tuning);
    if (!patrol || !tuning) return;

    phxtool::BinDoc doc;
    CHECK(phxtool::BinDoc::load(R"({"struct":"Prefab","fields":[{"name":"type","type":"str16"},
        {"name":"components","type":"str64"},{"name":"Patrol_range","type":"i16"},
        {"name":"EditorTuning_delay","type":"i16"},{"name":"EditorTuning_target","type":"str16"}],"records":[
        {"type":"a","components":"Patrol EditorTuning","Patrol_range":24,"EditorTuning_delay":0,"EditorTuning_target":"dock"},
        {"type":"b"},{"type":"c"}]})", doc));
    CHECK(set_record_component(doc, 1, *patrol, true));
    CHECK(set_record_component(doc, 1, *tuning, true));
    const auto field = [&](const char* name) {
        return size_t(std::find_if(doc.fields.begin(), doc.fields.end(),
                                   [&](const auto& f) { return f.name == name; }) - doc.fields.begin());
    };
    CHECK(doc.cell_text(1, field("EditorTuning_delay")) == "6");  // existing column, unconfigured cell
    CHECK(doc.set_cell_text(1, field("Patrol_speed"), "12"));
    CHECK(doc.set_cell_text(1, field("EditorTuning_delay"), "0"));
    CHECK(doc.set_cell_text(1, field("EditorTuning_target"), kReflectedHashNone));
    CHECK(set_record_component(doc, 1, *patrol, false));
    CHECK(set_record_component(doc, 1, *tuning, false));
    CHECK(phxtool::BinDoc::load(doc.save_json(), doc));
    CHECK(doc.cell_text(2, field("Patrol_speed")).empty() &&
          doc.cell_text(2, field("EditorTuning_enabled")).empty());
    CHECK(set_record_component(doc, 1, *patrol, true));
    CHECK(set_record_component(doc, 1, *tuning, true));

    auto map = phxtool::TmapDoc::blank(4, 2, 8, 8, "tiles");
    map.add_spawn("a", 4, 4);
    map.add_spawn("b", 20, 4);
    map.add_spawn("c", 28, 4);
    map.set_prop(0, "body", "int", "1");
    map.add_spawn("a", 12, 4);
    map.spawns[3].name = "clear_target";
    map.set_prop(3, "EditorTuning_target", "string", kReflectedHashNone);
    map.add_spawn("b", 12, 12);
    map.spawns[4].name = "named_target";
    map.set_prop(4, "EditorTuning_target", "string", "none");  // ordinary names aren't reserved
    map.add_spawn("default", 20, 12);
    map.set_prop(5, "components", "string", "EditorTuning");   // no prefab row/hash override
    phxtool::BundleWriter writer(2);
    const bool baked = doc.save_file(table_path) && map.save_file(map_path) &&
                       PixelDoc::blank(8, 8, 0xff0000ffu).save_png(tiles_path) &&
                       phxtool::build_png(writer, tiles_path, "tiles") &&
                       phxtool::build_tmj(writer, map_path, "level") &&
                       phxtool::build_bin(writer, table_path, "prefabs") && writer.write(bundle_path);
    CHECK(baked);
    if (!baked) return;

    struct PrefabGame final : Game {
        const char* bundle;
        explicit PrefabGame(const char* path) : bundle(path) {}
        void on_start(App& app) override {
            app.request_quit();
            auto cache = ResourceCache::create(app.mem().persistent());
            const bool mounted = cache && cache.val->mount(app.platform(), bundle) == Status::Ok;
            CHECK(mounted);
            if (!mounted) return;
            phx::Level level;
            PhysicsWorld physics;
            const auto status = level.load(app, *cache.val, &physics);
            CHECK(status == Status::Ok);
            if (status == Status::Ok) {
                auto& world = app.world();
                const auto a = level.find(world, "a"_hash), b = level.find(world, "b"_hash), c = level.find(world, "c"_hash);
                CHECK(a != ecs::kInvalid && b != ecs::kInvalid && c != ecs::kInvalid);
                const auto* ap = world.get<Patrol>(a);
                const auto* bp = world.get<Patrol>(b);
                const auto* at = world.get<EditorTuning>(a);
                const auto* bt = world.get<EditorTuning>(b);
                CHECK(ap && ap->speed == Patrol{}.speed && ap->range == 24);
                CHECK(at && at->strength == EditorTuning{}.strength && at->enabled && at->delay == 0);
                CHECK(bp && bp->speed == s_from_int(12) && bp->range == Patrol{}.range);
                CHECK(bt && bt->strength == EditorTuning{}.strength && bt->enabled && bt->delay == 0);
                CHECK(at && at->target == "dock"_hash && at->optional == 0 && at->mask == UINT32_MAX);
                CHECK(bt && bt->target == 0);
                const auto* cleared = world.get<EditorTuning>(level.find_named(world, "clear_target"_hash));
                const auto* named = world.get<EditorTuning>(level.find_named(world, "named_target"_hash));
                const auto* fallback = world.get<EditorTuning>(level.find(world, "default"_hash));
                CHECK(cleared && cleared->target == 0);
                CHECK(named && named->target == "none"_hash);
                CHECK(fallback && fallback->target == EditorTuning{}.target);
                CHECK(!world.has<Patrol>(c) && !world.has<EditorTuning>(c));
                Behaviours behaviours;
                behaviours.start(app, level, *cache.val, physics);
                behaviours.update(app, s_from_q16(1092));  // one 60 Hz step
                const auto* body = world.get<Body>(a);
                CHECK(body && body->vel.x == Patrol{}.speed);
                level.unload(app);
            }
            cache.val->unmount_all(app.platform());
        }
    } game(bundle_path);
    Config cfg = Config::from_defaults();
    cfg.title = "editors prefab toggle"; cfg.width = 32; cfg.height = 16;
    cfg.total_ram = 8u << 20; cfg.frame_scratch = 64u << 10; cfg.max_entities = 16;
    App app(cfg);
    CHECK(app.run(&game) == 0);
}

PHX_TEST(budget_card_warns_only_above_eighty_percent_and_keeps_failed_stores) {
    using Severity = phxstudio::Level;
    BudgetReport report;
    const auto severity = [&](uint64_t used) {
        report.arena_used = used;
        return budget_lines("gba", report, {}).front().level;
    };
    // Audit measurements are still readable even without the extended ECS data.
    CHECK(BudgetReport::parse(R"({"budget":1,"target":"gba","arena":{"used":156312,"capacity":163488}})", report));
    if (!report.ok) return;
    const auto old = budget_lines("gba", report, {});
    CHECK(old.front().level == Severity::Close && old.front().note.find("above 80%") != std::string::npos);
    CHECK(report.stores.empty());
    report.arena_cap = 1000;
    CHECK(severity(799) == Severity::Ok);
    CHECK(severity(800) == Severity::Ok);
    CHECK(severity(801) == Severity::Close);
    CHECK(severity(1001) == Severity::Over);

    CHECK(BudgetReport::parse(R"({"budget":1,"target":"gba","arena":{"used":650,"capacity":1000},
        "ecs":{"stores":[{"name":"Player","bytes":52},{"name":"Physics","bytes":164},
                        {"name":"game::Enemy","bytes":16,"failed":true}]}})", report));
    if (!report.ok) return;
    CHECK(report.stores.size() == 3);
    if (report.stores.size() == 3) {
        CHECK(report.stores[0].name == "game::Enemy" && report.stores[0].bytes == 16 && report.stores[0].failed);
        CHECK(report.stores[1].name == "Physics" && report.stores[1].bytes == 164 && !report.stores[1].failed);
        CHECK(report.stores[2].name == "Player" && report.stores[2].bytes == 52);
    }
    const auto failed = budget_lines("gba", report, {});
    CHECK(failed.front().level == Severity::Over && failed.front().note.find("allocation failed") != std::string::npos);
}

PHX_TEST(project_identity_and_build_configuration) {
    ProjectDoc p, renamed;
    std::string err;
    CHECK(ProjectDoc::parse(R"({"name":"Old Name","bundles":["build/old_name.phxp"]})", "/tmp/game", p, &err));
    CHECK(p.id == "old_name" && p.build == "generic");
    p.name = "New Display Name";
    CHECK(ProjectDoc::parse(p.to_json(), p.dir, renamed, &err));
    CHECK(renamed.name == p.name && renamed.id == "old_name");
    CHECK(ProjectDoc::parse(R"({"name":"Already Renamed","bundles":["build/old_name.phxp"]})", p.dir, renamed, &err));
    CHECK(renamed.id == "old_name");
    CHECK(ProjectDoc::parse(R"({"build":"custom","source":["src","tools"],"assets":[],"launches":[{"label":"Test","command":"make custom-test"}]})", p.dir, p, &err));
    CHECK(p.effective_launches().size() == 1);
    CHECK(ProjectDoc::parse(R"({"assets":[],"launches":[]})", p.dir, p, &err) && p.build == "custom");
    CHECK(ProjectDoc::parse(R"({"build":"generic","assets":[],"launches":[]})", p.dir, p, &err));
    CHECK(p.effective_launches().size() == ProjectDoc::standard_launches().size());
    CHECK(!ProjectDoc::parse(R"({"source":"src"})", "/tmp/game", p, &err));
    CHECK(!ProjectDoc::parse(R"({"source":["../outside"]})", "/tmp/game", p, &err));
    CHECK(!ProjectDoc::parse(R"({"id":"My Game"})", "/tmp/game", p, &err));
    CHECK(!ProjectDoc::parse(R"({"build":"unknown"})", "/tmp/game", p, &err));
}

PHX_TEST(new_project_defaults_outside_checkout_without_writing_until_create) {
    namespace fs = std::filesystem;
    const fs::path tmp = fs::temp_directory_path() /
                         ("phx-editors-new-location-" + std::to_string(std::random_device{}()));
    std::error_code ec;
    const bool made = fs::create_directory(tmp, ec);
    CHECK(made);
    if (!made) return;
    const fs::path home = tmp / "user", checkout = tmp / "checkout";
    CHECK(fs::create_directory(home, ec) && fs::create_directories(checkout / "engine", ec));
    const AccessPolicy policy{false, canon_path(checkout.string()), {}};
    const std::string location = default_project_parent(policy.engine_root, {home}, tmp);
    CHECK(location == canon_path((home / "Documents" / "Phosphorus").string()));
    CHECK(!fs::exists(home / "Documents"));
    CHECK(default_project_parent(policy.engine_root, {"relative", checkout}, tmp) ==
          canon_path((tmp / "Phosphorus").string()));
    CHECK(default_project_parent(policy.engine_root, {checkout}, checkout).empty());
    CHECK(!fs::exists(tmp / "Phosphorus"));

    std::string error;
    CHECK(new_project_destination(policy, "engine", "rejected", error).empty() && !error.empty());
    CHECK(new_project_destination(policy, {}, "rejected", error).empty() && !error.empty());
    CHECK(!fs::exists(checkout / "engine" / "rejected"));
#if !defined(_WIN32)
    fs::create_directory_symlink(checkout / "engine", home / "linked", ec);
    CHECK(!ec);
    if (!ec) CHECK(new_project_destination(policy, (home / "linked").string(), "rejected", error).empty());
#endif
    const std::string dir = new_project_destination(policy, location, "my_game", error);
    CHECK(!dir.empty() && error.empty() && create_project(dir, "My Game", &error));
    CHECK(ProjectDoc::is_project_dir((home / "Documents" / "Phosphorus" / "my_game").string()));
    fs::remove_all(tmp, ec);
    CHECK(!ec);
}

PHX_TEST(new_project_folder_picker_browses_nearest_existing_parent_and_only_directories) {
    namespace fs = std::filesystem;
    const fs::path tmp = fs::temp_directory_path() /
                         ("phx-editors-folder-picker-" + std::to_string(std::random_device{}()));
    std::error_code ec;
    const bool made = fs::create_directory(tmp, ec);
    CHECK(made);
    if (!made) return;
    const fs::path location = tmp / "My Projects";
    CHECK(fs::create_directories(location / "zeta", ec) && fs::create_directory(location / "alpha", ec));
    CHECK(write_file((location / "file.txt").string(), "not a folder"));
    const fs::path typed = location / "not-yet-created" / "also-missing";
    ProjectFolderPicker picker;
    CHECK(picker.start(typed) && picker.folder() == canon_path(location.string()));
    CHECK((picker.children() == std::vector<std::string>{"alpha", "zeta"}));
    CHECK(!picker.enter(2) && picker.folder() == canon_path(location.string()));
    CHECK(picker.enter(1) && picker.folder() == canon_path((location / "zeta").string()) && picker.children().empty());
    CHECK(picker.up() && picker.folder() == canon_path(location.string()));
    CHECK(picker.up() && picker.folder() == canon_path(tmp.string()));
    CHECK(!fs::exists(typed.parent_path()));
    fs::remove_all(tmp, ec);
    CHECK(!ec);
}

PHX_TEST(external_project_prefab_types_are_listed) {
    namespace fs = std::filesystem;
    const fs::path tmp = fs::temp_directory_path() /
                         ("phx-editors-prefabs-" + std::to_string(std::random_device{}()));
    std::error_code ec;
    const bool made = fs::create_directory(tmp, ec);
    CHECK(made);
    if (!made) return;

    const std::string dir = (tmp / "game").generic_string();
    CHECK(create_project(dir, "External Game"));
    CHECK(write_file(dir + "/assets/custom.json",
                     R"({"struct":"CustomPrefab","fields":[{"name":"type","type":"str16"}],"records":[{"type":"ember"}]})"));
    ProjectDoc project;
    CHECK(ProjectDoc::load(dir, project));
    const AccessPolicy policy{ false, find_repo_root("."), project.dir };
    CHECK(!path_within(project.dir, policy.engine_root));
    FileTree tree;
    tree.open(project.dir);
    const auto types = list_prefab_types(tree, tree.all_files(),
                                         [&](const std::string& path) { return policy.access(path) != Access::None; });
    CHECK(std::find(types.begin(), types.end(), "ember") != types.end());

    fs::remove_all(tmp, ec);
    CHECK(!ec);
}

#if !defined(_WIN32)
PHX_TEST(buffered_save_failure_reports_error_and_preserves_original) {
    namespace fs = std::filesystem;
    const std::string dir = "build/e_failed_save";
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    CHECK(!ec);
    const std::string path = dir + "/script.cpp";
    CHECK(write_file(path, "old script\n"));
    ProjectDoc project;
    project.dir = dir;
    project.id = "save_probe";
    project.name = "Old Title";
    CHECK(project.save());
    const std::string previous_json = read_head(project.file(), 8192);

    TextDoc text;
    text.set_text(std::string(256, 'x'));
    text.dirty = true;
    project.name = "Unsaved Title";
    rlimit previous{};
    const int got = getrlimit(RLIMIT_FSIZE, &previous);
    CHECK(got == 0);
    if (got != 0) return;
    const auto old_signal = std::signal(SIGXFSZ, SIG_IGN);
    CHECK(old_signal != SIG_ERR);
    if (old_signal == SIG_ERR) return;
    const rlimit limit{32, previous.rlim_max};
    const int limited = setrlimit(RLIMIT_FSIZE, &limit);
    std::string text_error, project_error, create_error;
    bool text_saved = false, project_saved = false, project_created = false;
    if (limited == 0) {
        text_saved = text.save_file(path, &text_error);
        project_saved = project.save(&project_error);
        project_created = create_project(dir + "/new", "New Project", &create_error);
        CHECK(setrlimit(RLIMIT_FSIZE, &previous) == 0);
    }
    std::signal(SIGXFSZ, old_signal);
    CHECK(limited == 0);
    CHECK(!text_saved && text.dirty && text_error.find(path) != std::string::npos);
    CHECK(read_head(path, 8192) == "old script\n");
    CHECK(!project_saved && project_error.find(project.file()) != std::string::npos);
    CHECK(!previous_json.empty() && read_head(project.file(), 8192) == previous_json);
    CHECK(!project_created && create_error.find("src/main.cpp") != std::string::npos);
    CHECK(!fs::exists(dir + "/new/src/main.cpp") && !ProjectDoc::is_project_dir(dir + "/new"));
    fs::remove_all(dir, ec);
}
#endif

PHX_TEST(new_project_template_is_complete_and_bakeable) {
    namespace fs = std::filesystem;
    std::error_code ec;
    const std::string dir = "build/e_newproj";
    fs::remove_all(dir, ec);
    std::string err;
    CHECK(create_project(dir, "Test Quest", &err));
    CHECK(!create_project(dir, "Test Quest", &err) && !err.empty());                                // refuses a non-empty folder
    ProjectDoc p;
    CHECK(ProjectDoc::load(dir, p, &err) && p.name == "Test Quest" && p.launches.size() == 11 &&
          p.bundles.size() == 1 && p.bundles[0] == "build/test_quest.phxp");
    std::string main_cpp;
    {
        FILE* f = std::fopen((dir + "/src/main.cpp").c_str(), "rb");
        CHECK(f != nullptr);
        if (f) { char b[65536]; const size_t n = std::fread(b, 1, sizeof(b), f); main_cpp.assign(b, n); std::fclose(f); }
    }
    CHECK(main_cpp.find("struct TestQuestGame final : Game") != std::string::npos);
    CHECK(main_cpp.find("PHX_GAME(TestQuestGame);") != std::string::npos);                          // the engine's main()
    CHECK(main_cpp.find("int main(") == std::string::npos && main_cpp.find("phx/runtime/main.h") != std::string::npos);
    CHECK(main_cpp.find("\"build/test_quest.phxp\"") != std::string::npos);
    CHECK(main_cpp.find("@") == std::string::npos);                                                  // every placeholder filled
    CHECK(main_cpp.find("#include \"phx/") != std::string::npos && main_cpp.find("src/") != std::string::npos);
    // the template assets are exactly what the bake reads
    phxtool::SprDef sd;
    CHECK(phxtool::load_sprdef(dir + "/assets/hero.sprdef", sd) && sd.fw == 16 && sd.clips.size() == 4 && sd.trans.size() == 6);
    {
        std::vector<phx::SpriteTransDef> tr;
        CHECK(phxtool::sprite_transitions(sd, tr) && tr.size() == 6 && tr[2].from == phx::kSpriteTransAny &&
              tr[5].from == 3 && tr[5].to == 0 && tr[5].trigger == phx::fnv1a("done"));   // land -done-> idle
    }
    PixelDoc hero, tiles;
    CHECK(PixelDoc::load_png(dir + "/assets/hero.png", hero, &err) && hero.w == 96 && hero.h == 16);
    CHECK(PixelDoc::load_png(dir + "/assets/tiles.png", tiles, &err) && tiles.w == 64 && tiles.h == 8);
    std::string tmj;
    {
        FILE* f = std::fopen((dir + "/assets/level.tmj").c_str(), "rb");
        if (f) { char b[65536]; size_t n; while ((n = std::fread(b, 1, sizeof(b), f)) > 0) tmj.append(b, n); std::fclose(f); }
    }
    phxtool::TiledMap tm;
    CHECK(phxtool::tiled_load(tmj, tm, &err) && tm.tileset == "tiles" && tm.layers.size() == 2 && tm.spawns.size() == 7);
    {   // the prefab table names every spawn type the level places
        std::string pj;
        FILE* f = std::fopen((dir + "/assets/prefabs.json").c_str(), "rb");
        if (f) { char b[8192]; size_t n; while ((n = std::fread(b, 1, sizeof(b), f)) > 0) pj.append(b, n); std::fclose(f); }
        phxtool::BinDoc pd;
        CHECK(phxtool::BinDoc::load(pj, pd));
        const std::vector<std::string> types = pd.name_column();
        CHECK(types.size() == 5 && types[0] == "player" && types[1] == "coin" && types[2] == "slime" && types[3] == "door" &&
              types[4] == "sign");
        // the game flow: title -> level1 (the map) -> end, with a game over that retries
        std::string fj;
        if (FILE* ff = std::fopen((dir + "/assets/flow.json").c_str(), "rb")) {
            char b[8192]; size_t n; while ((n = std::fread(b, 1, sizeof(b), ff)) > 0) fj.append(b, n); std::fclose(ff);
        }
        phxtool::BinDoc fd;
        CHECK(phxtool::BinDoc::load(fj, fd) && fd.records.size() == 4 && fd.str_cell(0, 0) == "title" &&
              fd.str_cell(1, 2) == "level" && fd.str_cell(0, 3) == "Test Quest|a Phosphorus game");
        CHECK(fs::exists(dir + "/assets/font.png") && fs::exists(dir + "/assets/door.png") &&
              main_cpp.find("flow.update(app, dt)") != std::string::npos);
        for (const auto& s : tm.spawns) CHECK(std::find(types.begin(), types.end(), s.type) != types.end());
        phxtool::SprDef cd, sd2;
        CHECK(phxtool::load_sprdef(dir + "/assets/coin.sprdef", cd) && cd.fw == 8 && cd.clips.size() == 1);
        CHECK(phxtool::load_sprdef(dir + "/assets/slime.sprdef", sd2) && sd2.fw == 16);
        // the prefabs are stock behaviours, listed by name (a str64 fits the player's two)
        const size_t cf = components_field(pd);
        CHECK(cf < pd.fields.size() && pd.fields[cf].type == "str64" &&
              pd.str_cell(0, cf) == "PlatformerController CameraFollow" && pd.str_cell(2, cf) == "Patrol Hazard");
    }
    {   // the sounds are .sfx documents and the music a .song, which phxsnd bakes (the stock
        // behaviours play "jump" and "coin" by name; the flow's title screen starts "theme")
        phxtool::BundleWriter sw(2);
        CHECK(phxtool::build_sfx(sw, dir + "/assets/jump.sfx") && phxtool::build_sfx(sw, dir + "/assets/coin.sfx") &&
              phxtool::build_song(sw, dir + "/assets/theme.song"));
        phxtool::SfxParams jp;
        CHECK(phxtool::sfx_from_json(read_head(dir + "/assets/jump.sfx", 1u << 20), jp) && jp == tmpl::jump_sfx());
        phxtool::Song song;
        CHECK(phxtool::song_from_json(read_head(dir + "/assets/theme.song", 1u << 20), song) &&
              song.instruments.size() == 4 && song.order.size() == 2 && song.total_rows() == 32);
        CHECK(!fs::exists(dir + "/assets/jump.wav"));
        phxtool::FontDef fdef;                             // the flow's font: proportional, over font.png
        CHECK(phxtool::load_fontdef(read_head(dir + "/assets/font.font", 1u << 20), dir + "/assets/font.font", fdef) &&
              fdef.proportional && fdef.image == "font.png" && phxtool::build_font(sw, dir + "/assets/font.font"));
        CHECK(kind_for("assets/font.font") == FileKind::Font && kind_for("x.fnt") == FileKind::Text);
        phxtool::DlgDoc dd;                                // the sign's conversation (the Talk prefab names it)
        CHECK(phxtool::dlg_from_json(read_head(dir + "/assets/dialogue.dlg", 1u << 20), dd) && dd.find_conv("sign") == 0 &&
              !phxtool::dlg_has_errors(phxtool::dlg_validate(dd)) && phxtool::build_dialogue(sw, dir + "/assets/dialogue.dlg"));
        CHECK(kind_for("assets/dialogue.dlg") == FileKind::Dialogue);
        phxtool::BinDoc fd;
        CHECK(phxtool::BinDoc::load(read_head(dir + "/assets/flow.json", 1u << 20), fd));
        size_t music = fd.fields.size();
        for (size_t i = 0; i < fd.fields.size(); ++i) if (fd.fields[i].name == "music") music = i;
        CHECK(music < fd.fields.size() && fd.str_cell(0, music) == "theme");
    }
    phxtool::TmapDoc md;
    CHECK(phxtool::TmapDoc::load(tmj, md, &err) && md.tileset_image == "tiles.png" && md.has_tile_flags());
    phxtool::BundleWriter w(2);
    CHECK(phxtool::build_sprite(w, dir + "/assets/hero.sprdef") && phxtool::build_tmj(w, dir + "/assets/level.tmj") &&
          phxtool::build_png(w, dir + "/assets/tiles.png"));
}

int main() {
    using namespace phxtest;
    std::printf("\nPhosphorus Engine — editors suite (%d cases)\n", count());
    for (int i = 0; i < count(); ++i) {
        std::printf("  . %s\n", storage()[i].name);
        storage()[i].fn();
    }
    std::printf("editors_test: %d checks, %d failures\n", checks(), failures());
    std::printf(failures() ? "EDITORS FAIL\n" : "EDITORS PASS\n");
    return failures() ? 1 : 0;
}
