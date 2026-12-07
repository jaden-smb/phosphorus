// engine/platform/src/null/null_platform.cpp — headless backend implementing the C seam.
// No window, no audio. Its clock is VIRTUAL and deterministic (advances a fixed step per
// call), so the App loop runs reproducibly in tests/CI with no real-time waiting and no
// external dependency. It DOES own a CPU framebuffer (the software-render target), which
// the render backend draws into and tests can read back as a headless "screenshot".
// This is also the reference backend the conformance suite targets.
#include "phx/platform/platform.h"
#include "phx/platform/gfx_soft.h"
#include "phx/platform/desktop.h"
#include "../keyboard_bindings.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace {

// Software framebuffer owned by the platform (the gfx device for the software tier).
struct NullGfx { phx_soft_fb fb; };
NullGfx g_gfx = { { nullptr, 0, 0 } };

// Virtual clock: pump_events() (once per frame) advances time by one sim step — exactly
// one fixed step per frame no matter how many times the loop reads the clock (the frame
// profiler adds four reads per frame). Each clock_ns() call additionally ticks 1 µs so
// intra-frame phase deltas stay visible and strictly ordered — and pump_events() then
// SUBTRACTS the ticks accrued since the last pump from its step advance, so net time per
// frame is exactly one step. (Uncompensated, the 5 reads/frame leaked +5 µs/frame into the
// accumulator: an extra phantom sim step every ~3,334 frames — a real stutter on GBA, and
// a broken exact-step assertion in any null-backend run that long.) Deterministic.
// Configurable via phx_null_set_step_ns() for tests.
uint64_t g_step_ns    = 1000000000ull / 60;   // default ~60 Hz
uint64_t g_vtime      = 0;
uint64_t g_read_ticks = 0;                 // ticks accrued since the last pump (see above)
constexpr uint64_t kCallTickNs = 1000;     // 1 µs per clock read (see above)

// Optional frame budget: pump_events returns 0 (quit) after N frames. 0 = run forever.
uint64_t g_max_frames = 0;
uint64_t g_frames     = 0;

// Scripted input for headless tests: poll_input reports g_buttons every frame, OR — if a
// per-frame script is set — masks[frame] (holding the last entry once exhausted). The script
// lets a test drive button EDGES across frames (e.g. tap Down, then tap A) deterministically.
uint32_t        g_buttons      = 0;
const uint32_t* g_btn_script   = nullptr;
uint32_t        g_btn_script_n = 0;
phx::desktop_detail::KeyboardBindings g_key_bindings;
uint8_t         g_held_keys[phx::desktop_detail::kKeyCount]{};
uint32_t        g_key_buttons = 0;

int null_init(const phx_platform_desc* desc) {
    g_vtime = 0; g_read_ticks = 0; g_frames = 0;
    g_key_bindings.boot();
    std::memset(g_held_keys, 0, sizeof(g_held_keys));
    g_key_buttons = 0;
    int w = desc->width  > 0 ? desc->width  : 240;
    int h = desc->height > 0 ? desc->height : 160;
    g_gfx.fb.w = w; g_gfx.fb.h = h;
    g_gfx.fb.pixels = static_cast<uint32_t*>(std::calloc(size_t(w) * size_t(h), sizeof(uint32_t)));
    if (!g_gfx.fb.pixels) return 1;
    std::printf("[phx.null] init '%s' %dx%d (headless, software framebuffer)\n",
                desc->title ? desc->title : "?", w, h);
    return 0;
}
void     null_shutdown(void) {
    std::free(g_gfx.fb.pixels);
    g_gfx.fb.pixels = nullptr; g_gfx.fb.w = g_gfx.fb.h = 0;
}
uint64_t null_clock_ns(void) {
    uint64_t t = g_vtime;
    g_vtime += kCallTickNs; g_read_ticks += kCallTickNs;
    return t;
}
void     null_sleep_ns(uint64_t) {}

int  null_pump_events(void) {
    if (g_max_frames && g_frames >= g_max_frames) return 0;   // request quit
    ++g_frames;
    // One sim step per frame NET: compensate the read ticks issued since the last pump
    // (clamped so time always moves forward even under absurdly many reads per frame).
    uint64_t adj = g_read_ticks < g_step_ns ? g_read_ticks : g_step_ns - 1;
    g_vtime += g_step_ns - adj;
    g_read_ticks = 0;
    return 1;
}
void null_present(void) {}

phx_gfx*   null_gfx(void)   { return reinterpret_cast<phx_gfx*>(&g_gfx); }
phx_audio* null_audio(void) { return nullptr; }

