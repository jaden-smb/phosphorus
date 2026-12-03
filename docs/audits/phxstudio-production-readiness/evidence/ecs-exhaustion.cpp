// Diagnostic only: a valid World exhausts its arena when lazily adding a component store.
#include "phx/ecs/world.h"
#include <cstdio>
struct LargeComponent { unsigned char bytes[1024]{}; };
int main() {
    alignas(16) unsigned char storage[8192]{};
    phx::ArenaAllocator arena;
    arena.init(storage, sizeof(storage));
    auto result = phx::ecs::World::create(arena, 32);
    if (!result) return 2;
    auto* world = result.unwrap();
    auto entity = world->spawn();
    std::fprintf(stderr, "World created successfully; used=%zu, capacity=%zu; adding 32 x 1024-byte component store\n", arena.used(), arena.capacity());
    world->add<LargeComponent>(entity);
}
