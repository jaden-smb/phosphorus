#ifndef LANTERN_RELAY_GAMEPLAY_H
#define LANTERN_RELAY_GAMEPLAY_H
#include "phx/runtime/app.h"
#include "phx/runtime/level.h"
#include "phx/runtime/behaviours.h"

namespace relay {
using namespace phx;

struct RelayAgent {
    scalar speed = s_from_int(80);
    scalar jump = s_from_int(200);
    int16_t required = 1;
    bool enabled = true;
    NameHash goal = "relay_win"_hash;
};

struct RelayEnemy {
    scalar speed = s_from_int(24);
    int16_t range = 28;
    scalar origin{};
    int8_t direction = 1;
    bool initialized = false;
};

class PlayerSystem final : public ecs::System {
public:
    App* app = nullptr;
    ResourceCache* resources = nullptr;
    const InputState* input = nullptr;
    uint32_t jumps = 0;
    void tick(ecs::World&, scalar dt) override;
};

class EnemySystem final : public ecs::System {
public:
    void tick(ecs::World&, scalar dt) override;
};
}
#endif
