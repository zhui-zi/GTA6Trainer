#pragma once
#include <cstdint>
#include <cstring>

using Any  = uint64_t;
using Hash = uint32_t;
using BOOL = int;

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#pragma pack(push, 1)
// GTA VI script entity reference: 16 bytes (2 VM cells).
struct Entity {
    uint64_t a = 0;
    uint64_t b = 0;

    bool valid() const { return a != 0 || b != 0; }
    bool operator==(const Entity& o) const { return a == o.a && b == o.b; }
    bool operator!=(const Entity& o) const { return !(*this == o); }
};

using Ped     = Entity;
using Vehicle = Entity;
using Object  = Entity;

// GTA VI script Vector3: 16 bytes (x,y in cell 0; z,_w in cell 1).
struct Vector3 {
    float x  = 0.0f;
    float y  = 0.0f;
    float z  = 0.0f;
    float _w = 0.0f;
};
#pragma pack(pop)

static_assert(sizeof(Entity) == 16, "GTA VI Entity must be 16 bytes");
static_assert(sizeof(Vector3) == 16, "GTA VI Vector3 must be 16 bytes");

struct NativeContext {
    uint64_t* args;
    uint64_t* ret;
    int32_t   argc;
    int32_t   retc;
};

using NativeHandler = void (*)(NativeContext*);

// Jenkins one-at-a-time hash (case-insensitive ASCII, standard RAGE hash).
inline Hash joaat(const char* s) {
    uint32_t h = 0;
    if (!s) return 0;
    for (; *s; ++s) {
        unsigned char c = static_cast<unsigned char>(*s);
        if (c >= 'A' && c <= 'Z') c = static_cast<unsigned char>(c - 'A' + 'a');
        h += c;
        h += (h << 10);
        h ^= (h >> 6);
    }
    h += (h << 3);
    h ^= (h >> 11);
    h += (h << 15);
    return h;
}
