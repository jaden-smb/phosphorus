// Lantern Relay: project-owned game. Only supported public phx headers and local code.
#include "gameplay.h"
#include "phx/runtime/main.h"
#include "phx/runtime/font.h"
#include "phx/runtime/dialogue.h"
#include "phx/core/log.h"
#include <cstdio>
#include <cstdlib>

namespace relay {
enum class Screen { Title, Play, Pause, Won, Lost };
enum class Action { None, NewGame, Continue, Resume, SaveTitle, Title, Quit };
struct SaveRecord {
    uint32_t magic = 0x594c4552u;
    uint32_t version = 1;
    int32_t x = 0, y = 0;
    uint32_t collected = 0;
    int16_t coins = 0, health = 3;
};

class LanternRelayGame final : public Game {
    ResourceCache* resources_ = nullptr;
    Level level_;
    PhysicsWorld physics_;
    AnimationSystem animations_;
    PlayerSystem player_system_;
    EnemySystem enemy_system_;
    UI ui_;
    BitmapFont font_;
    DialogueRunner dialogue_;
    struct Variables final : DialogueVars {
        LanternRelayGame* game = nullptr;
        int32_t get(NameHash name) const override { return name == "coins"_hash ? game->coins_ : 0; }
        void set(NameHash name, int32_t value) override { if (name == "coins"_hash) game->coins_ = int16_t(value); }
    } vars_;
    Screen screen_ = Screen::Title;
    Action action_ = Action::None;
    ecs::Entity player_ = ecs::kInvalid;
    int16_t coins_ = 0, health_ = 3;
    uint32_t collected_ = 0, cooldown_ = 0, updates_ = 0;
    bool save_available_ = false, audit_ = false;
    uint32_t checks_ = 0, failures_ = 0;
    vec2 pause_position_{};

