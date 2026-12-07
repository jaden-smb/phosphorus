// engine/runtime/src/budget.cpp — the budget report (phx/runtime/budget.h). Host-only.
#include "phx/runtime/budget.h"
#include "phx/core/caps.h"
#include "phx/core/log.h"

#include <cstdio>
#include <string_view>

namespace phx {

namespace {
std::string_view component_name(std::string_view signature) {
    if (const auto pos = signature.find("C = "); pos != signature.npos) {
        signature.remove_prefix(pos + 4);
        auto end = signature.find(';');  // GCC may append substitutions for other types
        if (end == signature.npos) end = signature.rfind(']');
        return signature.substr(0, end);
    }
    constexpr std::string_view prefix = "World::store<";
    if (const auto pos = signature.find(prefix); pos != signature.npos) {
        signature.remove_prefix(pos + prefix.size());
        return signature.substr(0, signature.rfind('>'));
    }
    return signature;
}

void json_string(FILE* f, std::string_view s) {
    std::fputc('"', f);
    for (unsigned char c : s) {
        if (c == '"' || c == '\\') std::fputc('\\', f);
        std::fputc(c < 32 ? ' ' : c, f);
    }
    std::fputc('"', f);
}
} // namespace

bool write_budget_report(App& app, const TargetProfile& target, const char* path, uint32_t host_only,
                         Span<const ecs::StoreAllocation> stores) {
    FILE* f = std::fopen(path, "wb");
    if (!f) return false;
    const Config& c = app.config();
    const RuntimePeaks& p = app.peaks();
    const Caps k = caps();
    const uint32_t max_ents = c.max_entities ? c.max_entities : k.max_entities;
    const uint32_t max_sprites = target.max_sprites ? target.max_sprites : k.max_sprites;
    const uint32_t channels = target.audio_channels ? target.audio_channels : k.audio_channels;
    const bool exhausted = !stores.empty() && stores[stores.size() - 1].failed;
    const uint64_t used = exhausted ? app.mem().used() : p.arena_used;
    const uint64_t capacity = exhausted ? app.mem().total_capacity() : p.arena_capacity;
    char title[96];                                       // the title as a JSON string body
    size_t n = 0;
    for (const char* s = c.title ? c.title : ""; *s && n + 2 < sizeof(title); ++s) {
        if (*s == '"' || *s == '\\') title[n++] = '\\';
        title[n++] = (unsigned char)*s < 32 ? ' ' : *s;
    }
    title[n] = 0;
    std::fprintf(f,
        "{ \"budget\": 1, \"target\": \"%s\", \"title\": \"%s\", \"frames\": %llu, \"width\": %d, \"height\": %d,\n"
        "  \"arena\": { \"used\": %llu, \"capacity\": %llu },\n"
        "  \"frame_scratch\": { \"peak\": %u, \"capacity\": %u },\n"
        "  \"entities\": { \"peak\": %u, \"max\": %u },\n"
        "  \"sprites\": { \"peak\": %u, \"max\": %u, \"dropped\": %u },\n"
        "  \"tiles_peak\": %u, \"batches_peak\": %u,\n"
        "  \"audio\": { \"sounds\": %u, \"peak\": %d, \"channels\": %u },\n"
        "  \"log\": { \"warnings\": %u, \"errors\": %u },\n"
        "  \"ecs\": { \"stores\": [",
        target.name ? target.name : "", title, (unsigned long long)app.frame(), int(c.width), int(c.height),
        (unsigned long long)(used > host_only ? used - host_only : 0),
        (unsigned long long)(capacity > host_only ? capacity - host_only : 0),
        p.frame_scratch, unsigned(c.frame_scratch),
        p.entities, max_ents,
        p.sprites, unsigned(max_sprites), p.sprites_dropped,
        p.tiles, p.batches,
        unsigned(app.audio().plays()), int(app.audio().peak()), unsigned(channels),
        log_count(LogLevel::Warn), log_count(LogLevel::Error));
    for (size_t i = 0; i < stores.size(); ++i) {
        const auto& store = stores[i];
        std::fprintf(f, "%s\n    { \"name\": ", i ? "," : "");
        json_string(f, component_name(store.signature));
        std::fprintf(f, ", \"bytes\": %zu, \"failed\": %s }", store.bytes, store.failed ? "true" : "false");
    }
    std::fprintf(f, " ] } }\n");
    return std::fclose(f) == 0;
}

} // namespace phx
