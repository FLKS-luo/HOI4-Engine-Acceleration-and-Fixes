#pragma once
#include "heaf_core.h"

namespace heaf::mods {
struct Array {
    const uint8_t* items;
    int capacity;
    int size;
    Array(const uint8_t* data,size_t bytes):items(data),capacity(int(bytes/120)),size(capacity){}
};
static_assert(sizeof(Array)==16 && offsetof(Array,size)==12);
// The engine publishes a pointer plus a capacity and a live count. The
// flag cache covers only some IDs; its length is not a safe database bound.
inline unsigned count(const uint8_t* const* slot) noexcept {
    if(!slot || !*slot)return 0;
    const int n=read<int>(slot,12);
    return n>0 ? unsigned(n) : 0;
}
inline bool contains(const uint8_t* const* slot,uint32_t id) noexcept {return id<count(slot);}
inline bool canApply(const void* container,unsigned n) noexcept {
    const int blocks=read<int>(container,52);
    const auto data=read<const uint8_t*>(container,40);
    if(blocks<0 || (blocks && !data))return false;
    for(int k=0;k<blocks;++k){
        const auto rule=read<const uint8_t*>(data,64ull*k+24);
        if(!rule)return false;
        const int terms=read<int>(rule,452);
        const auto list=read<const uint8_t*>(rule,440);
        if(terms<0 || (terms && !list))return false;
        for(int j=0;j<terms;++j)if(read<uint32_t>(list,216ull*j)>=n)return false;
    }
    return true;
}
}