void null_poll_input(phx_input_raw* out) {
    std::memset(out, 0, sizeof(*out));
    uint32_t btns = g_buttons;
    if (g_btn_script && g_btn_script_n) {           // pump_events already advanced g_frames
        uint32_t i = g_frames > 0 ? g_frames - 1 : 0;
        if (i >= g_btn_script_n) i = g_btn_script_n - 1;   // hold last entry when exhausted
        btns = g_btn_script[i];
    }
    out->buttons   = btns | g_key_buttons;
    out->pointer_x = -1; out->pointer_y = -1;
}

// Real host file I/O (load-once into a heap buffer, like the PSP backend). `map` then
// returns a stable pointer to that buffer — honoring the seam's "map returns a stable
// zero-copy view" contract even though there is no OS mmap involved.
struct NullFile { void* data; size_t size; };

phx_file* null_open(const char* path, size_t* out_size) {
    FILE* fp = std::fopen(path, "rb");
    if (!fp) { if (out_size) *out_size = 0; return nullptr; }
    std::fseek(fp, 0, SEEK_END);
    long n = std::ftell(fp);
    std::fseek(fp, 0, SEEK_SET);
    if (n < 0) { std::fclose(fp); if (out_size) *out_size = 0; return nullptr; }

    NullFile* h = static_cast<NullFile*>(std::malloc(sizeof(NullFile)));
    h->size = size_t(n);
    h->data = std::malloc(h->size ? h->size : 1);
    size_t got = std::fread(h->data, 1, h->size, fp);
    std::fclose(fp);
    if (got != h->size) { std::free(h->data); std::free(h); if (out_size) *out_size = 0; return nullptr; }

    if (out_size) *out_size = h->size;
    return reinterpret_cast<phx_file*>(h);
}
const void* null_map(phx_file* f) { return f ? reinterpret_cast<NullFile*>(f)->data : nullptr; }
void        null_close(phx_file* f) {
    if (!f) return;
    NullFile* h = reinterpret_cast<NullFile*>(f);
    std::free(h->data);
    std::free(h);
}

// Persistence: a plain file keyed by path (the headless/PC store).
int null_save(const char* key, const void* data, uint32_t size) {
    FILE* fp = std::fopen(key, "wb");
    if (!fp) return 1;
    size_t w = std::fwrite(data, 1, size, fp);
    std::fclose(fp);
    return (w == size) ? 0 : 1;
}
int null_load(const char* key, void* out, uint32_t cap, uint32_t* out_size) {
    FILE* fp = std::fopen(key, "rb");
    if (!fp) { if (out_size) *out_size = 0; return 1; }       // no save present
    size_t got = std::fread(out, 1, cap, fp);
    std::fclose(fp);
    if (out_size) *out_size = uint32_t(got);
    return 0;
}

void null_log(phx_log_level level, const char* msg) {
    static const char* tag[] = { "TRACE", "DEBUG", "INFO ", "WARN ", "ERROR" };
    int l = int(level); if (l < 0 || l > 4) l = 2;
    std::printf("[phx.null][%s] %s\n", tag[l], msg);
}

const phx_platform g_null_platform = {
    null_init, null_shutdown,
    null_clock_ns, null_sleep_ns,
    null_pump_events, null_present,
    null_gfx, null_audio,
    null_poll_input,
    null_open, null_map, null_close,
    null_save, null_load,
    null_log,
};

} // namespace

extern "C" const phx_platform* phx_platform_get(void) { return &g_null_platform; }

// Software-tier graphics contract: hand the render backend our framebuffer.
extern "C" phx_soft_fb phx_gfx_soft_lock(phx_gfx* gfx) {
    return reinterpret_cast<NullGfx*>(gfx)->fb;
}

// Test/host hooks (not part of the seam) to make the headless loop deterministic.
extern "C" void phx_null_set_step_ns(uint64_t ns)     { g_step_ns = ns ? ns : 1; }
extern "C" void phx_null_set_max_frames(uint64_t n)   { g_max_frames = n; }
extern "C" void phx_null_set_buttons(uint32_t mask)   { g_buttons = mask; }
extern "C" void phx_null_set_button_script(const uint32_t* masks, uint32_t n) {
    g_btn_script = masks; g_btn_script_n = n;
}

// Script held physical keys without injecting tool events or pre-mapped gamepad buttons.
extern "C" int phx_null_desktop_set_key(const char* name, int down) {
    const auto key = name ? phx::desktop_detail::key_code(name) : 0;
    if (!key) return 0;
    g_held_keys[key] = down != 0;
    g_key_buttons = g_key_bindings.buttons(g_held_keys);
    return 1;
}

