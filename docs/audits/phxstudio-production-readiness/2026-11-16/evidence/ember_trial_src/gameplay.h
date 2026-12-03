// src/gameplay.h — Ember Trial's own components and rules (audit project: public engine API only).
#ifndef EMBER_TRIAL_GAMEPLAY_H
#define EMBER_TRIAL_GAMEPLAY_H

#include "phx/runtime/flow.h"
#include "phx/ecs/reflect.h"

namespace ember {

// Hit points for the player. Authored per prefab / per spawn (Health_hp).
struct Health {
    int16_t hp = 3;
    int16_t invuln_ticks = 45;      // grace period after a hit
    int16_t cooldown = 0;           // state
};

// An enemy the player defeats by landing on it; touching it any other way costs a hit point.
struct Stompable {
    phx::scalar   bounce = phx::s_from_int(160);   // the player's rebound speed, px/s
    int16_t       score  = 10;
    phx::NameHash sound  = 0;
    bool          armoured = false;                // true: cannot be stomped
};

// Custom AI: hovers up and down around where it spawned.
struct Hover {
    phx::scalar speed = phx::s_from_int(20);       // px/s
    int16_t     range = 12;                        // px either side
    // state
    phx::scalar home_y{};
    int8_t      dir = 1;
    bool        homed = false;
};

struct Rules {
    int32_t stomps = 0, hurts = 0;
    // One fixed step of the game's own rules; call after flow.update(). Returns true when the
    // player ran out of hit points this step.
    bool step(phx::App& app, phx::GameFlow& flow, phx::ResourceCache& res, phx::scalar dt);
    int16_t player_hp(phx::App& app, phx::GameFlow& flow) const;
};

} // namespace ember
#endif
