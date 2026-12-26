#pragma once
#include "hlym98.h"
#include <algorithm>

// Local reassignable pool, not a movement veto. Only unique, current front
// members on a short land march participate. All choices vanish at batch end.
namespace hlym99 {
using hlym95::U;
inline bool enabled=false;
inline std::atomic<U> eligible{},kept{},cuts{};
inline bool land(unsigned p) noexcept {
    return p && p<hlym97::provinces && geo120::get().offsets[p]<geo120::get().offsets[p+1];
}
inline bool step(unsigned a,unsigned b) noexcept {
    if(!land(a)||!land(b))return false;
    for(auto i=geo120::get().offsets[a];i<geo120::get().offsets[a+1];++i)
        if(geo120::get().neighbors[i]==b)return true;
    return false;
}
struct Seat {
    unsigned army,front;
    uint16_t index,steps;
    bool operator<(const Seat& b) const noexcept {
        if(army!=b.army)return army<b.army;
        if(front!=b.front)return front<b.front;
        if(steps!=b.steps)return steps<b.steps;
        return index<b.index;
    }
};
struct Pool {
    Seat data[4096];
    unsigned used=0;
    void offer(unsigned index,const hlym98::Row& x) noexcept {
        if(used>=4096||!x.army||!x.front||x.flags||!x.steps||x.steps>4||x.province==x.end||
           !step(x.province,x.next)||!land(x.end))return;
        data[used++]={x.army,x.front,uint16_t(index),uint16_t(x.steps)};
    }
    bool observe(unsigned index,hlym95::Ptr u,hlym98::Row& row) noexcept {
        if(hlym95::field<unsigned>(u,0x20c)>4)return false;
        if(!hlym98::read(u,row))return false;
        // Require the whole short path to follow known land edges.
        auto path=hlym95::field<const unsigned*>(u,0x200);
        for(unsigned i=1;i<row.steps;++i)if(!step(path[i-1],path[i]))return true;
        offer(index,row);
        return true;
    }
    unsigned vote(uint8_t* votes) noexcept {
        std::sort(data,data+used);
        unsigned held=0;
        for(unsigned i=0,j;i<used;i=j){
            j=i+1;
            while(j<used&&data[i].army==data[j].army&&data[i].front==data[j].front)++j;
            // Leave at least 15% available (round up), including every singleton.
            // Prioritize finishing nearby marches. Do not reorder the game list.
            const unsigned n=(j-i)*85/100;
            for(unsigned k=0;k<n;++k)votes[data[i+k].index]=hlym95::Transit;
            held+=n;
        }
        return held;
    }
};
}

