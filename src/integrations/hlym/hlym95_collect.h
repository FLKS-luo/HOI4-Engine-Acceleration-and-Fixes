#pragma once
#include "hlym97.h"
#include "hlym92.h"
#include "hlym99.h"
#include "hlym100.h"
// HOI4 Postern cd8b. Only newly collected, non-owning pairs are eligible.
// Never hold references after this callback; do not touch groups or orders.
namespace hlym95 {
inline constexpr unsigned collectRva=0x1af9f90;
inline bool compatible(Ptr p) noexcept {
    return !std::memcmp(p,"\x40\x55\x53\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57\x48\x8d\x6c\x24\xe1\x48\x81\xec\x98\x00\x00\x00\x4c\x8b\xfa\x4c\x8b\xf1",31)
        && !std::memcmp(p+0x19d,"\x8b\x93\xd8\x01\x00\x00",6)
        && !std::memcmp(p+0x411,"\x48\x89\x5d\x07\x48\x89\x75\x0f\x48\x8d\x55\x07\x49\x8b\xcf\xe8\xcb\x20\x74\xfe",20);
}
inline bool splitMatch(unsigned pid,unsigned sid) noexcept {
    switch(pid){
#include "hlym95_split.inc"
        default:return false;
    }
}
inline bool examine(List& list,Ptr gs,U now,unsigned active,const unsigned short* map,size_t size) noexcept {
    if(!gs||!list.items||list.n<1||list.n>4096||list.capacity<list.n)return false;
    const int calendar=field<int>(gs,0x468);
    if(calendar<=0)return false;
    uint8_t votes[4096];
    uint16_t keys[4096]{};
    // Same lifetime as rows: no engine pointers, overwritten before use.
    static thread_local hlym97::Board board;
    // A committed empty contact map is not a stale or missing ledger.
    // Only the continuity rule can consume it. Keep old gates unchanged.
    const U published=hlym97::snapshot(board,now,hlym100::continuity);
    const U revision=published&&board.count?published:0;
    static thread_local hlym97::Coverage covered;
    covered.reset();
    uint8_t tier[4096]{};
    static thread_local hlym99::Pool transit;
    transit.used=0;
    unsigned face=0,freeHere=0,walking=0,held=0,shared=0,urgentHeld=0;
    unsigned counts[5]{};
    unsigned tag=0;
    for(int i=0;i<list.n;++i){
        const auto u=list.items[i].unit;
        votes[i]=Pass;
        hlym100::rows[i].sampled=false;
        if(!u||field<int>(u,8)!=0)return false;
        const auto t=field<unsigned>(u,0x1d8);
        if(!i){
            if(!hlym92::german(gs,t))return true;
            tag=t;
        }
        if(tag!=t)return false;
        if(field<unsigned>(u,0x1e0)!=tag)continue;
        if(field<int>(u,0x20c)!=0){
            ++walking;
            if(revision&&hlym99::enabled)hlym100::rows[i].sampled=transit.observe(unsigned(i),u,hlym100::rows[i].r);
            continue;
        }
        if(field<uint8_t>(u,0x24c)||field<Ptr>(u,0x2f8))continue;
        auto loc=field<Ptr>(u,0x1f0);
        if(!loc)continue;
        auto pid=field<unsigned>(loc,0xa4);
        if(!pid||pid>=size)continue;
        const auto region=field<Ptr>(loc,0xc0);
        if(!region)continue;
        const auto sid=field<unsigned>(region,0x58);
        if(!sid||sid>=N||(map[pid]?sid!=map[pid]:!splitMatch(pid,sid)))continue;
        const int n=field<int>(loc,0x11c);
        if(n<1||n>8192)continue;
        if(n==1){
            auto units=field<Ptr>(loc,0x110);
            if(!units||field<Ptr>(units,0)!=u)continue;
        }
        auto g=field<Ptr>(u,0xc0);
        bool assigned=orders(g)||(g&&orders(field<Ptr>(g,0x1b8)));
        auto stamp=risk[sid].load();
        auto flags=recent(stamp>>2,now,48)?unsigned(stamp&3):0;
        int fights=field<int>(u,0x1b4);
        const auto vote=decide(assigned,fights>0&&fights<128,n,flags,
                              int64_t(calendar)-field<int>(u,0x160));
        votes[i]=uint8_t(vote);
        ++counts[vote];
        if(revision){
            auto key=hlym97::place(board,pid,sid,map,size);
            if(key){
                ++face;
                if(vote==Free)++freeHere;
                else {
                    // All units with this key resolve to the same source.
                    if(key<hlym97::provinces&&(flags&2))board.changed[sid]=true;
                    covered.count(key,vote>=Battle,board.changed[sid]);
                    if(vote==Pass){keys[i]=uint16_t(key);tier[i]=uint8_t(key<hlym97::provinces&&board.changed[sid]);}
                }
            }
        }
    }
    ++batches;seen+=unsigned(list.n);single+=counts[Sole];combat+=counts[Battle];
    fresh+=counts[New];orphan+=counts[Free];
    // An existing protected soldier counts first regardless of list order.
    // Never strand an orderless group or stop a march. Apply a place floor
    // per batch, not a lock on the army.
    if(revision&&revision==hlym97::sequence.load(std::memory_order_acquire)){
        for(int i=0;i<list.n;++i)if(covered.claim(keys[i])){
            votes[i]=Anchor; ++held;urgentHeld+=tier[i];
            if(keys[i]>=hlym97::provinces)++shared;
        }
        hlym97::faced+=face;hlym97::unassigned+=freeHere;
        hlym97::anchors+=held;hlym97::surge+=urgentHeld;hlym97::mixed+=shared;
    }
    hlym97::moving+=walking;
    unsigned marching=0;
    if(transit.used && revision==hlym97::sequence.load(std::memory_order_acquire)){
        marching=transit.vote(votes);
        hlym99::eligible+=transit.used;hlym99::kept+=marching;
    }
    unsigned local=0,increment=0,fill108=0,regional=0;
    uint8_t why[4096];
    const bool copy=published&&board.local100&&hlym100::enabled;
    std::memset(why,copy&&hlym100::continuity?hlym116::NoCopy:hlym116::Dormant,list.n);
    if(copy)
        local=hlym100::collect(list,votes,board,published,now,map,size,increment,&fill108,regional,why);
    // The US focus can release a regional hold, never interrupt combat or
    // cancel a march. Retain incoming columns that already lead to America.
    unsigned freed=0;
    if(active==2){
        hq120::Focus focus{};
        {hlym93::Guard guard;if(hq120::live.active(now))focus=hq120::live;}
        if(focus.n){
            for(int i=0;i<list.n;i++){
                if(votes[i]<=Sole)continue; // Never release the last defender of a threatened province.
                auto u=list.items[i].unit;
                auto loc=field<Ptr>(u,0x1f0);if(!loc||field<int>(u,0x1b4))continue;
                unsigned p=field<unsigned>(loc,0xa4),steps=field<unsigned>(u,0x20c),dest=0;
                if(steps){
                    auto path=field<const unsigned*>(u,0x200);
                    if(!path||steps>8192||steps>field<unsigned>(u,0x208))continue;
                    unsigned q=path[steps-1];if(!q||q>=size||!map[q])continue;
                    dest=map[q];
                }
                if(p<size&&focus.away(map[p],dest)){votes[i]=Pass;why[i]=hlym116::Surplus;++freed;}
            }
        }
    }
    const unsigned removed=counts[Sole]+counts[Battle]+counts[New]+held+marching+local+regional;
    if(active==2&&removed&&mode(now)==2){
        if((held||marching||local||regional)&&published!=hlym97::sequence.load(std::memory_order_acquire))return true;
        if(freed){hlym93::Guard guard;hq120::released+=freed;}
        compact(list,votes);cut+=removed-freed;hlym97::cuts+=held;hlym99::cuts+=marching;hlym100::cuts+=local-increment-fill108;hlym100::cut108+=fill108;hlym100::cut107+=increment;
    }
    return true;
}
}