// --- desktop extension (phx/platform/desktop.h), SCRIPTED -------------------------------------
// The headless stand-in for the SDL backend's event stream: a test pushes events with
// phx_null_desktop_push() and sets the pointer with phx_null_desktop_set_mouse(); the tool under
// test drains them through the same phx_desktop_* calls it uses in a real window. Window-only
// calls (title, cursor, text-input toggle, resizable) are accepted and ignored.
namespace {
constexpr int kNullEvCap = 256;
phx_desktop_event g_dev[kNullEvCap];
int      g_dev_head = 0, g_dev_count = 0;
int      g_dev_mx = -1, g_dev_my = -1;
uint32_t g_dev_buttons = 0;
uint16_t g_dev_mods = 0;
int      g_dev_scale = 1;
char     g_dev_clip[4096] = { 0 };
} // namespace

extern "C" void phx_null_desktop_push(const phx_desktop_event* e) {
    if (!e) return;
    if (g_dev_count == kNullEvCap) { g_dev_head = (g_dev_head + 1) % kNullEvCap; --g_dev_count; }
    g_dev[(g_dev_head + g_dev_count) % kNullEvCap] = *e;
    ++g_dev_count;
}
extern "C" void phx_null_desktop_set_mouse(int x, int y, uint32_t buttons, uint16_t mods) {
    g_dev_mx = x; g_dev_my = y; g_dev_buttons = buttons; g_dev_mods = mods;
}

extern "C" int phx_desktop_available(void) { return 0; }
extern "C" int phx_desktop_load_key_bindings(const char* path) {
    if (!g_key_bindings.load(path)) return 0;
    g_key_buttons = g_key_bindings.buttons(g_held_keys);
    return 1;
}
extern "C" int phx_desktop_poll(phx_desktop_event* out) {
    if (!out || g_dev_count == 0) return 0;
    *out = g_dev[g_dev_head];
    g_dev_head = (g_dev_head + 1) % kNullEvCap;
    --g_dev_count;
    return 1;
}
extern "C" void phx_desktop_mouse(int* x, int* y, uint32_t* buttons) {
    if (x) *x = g_dev_mx;
    if (y) *y = g_dev_my;
    if (buttons) *buttons = g_dev_buttons;
}
extern "C" uint16_t phx_desktop_mods(void) { return g_dev_mods; }
extern "C" void phx_desktop_set_quit_on_escape(int) {}
extern "C" void phx_desktop_set_confirm_quit(int) {}
extern "C" void phx_desktop_text_input(int) {}
extern "C" void phx_desktop_set_resizable(int) {}
extern "C" void phx_desktop_set_scale(int scale) { g_dev_scale = scale < 1 ? 1 : (scale > 6 ? 6 : scale); }
extern "C" int  phx_desktop_scale(void) { return g_dev_scale; }
extern "C" int  phx_desktop_fb_size(int* w, int* h) {
    if (w) *w = g_gfx.fb.w;
    if (h) *h = g_gfx.fb.h;
    return g_gfx.fb.w > 0 ? 0 : 1;
}
extern "C" int  phx_desktop_display_size(int* w, int* h) { if (w) *w = 0; if (h) *h = 0; return 0; }
extern "C" void phx_desktop_set_window_size(int, int) {}
// The native-resolution overlay is real here too (a CPU buffer nobody presents), so a tool's text path
// is testable headlessly: phx_null_overlay_peek() reads back what the last frame drew into it.
namespace { std::vector<uint32_t> g_ov_px; int g_ov_w = 0, g_ov_h = 0; }
extern "C" int phx_desktop_overlay_begin(phx_overlay* out) {
    if (!out || g_gfx.fb.w <= 0) return 0;
    g_ov_w = g_gfx.fb.w * g_dev_scale; g_ov_h = g_gfx.fb.h * g_dev_scale;
    g_ov_px.assign(size_t(g_ov_w) * size_t(g_ov_h), 0u);
    out->pixels = g_ov_px.data(); out->w = g_ov_w; out->h = g_ov_h;
    return 1;
}
extern "C" const uint32_t* phx_null_overlay_peek(int* w, int* h) {
    if (w) *w = g_ov_w;
    if (h) *h = g_ov_h;
    return g_ov_px.empty() ? nullptr : g_ov_px.data();
}
extern "C" void phx_desktop_set_title(const char*) {}
extern "C" void phx_desktop_set_cursor(int) {}
extern "C" const char* phx_desktop_clipboard_get(void) { return g_dev_clip; }
extern "C" void phx_desktop_clipboard_set(const char* utf8) {
    std::snprintf(g_dev_clip, sizeof(g_dev_clip), "%s", utf8 ? utf8 : "");
}
extern "C" const char* phx_desktop_drop_path(void) { return ""; }
extern "C" int phx_desktop_use_exe_dir(const char*) { return 0; }
