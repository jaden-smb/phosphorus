// src/gameplay.cpp — Ember Trial's rules (audit project: public engine API only).
#include "gameplay.h"
#include "phx/runtime/app.h"
#include "phx/runtime/audio.h"
#include "phx/resource/cache.h"
#include "phx/core/log.h"

using namespace phx;
using ember::Health;
using ember::Stompable;
using ember::Hover;

PHX_COMPONENT(Health, PHX_FIELD(Health, hp), PHX_FIELD(Health, invuln_ticks));
PHX_COMPONENT(Stompable, PHX_FIELD(Stompable, bounce), PHX_FIELD(Stompable, score),
              PHX_FIELD_HASH(Stompable, sound), PHX_FIELD(Stompable, armoured));
PHX_COMPONENT(Hover, PHX_FIELD(Hover, speed), PHX_FIELD(Hover, range));

namespace ember {

int16_t Rules::player_hp(App& app, GameFlow& flow) const {
    const ecs::Entity p = flow.behaviours().player();
    const Health* h = p != ecs::kInvalid ? app.world().get<Health>(p) : nullptr;
    return h ? h->hp : 0;
}

bool Rules::step(App& app, GameFlow& flow, ResourceCache& res, scalar dt) {
    ecs::World& w = app.world();
    Behaviours& beh = flow.behaviours();

    // custom AI system
    w.each<Hover, Transform>([&](ecs::Entity, Hover& hv, Transform& t) {
        if (!hv.homed) { hv.homed = true; hv.home_y = t.pos.y; }
        t.pos.y = t.pos.y + hv.speed * dt * s_from_int(hv.dir);
        if (t.pos.y > hv.home_y + s_from_int(hv.range)) hv.dir = -1;
        if (t.pos.y < hv.home_y - s_from_int(hv.range)) hv.dir = 1;
    });

    const ecs::Entity player = beh.player();
    if (player == ecs::kInvalid || !w.is_alive(player)) return false;
    Health* hp = w.get<Health>(player);
    Body* body = w.get<Body>(player);
    const Transform* pt = w.get<Transform>(player);
    if (!hp || !body || !pt) return false;
    if (hp->cooldown > 0) --hp->cooldown;

    // custom contact rule, from this step's physics contacts
    for (const Hit& h : beh.hits()) {
        const ecs::Entity o = h.a == player ? h.b : h.b == player ? h.a : ecs::kInvalid;
        if (o == ecs::kInvalid || !w.is_alive(o)) continue;
        const Stompable* st = w.get<Stompable>(o);
        const Transform* ot = w.get<Transform>(o);
        if (!st || !ot) continue;
        const bool from_above = body->vel.y > s_from_int(0) && pt->pos.y < ot->pos.y;
        if (from_above && !st->armoured) {
            body->vel.y = s_from_int(0) - st->bounce;
            beh.set_counter("score"_hash, beh.counter("score"_hash) + st->score);
            if (st->sound) if (auto s = res.sound(st->sound)) app.audio().play(to_sound(s.unwrap()));
            w.defer().despawn(o);
            ++stomps;
            PHX_LOG_INFO("ember: stomp #%d score=%d", int(stomps), int(beh.counter("score"_hash)));
        } else if (hp->cooldown == 0) {
            hp->hp = int16_t(hp->hp - 1);
            hp->cooldown = hp->invuln_ticks;
            ++hurts;
            anim_trigger(w, player, "hurt"_hash);
            PHX_LOG_INFO("ember: hurt #%d hp=%d", int(hurts), int(hp->hp));
            if (hp->hp <= 0) return true;
        }
    }
    return false;
}

} // namespace emberint broken =
