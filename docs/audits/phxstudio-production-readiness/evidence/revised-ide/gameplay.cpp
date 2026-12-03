#include "gameplay.h"

namespace relay {
PHX_COMPONENT(RelayAgent, PHX_FIELD(RelayAgent, speed), PHX_FIELD(RelayAgent, jump),
              PHX_FIELD(RelayAgent, required), PHX_FIELD(RelayAgent, enabled), PHX_FIELD_HASH(RelayAgent, goal));
PHX_COMPONENT(RelayEnemy, PHX_FIELD(RelayEnemy, speed), PHX_FIELD(RelayEnemy, range));

void PlayerSystem::tick(ecs::World& world, scalar) {
    if (!app || !input) return;
    world.each<RelayAgent, Transform, Body>([&](ecs::Entity e, RelayAgent& a, Transform&, Body& b) {
        if (!a.enabled) { b.vel.x = s_from_int(0); return; }
        const int direction = int(input->down(Button::Right)) - int(input->down(Button::Left));
        b.vel.x = a.speed * s_from_int(direction);
        const bool jumping = input->just(Button::A) && b.on_ground;
        if (jumping) {
            b.vel.y = -a.jump;
            ++jumps;
            if (resources) if (auto sound = resources->sound("jump"_hash)) app->audio().play(to_sound(sound.unwrap()));
        }
        if (auto* sprite = world.get<SpriteRenderer>(e))
            if (direction) sprite->flags = direction < 0 ? uint16_t(kFlipX) : uint16_t(0);
        if (jumping) anim_trigger(world, e, "jump"_hash);
        else if (!b.on_ground) anim_trigger(world, e, "fall"_hash);
        else {
            if (auto* animator = world.get<Animator>(e))
                if (animator->clip == 2) anim_trigger(world, e, "land"_hash);
            anim_trigger(world, e, direction ? "move"_hash : "stop"_hash);
        }
    });
}

void EnemySystem::tick(ecs::World& world, scalar) {
    world.each<RelayEnemy, Transform, Body>([](ecs::Entity, RelayEnemy& enemy, Transform& t, Body& b) {
        if (!enemy.initialized) { enemy.origin = t.pos.x; enemy.initialized = true; }
        if (t.pos.x >= enemy.origin + s_from_int(enemy.range)) enemy.direction = -1;
        if (t.pos.x <= enemy.origin - s_from_int(enemy.range)) enemy.direction = 1;
        b.vel.x = enemy.speed * s_from_int(enemy.direction);
    });
}
}
