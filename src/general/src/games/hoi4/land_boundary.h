#pragma once
#include "command_route.h"
#include <vector>

namespace heaf::route {
// A failed search can suggest a partition, but never a future answer.
// Re-read every outward edge under the *current* query. One possible
// crossing, dynamic predicate or malformed adjacency cancels the shortcut.
struct Boundary {
    std::vector<uint8_t> inside;
    std::vector<uint16_t> area;
    Q tick{};
    void capture(Q stamp,int n,const U* closed,U gen) noexcept {
        tick=0;
        try {
            inside.resize(n);
            area.clear();area.reserve(n);
            for(int i=0;i<n;++i){
                inside[i]=uint8_t(closed[i]==gen);
                if(inside[i])area.push_back(uint16_t(i));
            }
            tick=stamp;
        }catch(...){area.clear();}
    }
    template<class Test> bool sealed(Q stamp,int n,int from,int to,P const* map,Test possible) const noexcept {
        if(!stamp || stamp!=tick || !map || size_t(n)!=inside.size() || area.empty() ||
           unsigned(from)>=unsigned(n) || unsigned(to)>=unsigned(n) || !inside[from] || inside[to])return false;
        for(unsigned i:area){
            if(!map[i])return false;
            auto def=read<P>(map[i],0xb8);
            if(!def)return false;
            int degree=read<int>(def,0x7c);
            P edge=read<P>(def,0x70);
            if(unsigned(degree)>256 || (degree && !edge))return false;
            for(int j=0;j<degree;++j,edge+=48){
                U id=read<U>(edge,8);
                if(id>=unsigned(n))return false;
                if(inside[id] || !read<I>(edge,24))continue;
                if(!map[id] || read<int>(map[id],0x17c) || possible(map[i],map[id],edge))return false;
            }
        }
        return true;
    }
};
inline thread_local Boundary boundary;
inline Count sealedHits{},sealedChecks{},sealedErrors{},divisionSaved{};
inline bool dominated(I cost,I length,I velocity,I best) noexcept {
    if(cost<0 || length<1 || velocity<1 || length>INT32_MAX || velocity>INT32_MAX ||
        cost>INT64_MAX-200000LL*INT32_MAX)return false;
    // Positive integer quotient. A zero-cost edge must still be visited.
    const I delta=best<=cost?1:best-cost;
    return delta<=INT32_MAX && delta*velocity<=length*100000;
}
}
