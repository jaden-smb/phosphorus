// Host schema consumers share the reflected field types and default-value decoding.
#ifndef PHX_RUNTIME_FIELD_SCHEMA_H
#define PHX_RUNTIME_FIELD_SCHEMA_H

#include "phx/ecs/reflect.h"

#include <cstring>

namespace phx::schema_detail {

inline const char* type_name(FieldType t) {
    switch (t) {
        case FieldType::I8:     return "i8";
        case FieldType::U8:     return "u8";
        case FieldType::I16:    return "i16";
        case FieldType::U16:    return "u16";
        case FieldType::I32:    return "i32";
        case FieldType::U32:    return "u32";
        case FieldType::Bool:   return "bool";
        case FieldType::Scalar: return "scalar";
        case FieldType::Hash:   return "hash";
    }
    return "i32";
}

inline double default_of(const FieldInfo& f, const void* instance) {
    const auto* p = static_cast<const uint8_t*>(instance) + f.offset;
    switch (f.type) {
        case FieldType::I8:   { int8_t v;   std::memcpy(&v, p, 1); return v; }
        case FieldType::U8:   { uint8_t v;  std::memcpy(&v, p, 1); return v; }
        case FieldType::I16:  { int16_t v;  std::memcpy(&v, p, 2); return v; }
        case FieldType::U16:  { uint16_t v; std::memcpy(&v, p, 2); return v; }
        case FieldType::I32:  { int32_t v;  std::memcpy(&v, p, 4); return v; }
        case FieldType::Hash:
        case FieldType::U32:  { uint32_t v; std::memcpy(&v, p, 4); return v; }
        case FieldType::Bool: { bool v;     std::memcpy(&v, p, sizeof(v)); return v ? 1 : 0; }
        case FieldType::Scalar: { scalar v; std::memcpy(&v, p, sizeof(v)); return s_to_double(v); }
    }
    return 0;
}

} // namespace phx::schema_detail
#endif // PHX_RUNTIME_FIELD_SCHEMA_H
