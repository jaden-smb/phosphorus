// Installed into a generated project by test_project_play_from.py and run on the desktop entry.
#include "phx/runtime/main.h"
#include "phx/runtime/flow.h"

#include <cstdio>
#include <cstdlib>

using namespace phx;

namespace {
void require(bool condition, const char* message) {
    if (condition) return;
    std::fprintf(stderr, "Play from here: FAIL: %s\n", message);
    std::exit(1);
}

struct PlayFromCheck final : Game {
    GameFlow flow;

    void on_start(App& app) override {
        int x = 0, y = 0;
        const char* point = std::getenv("PHX_PLAY_FROM");
        require(point && std::sscanf(point, "%d,%d", &x, &y) == 2, "missing test coordinates");
        auto* res = ResourceCache::create(app.mem().persistent()).unwrap();
        require(res->mount(app.platform(), "build/play_from_check.phxp") == Status::Ok, "mount project bundle");
        require(flow.start(app, *res) == Status::Ok, "start project flow");
        require(flow.screen() == "cavern"_hash && flow.in_level(), "start in the later flow screen");
        const auto player = flow.behaviours().player();
        require(player != ecs::kInvalid && player == flow.level().find_named(app.world(), "cave_player"_hash),
                "spawn the player from the later map");
        const auto at_point = [&](const Transform* t) {
            return t && t->pos.x == s_from_int(x) && t->pos.y == s_from_int(y);
        };
        auto* t = app.world().get<Transform>(player);
        require(at_point(t), "spawn at the requested coordinates");
        t->pos.x = s_from_int(x + 1);
        flow.behaviours().respawn(app);
        require(at_point(t), "respawn at the requested coordinates");

        require(flow.go(app, "level1"_hash) && flow.in_level(), "visit the first level");
        require(flow.go(app, "cavern"_hash) && flow.in_level(), "return to the later level");
        const auto* returned = app.world().get<Transform>(flow.behaviours().player());
        require(returned && !at_point(returned), "consume the override only once");
        std::puts("Play from here: PASS");
        app.request_quit();
    }
};
} // namespace

PHX_GAME(PlayFromCheck);
