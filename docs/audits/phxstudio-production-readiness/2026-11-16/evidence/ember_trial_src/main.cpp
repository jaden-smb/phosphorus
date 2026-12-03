// src/main.cpp — Ember Trial (audit project). A custom menu, pause menu, HUD, health, stompable
// enemies, save/continue and an input remap, written against the engine's public API only.
#include "phx/runtime/main.h"
#include "phx/runtime/flow.h"
#include "phx/runtime/font.h"
#include "phx/resource/cache.h"
#include "phx/core/log.h"
#include "gameplay.h"
#include <cstdlib>

using namespace phx;

namespace {

struct SaveData { uint32_t magic; int16_t hp; int16_t pad; int32_t coins; uint32_t screen; };
constexpr uint32_t kMagic = 0x454D4231;   // "EMB1"

struct EmberTrialGame final : Game {
    enum class Mode { Menu, Play };
    ResourceCache* res = nullptr;
    GameFlow       flow;
    ember::Rules   rules;
    UI             ui;
    BitmapFont     font{};
    Mode           mode = Mode::Menu;
    int            sel = 0, psel = 0;
    bool           swapped = false;
    const char*    note = "";
    bool           selftest = false;
    uint32_t       tick = 0;

    // A project-owned self-check (EMBER_SELFTEST=1): drives the game's own functions on fixed
    // frames and logs what happened, so a headless run can verify them.
    void run_selftest(App& app) {
        ++tick;
        ecs::World& w = app.world();
        if (tick == 5) {
            app.input_map().remap(Button::A, Button::B); app.input_map().remap(Button::B, Button::A);
            PHX_LOG_INFO("selftest: remap A<-%d B<-%d", int(app.input_map().physical[uint32_t(Button::A)]), int(app.input_map().physical[uint32_t(Button::B)]));
            app.input_map().reset();
        }
        if (tick == 10) { flow.go(app, "level1"_hash); mode = Mode::Play; PHX_LOG_INFO("selftest: new game hp=%d", int(rules.player_hp(app, flow))); }
        if (tick == 40) {                                   // walk into the ember from the side
            const ecs::Entity e = flow.level().find(w, "ember"_hash), p = flow.behaviours().player();
            if (e != ecs::kInvalid && p != ecs::kInvalid) { w.get<Transform>(p)->pos = w.get<Transform>(e)->pos; w.get<Body>(p)->vel = vec2{}; }
            else PHX_LOG_INFO("selftest: no ember / player");
        }
        if (tick == 60) save(app);
        if (tick == 70) {
            const ecs::Entity p = flow.behaviours().player();
            if (ember::Health* h = p != ecs::kInvalid ? w.get<ember::Health>(p) : nullptr) h->hp = 1;
            flow.go(app, "title"_hash);
            const bool ok = load_game(app);
            PHX_LOG_INFO("selftest: continue ok=%d hp=%d in_level=%d", int(ok), int(rules.player_hp(app, flow)), int(flow.in_level()));
        }
    }

    void on_configure(Config& cfg) override {
        cfg.title = "Ember Trial"; cfg.width = 240; cfg.height = 160; cfg.sim_hz = 60;
        // A small-memory target (the GBA profile): this game never has more than a few dozen
        // entities, so shrink the per-component stores to leave room for its own components.
        if (cfg.max_entities && cfg.max_entities <= 256 && !std::getenv("EMBER_NO_SHRINK")) cfg.max_entities = 64;
        selftest = std::getenv("EMBER_SELFTEST") != nullptr;
    }

    void on_start(App& app) override {
        res = ResourceCache::create(app.mem().persistent()).unwrap();
        if (res->mount(app.platform(), "build/ember_trial.phxp") != Status::Ok) {
            PHX_LOG_ERROR("ember_trial: no bundle - bake the assets first");
            return;
        }
        load_font(app.render(), *res, "font"_hash, font);
        flow.start(app, *res);
    }

    void save(App& app) {
        SaveData d{ kMagic, rules.player_hp(app, flow), 0, flow.total("coins"_hash), flow.screen() };
        const int rc = app.platform()->save("ember_trial.sav", &d, sizeof d);
        note = rc == 0 ? "SAVED" : "SAVE FAILED";
        PHX_LOG_INFO("ember: save rc=%d hp=%d coins=%d", rc, int(d.hp), int(d.coins));
    }

    bool load_game(App& app) {
        SaveData d{}; uint32_t n = 0;
        if (app.platform()->load("ember_trial.sav", &d, sizeof d, &n) != 0 || n != sizeof d || d.magic != kMagic) {
            note = "NO SAVE"; PHX_LOG_INFO("ember: continue: no save"); return false;
        }
        if (!flow.go(app, d.screen)) return false;
        flow.behaviours().set_counter("coins"_hash, d.coins);
        const ecs::Entity p = flow.behaviours().player();
        if (ember::Health* h = p != ecs::kInvalid ? app.world().get<ember::Health>(p) : nullptr) h->hp = d.hp;
        PHX_LOG_INFO("ember: continue hp=%d coins=%d", int(d.hp), int(d.coins));
        return true;
    }

