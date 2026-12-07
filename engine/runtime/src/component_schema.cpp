// engine/runtime/src/component_schema.cpp — write the program's reflected components
// (phx/ecs/reflect.h) as JSON for tools: names, fields, types and the C++ defaults. The desktop
// entry calls it when PHX_DUMP_COMPONENTS names a file (`make game` does, so Phosphorus Studio can
// show a game's components). Host-only: linked by desktop builds, never by a ROM or an EBOOT.
#include "phx/runtime/main.h"
#include "phx/runtime/field_schema.h"

#include <cstdio>

namespace phx {

bool write_component_schema(const char* path) {
    FILE* f = std::fopen(path, "wb");
    if (!f) return false;
    std::fprintf(f, "{ \"components\": [");
    for (uint32_t i = 0; i < reflected_count(); ++i) {
        const ComponentInfo& c = *reflected_at(i);
        std::fprintf(f, "%s\n  { \"name\": \"%s\", \"size\": %u, \"fields\": [", i ? "," : "", c.name, unsigned(c.size));
        struct Export { FILE* file; const ComponentInfo& component; } export_data{ f, c };
        c.visit_default(&export_data, [](void* context, const void* data) {
            const auto& e = *static_cast<Export*>(context);
            const auto& c = e.component;
            for (uint8_t k = 0; k < c.field_count; ++k) {
                const FieldInfo& fi = c.fields[k];
                const double value = schema_detail::default_of(fi, data);
                std::fprintf(e.file, "%s\n    { \"name\": \"%s\", \"type\": \"%s\", ", k ? "," : "",
                             fi.name, schema_detail::type_name(fi.type));
                if (fi.type == FieldType::Hash)
                    std::fprintf(e.file, "\"has_default\": %s }", value != 0 ? "true" : "false");
                else
                    std::fprintf(e.file, fi.type == FieldType::Scalar ? "\"default\": %.9g }" : "\"default\": %.0f }", value);
            }
        });
        std::fprintf(f, " ] }");
    }
    std::fprintf(f, "\n] }\n");
    return std::fclose(f) == 0;
}

} // namespace phx
