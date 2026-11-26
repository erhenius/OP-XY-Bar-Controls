#pragma once
#include <opxy/types.hpp>
#include <cassert>
namespace opxy { namespace platform {
using Address = __UINTPTR_TYPE__;
extern Address active;
extern u32 busy, generation;
inline Address word(u32 addr) {
    if (addr == 0x840a0524) return active;
    if (addr == 0x840a0528) return busy;
    assert(addr == 0x840a0530);
    return generation;
}
notes::Container* original_lookup(void*);
inline u32 construct(u32 a,u32 b,u32 c,u32 d,u32 e) { return a+b+c+d+e; }
template <class Function> Function* stock(u32 addr);
template <> inline decltype(construct)* stock<decltype(construct)>(u32 addr) {
    assert(addr == 0x8fed52b4);
    return &construct;
}
template <> inline decltype(original_lookup)* stock<decltype(original_lookup)>(u32 addr) {
    assert(addr == 0x8d5ab800);
    return &original_lookup;
}
}}