    void on_fixed_update(App& app, scalar dt) override {
        const InputState& in = app.input();
        if (selftest) run_selftest(app);
        if (mode == Mode::Menu) {
            if (in.just(Button::Down)) sel = (sel + 1) % 4;
            if (in.just(Button::Up))   sel = (sel + 3) % 4;
            if (in.just(Button::A) || in.just(Button::Start)) {
                if (sel == 0) { flow.go(app, "level1"_hash); mode = Mode::Play; }
                if (sel == 1 && load_game(app)) mode = Mode::Play;
                if (sel == 2) {                                  // options: swap jump to B
                    swapped = !swapped;
                    if (swapped) { app.input_map().remap(Button::A, Button::B); app.input_map().remap(Button::B, Button::A); }
                    else app.input_map().reset();
                }
                if (sel == 3) app.request_quit();
            }
            return;
        }
        if (flow.paused()) {                                     // the game's own pause menu
            if (in.just(Button::Down)) psel = (psel + 1) % 3;
            if (in.just(Button::Up))   psel = (psel + 2) % 3;
            if (in.just(Button::A) && psel == 1) save(app);
            if (in.just(Button::A) && psel == 2) { flow.go(app, "title"_hash); mode = Mode::Menu; return; }
            if (in.just(Button::A) && psel == 0) { /* resume = Start, handled by the flow */ }
        }
        flow.update(app, dt);
        if (flow.in_level() && !flow.paused() && !flow.dialogue().active())
            if (rules.step(app, flow, *res, dt)) flow.go(app, "gameover"_hash);
        if (!flow.in_level() && flow.screen() == "title"_hash) mode = Mode::Menu;
    }

    void line(App& app, vec2 o, int x, int y, const char* s, bool on) {
        (void)app;
        ui.text(vec2{ o.x + s_from_int(x), o.y + s_from_int(y) }, font, s, on ? rgba(255, 214, 110) : rgba(200, 200, 220));
    }

    void on_render(App& app, scalar) override {
        Renderer& r = app.render();
        if (mode == Mode::Menu) {
            r.begin_frame(Camera2D{});
            ui.begin(r, app.input());
            const vec2 o{};
            line(app, o, 76, 30, "EMBER TRIAL", true);
            line(app, o, 84, 64, sel == 0 ? "> NEW GAME" : "  NEW GAME", sel == 0);
            line(app, o, 84, 76, sel == 1 ? "> CONTINUE" : "  CONTINUE", sel == 1);
            line(app, o, 84, 88, swapped ? (sel == 2 ? "> JUMP: B" : "  JUMP: B") : (sel == 2 ? "> JUMP: A" : "  JUMP: A"), sel == 2);
            line(app, o, 84, 100, sel == 3 ? "> QUIT" : "  QUIT", sel == 3);
            line(app, o, 84, 130, note, false);
            ui.end();
            r.end_frame();
            return;
        }
        if (!flow.in_level()) { flow.render(app); return; }       // stock end / game-over screens
        const Camera2D cam = flow.behaviours().camera();
        r.begin_frame(cam);
        flow.level().draw(r);
        draw_sprites(app.world(), r);
        ui.begin(r, app.input());
        char hud[32] = "HP ";
        const int hp = rules.player_hp(app, flow);
        int n = 3;
        for (int i = 0; i < hp && n < 12; ++i) hud[n++] = '*';
        hud[n] = 0;
        line(app, cam.pos, 4, 4, hud, true);
        ui.bar(UIRect{ vec2{ cam.pos.x + s_from_int(4), cam.pos.y + s_from_int(14) }, vec2{ s_from_int(40), s_from_int(3) } },
               s_from_int(hp < 0 ? 0 : hp) / s_from_int(5), rgba(230, 80, 80), rgba(60, 40, 40));
        if (flow.paused()) {
            ui.rect(UIRect{ vec2{ cam.pos.x + s_from_int(70), cam.pos.y + s_from_int(50) }, vec2{ s_from_int(100), s_from_int(56) } }, rgba(20, 20, 40));
            line(app, cam.pos, 84, 56, psel == 0 ? "> RESUME" : "  RESUME", psel == 0);
            line(app, cam.pos, 84, 68, psel == 1 ? "> SAVE" : "  SAVE", psel == 1);
            line(app, cam.pos, 84, 80, psel == 2 ? "> MENU" : "  MENU", psel == 2);
            line(app, cam.pos, 84, 94, note, false);
        }
        if (flow.dialogue().active()) flow.dialogue().render(ui, font, app.config().width, app.config().height, cam.pos);
        ui.end();
        r.end_frame();
    }
};

} // namespace

PHX_GAME(EmberTrialGame);