    void check(bool condition, const char* label) {
        ++checks_;
        if (!condition) { ++failures_; PHX_LOG_ERROR("RELAY_AUDIT FAIL: %s", label); }
        else PHX_LOG_INFO("RELAY_AUDIT ok: %s", label);
    }
    void sound(App& app, NameHash name) {
        if (auto value = resources_->sound(name)) app.audio().play(to_sound(value.unwrap()));
    }
    bool read_save(App& app, SaveRecord& record) {
        uint32_t size = 0;
        return app.platform()->load("lantern_relay.sav", &record, sizeof(record), &size) == 0 &&
               size == sizeof(record) && record.magic == 0x594c4552u && record.version == 1 &&
               record.health > 0 && record.health <= 3 && record.coins >= 0;
    }
    bool save(App& app) {
        auto* transform = app.world().get<Transform>(player_);
        if (!transform || health_ <= 0) return false;
        SaveRecord record;
        record.x = s_to_q16(transform->pos.x); record.y = s_to_q16(transform->pos.y);
        record.coins = coins_; record.health = health_; record.collected = collected_;
        save_available_ = app.platform()->save("lantern_relay.sav", &record, sizeof(record)) == 0;
        PHX_LOG_INFO("relay save: %s coins=%d hp=%d", save_available_ ? "OK" : "FAIL", int(coins_), int(health_));
        return save_available_;
    }
    void start(App& app, bool resume) {
        dialogue_.stop();
        if (level_.loaded()) level_.unload(app);
        if (level_.load(app, *resources_, &physics_) != Status::Ok) { app.request_quit(); return; }
        player_ = level_.find(app.world(), "player"_hash);
        if (player_ == ecs::kInvalid || !app.world().has<RelayAgent>(player_)) {
            PHX_LOG_ERROR("relay: attach RelayAgent to the player prefab in Studio");
            app.request_quit(); return;
        }
        coins_ = 0; health_ = 3; collected_ = 0; cooldown_ = 0;
        SaveRecord saved;
        if (resume && read_save(app, saved)) {
            coins_ = saved.coins; health_ = saved.health; collected_ = saved.collected;
            auto* t = app.world().get<Transform>(player_);
            t->pos.x = clamp(s_from_q16(saved.x), s_from_int(8), s_from_int(level_.width_px() - 8));
            t->pos.y = clamp(s_from_q16(saved.y), s_from_int(8), s_from_int(level_.height_px() - 16));
            app.world().each<PrefabRef>([&](ecs::Entity e, PrefabRef& ref) {
                if (ref.type == "coin"_hash && ref.spawn < 32 && (collected_ & (1u << ref.spawn)))
                    app.world().defer().despawn(e);
            });
            app.world().flush_deferred();
            PHX_LOG_INFO("relay continue: coins=%d hp=%d", int(coins_), int(health_));
        }
        screen_ = Screen::Play;
    }
    void damage(App& app) {
        if (cooldown_) return;
        --health_; cooldown_ = 75;
        sound(app, "jump"_hash);
        if (health_ <= 0) { screen_ = Screen::Lost; return; }
        if (auto* t = app.world().get<Transform>(player_)) t->pos = {s_from_int(40), s_from_int(120)};
        if (auto* body = app.world().get<Body>(player_)) body->vel = {};
    }
    void contacts(App& app, Span<const Hit> hits, const InputState& input) {
        for (const Hit& hit : hits) {
            const ecs::Entity other = hit.a == player_ ? hit.b : hit.b == player_ ? hit.a : ecs::kInvalid;
            if (other == ecs::kInvalid) continue;
            const auto* ref = app.world().get<PrefabRef>(other);
            if (!ref) continue;
            if (ref->type == "coin"_hash) {
                if (ref->spawn < 32) collected_ |= 1u << ref->spawn;
                ++coins_; sound(app, "coin"_hash); app.world().defer().despawn(other);
            }
            if (ref->type == "slime"_hash) damage(app);
            if (ref->type == "door"_hash) {
                const auto* agent = app.world().get<RelayAgent>(player_);
                if (agent && coins_ >= agent->required && agent->goal == "relay_win"_hash) screen_ = Screen::Won;
            }
            if (ref->type == "sign"_hash && input.just(Button::Up)) dialogue_.start("sign"_hash, vars_);
        }
    }
    void teleport_to(App& app, NameHash type) {
        const auto entity = level_.find(app.world(), type);
        auto* from = app.world().get<Transform>(entity);
        auto* target = app.world().get<Transform>(player_);
        if (entity != ecs::kInvalid && from && target) target->pos = from->pos;
        if (auto* body = app.world().get<Body>(player_)) body->vel = {};
    }
    void audit_step(App& app, InputState& input) {
        if (updates_ == 1) {
            start(app, false);
            auto* agent = app.world().get<RelayAgent>(player_);
            check(agent && agent->speed == s_from_int(96) && agent->required == 2 && agent->enabled &&
                  agent->goal == "relay_win"_hash, "GUI-reflected scalar/int/bool/hash values reach runtime");
            const auto enemy = level_.find(app.world(), "slime"_hash);
            check(enemy != ecs::kInvalid && app.world().has<RelayEnemy>(enemy), "GUI attaches project-defined enemy component");
            app.world().get<Body>(player_)->on_ground = true;
            input.pressed = button_bit(Button::A); input.held = button_bit(Button::Right);
        }
        if (updates_ > 1 && updates_ < 25) input.held = button_bit(Button::Right);
        if (updates_ == 25) {
            check(player_system_.jumps == 1 && s_to_int(app.world().get<Transform>(player_)->pos.x) > 45,
                  "project-owned controller, input and physics execute");
            const auto enemy = level_.find(app.world(), "slime"_hash);
            check(app.world().get<RelayEnemy>(enemy)->initialized, "project-owned ECS enemy system executes");
            screen_ = Screen::Pause; pause_position_ = app.world().get<Transform>(player_)->pos;
        }
        if (updates_ == 28) {
            const auto p = app.world().get<Transform>(player_)->pos;
            check(p.x == pause_position_.x && p.y == pause_position_.y, "custom pause stops physics");
            screen_ = Screen::Play;
        }
        if (updates_ == 30 || updates_ == 32) teleport_to(app, "coin"_hash);
        if (updates_ == 34) { check(coins_ >= 2, "custom collectible contacts update game state"); teleport_to(app, "door"_hash); }
        if (updates_ == 35) check(screen_ == Screen::Won, "custom coin-gated victory condition");
        if (updates_ == 36) start(app, false);
        if (updates_ == 38 || updates_ == 40 || updates_ == 42) { cooldown_ = 0; teleport_to(app, "slime"_hash); }
        if (updates_ == 43) check(screen_ == Screen::Lost, "custom health and lose condition");
        if (updates_ == 44) start(app, false);
        if (updates_ == 46) {
            coins_ = 1;
            check(save(app), "public save seam writes project-owned versioned data");
            coins_ = 0; start(app, true);
            check(coins_ == 1 && health_ == 3, "public load seam restores progress");
        }
        if (updates_ == 48) { teleport_to(app, "sign"_hash); input.pressed = button_bit(Button::Up); }
        if (updates_ == 49) { check(dialogue_.active(), "public dialogue runner integrates with custom game"); dialogue_.stop(); }
        if (updates_ == 51) {
            app.input_map().remap(Button::A, Button::B);
            check(app.input_map().physical[uint32_t(Button::A)] == uint8_t(Button::B), "public runtime input remapping");
            app.input_map().reset();
        }
        if (updates_ == 55) {
            check(app.audio().plays() > 0, "public audio queue receives custom gameplay events");
            PHX_LOG_INFO("RELAY_AUDIT %s checks=%u failures=%u", failures_ ? "FAIL" : "PASS", checks_, failures_);
            app.request_quit();
        }
    }
public:
    void on_configure(Config& config) override {
        config.title = "Lantern Relay"; config.width = 240; config.height = 160;
        config.max_entities = 128; config.frame_scratch = 4096;
        if (config.total_ram > (2u << 20)) config.total_ram = 2u << 20;
    }
    void on_start(App& app) override {
        const auto result = ResourceCache::create(app.mem().persistent());
        if (!result) { app.request_quit(); return; }
        resources_ = result.unwrap();
        if (resources_->mount(app.platform(), "build/lantern_relay.phxp") != Status::Ok ||
            !load_font(app.render(), *resources_, "font"_hash, font_)) { app.request_quit(); return; }
        // Public fixed-grid font configuration: explicit project choice, not an engine patch.
        // The generated proportional-font/PPU defect remains a separate audit finding.
        font_.glyphs = nullptr; font_.advance = 6;
        vars_.game = this; dialogue_.load(app.render(), *resources_, "dialogue"_hash);
        physics_.set_gravity({s_from_int(0), s_from_int(420)});
        player_system_.app = &app; player_system_.resources = resources_;
        SaveRecord record; save_available_ = read_save(app, record);
        if (auto music = resources_->sound("theme"_hash)) app.audio().play_music(to_sound(music.unwrap()), 0.35f);
        audit_ = std::getenv("PHX_RELAY_TEST") != nullptr;
    }
    void on_fixed_update(App& app, scalar dt) override {
        ++updates_;
        switch (action_) {
            case Action::NewGame: start(app, false); break;
            case Action::Continue: start(app, true); break;
            case Action::Resume: screen_ = Screen::Play; break;
            case Action::SaveTitle: save(app); screen_ = Screen::Title; break;
            case Action::Title: screen_ = Screen::Title; break;
            case Action::Quit: app.request_quit(); break;
            default: break;
        }
        action_ = Action::None;
        InputState test_input;
        if (audit_) audit_step(app, test_input);
        const InputState& input = audit_ ? test_input : app.input();
        if (dialogue_.active()) { dialogue_.update(input, vars_); return; }
        if (screen_ == Screen::Play && input.just(Button::Start)) { screen_ = Screen::Pause; ui_.set_focus(0); return; }
        if (screen_ != Screen::Play) return;
        if (cooldown_) --cooldown_;
        player_system_.input = &input;
        player_system_.tick(app.world(), dt); enemy_system_.tick(app.world(), dt);
        Hit hits[32]; const uint32_t count = physics_.step(app.world(), dt, {hits, 32});
        contacts(app, {hits, count}, input);
        const auto* t = app.world().get<Transform>(player_);
        const auto* c = app.world().get<AABBColl>(player_);
        if (t && c && (physics_.tile_flags_in(aabb::from_center(t->pos, c->half)) & kTileHazard)) damage(app);
        animations_.tick(app.world(), dt);
    }
    void on_render(App& app, scalar) override {
        auto& renderer = app.render(); renderer.begin_frame(Camera2D{});
        if (level_.loaded() && screen_ != Screen::Title) { level_.draw(renderer); draw_sprites(app.world(), renderer); }
        ui_.begin(renderer, app.input());
        const auto text = [&](int x, int y, const char* value) { ui_.text({s_from_int(x), s_from_int(y)}, font_, value); };
        const auto button = [&](int index, const char* label, Action action) {
            char caption[48]; std::snprintf(caption, sizeof(caption), "%s%s", ui_.focus() == index ? "> " : "  ", label);
            if (ui_.button({{s_from_int(28), s_from_int(62 + index * 18)}, {s_from_int(184), s_from_int(14)}}, font_, caption)) action_ = action;
        };
        if (screen_ == Screen::Title) {
            text(72, 22, "LANTERN RELAY"); text(24, 42, "COLLECT 2 LIGHTS. REACH DOOR.");
            button(0, "PLAY", Action::NewGame); button(1, save_available_ ? "CONTINUE" : "CONTINUE (NO SAVE)", Action::Continue);
            button(2, "QUIT", Action::Quit);
        } else if (screen_ == Screen::Pause) {
            text(90, 36, "PAUSED"); button(0, "RESUME", Action::Resume);
            button(1, "RESTART", Action::NewGame); button(2, "SAVE AND TITLE", Action::SaveTitle);
        } else if (screen_ == Screen::Won || screen_ == Screen::Lost) {
            text(72, 36, screen_ == Screen::Won ? "RELAY COMPLETE" : "RELAY LOST");
            button(0, "RETRY", Action::NewGame); button(1, "TITLE", Action::Title);
        } else {
            char caption[40]; std::snprintf(caption, sizeof(caption), "LIGHTS %d/2  HEALTH %d", int(coins_), int(health_)); text(4, 4, caption);
            text(4, 148, "ARROWS MOVE  Z JUMP  UP TALK");
        }
        if (dialogue_.active()) dialogue_.render(ui_, font_, 240, 160);
        ui_.end(); renderer.end_frame();
    }
};
}
PHX_GAME(relay::LanternRelayGame);
