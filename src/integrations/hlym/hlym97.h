#pragma once
#include <intrin.h>
#include "hlym95.h"
#include "geo120.h"

// HQ97: sparse contact set published by one GER ledger pass. No order handles,
// country pointers or division IDs survive the collector. Each key is a place.
namespace hlym97 {
using hlym95::U;
constexpr unsigned states=hlym95::N, capacity=4096;
struct Board {
    U stamp;
    unsigned count;
    bool changed[states];
    bool local100, joint107, handoff108, rear[states]; // current owner-checked rear ring only
    uint16_t first[states];
    struct Pair {uint16_t to,next;} pairs[capacity+1];
    bool has(unsigned src,unsigned dst) const noexcept {
        if(!src||src>=states||!dst||dst>=states)return false;
        for(auto i=first[src];i;i=pairs[i].next)
            if(pairs[i].to==dst)return true;
        return false;
    }
    bool add(unsigned src,unsigned dst) noexcept {
        if(!src||src>=states||!dst||dst>=states||count>=capacity||has(src,dst))return false;
        pairs[++count]={uint16_t(dst),first[src]};
        first[src]=uint16_t(count);
        return true;
    }
};
inline Board pending{},published{};
inline std::atomic_flag gate=ATOMIC_FLAG_INIT;
inline std::atomic<U> sequence{},sweeps{},links{},invalid{},faced{},unassigned{},moving{},anchors{},surge{},mixed{},cuts{};
inline bool accepting=false;
// Writers run inside the HQ93 guard. Only the publication copy is shared.
inline void publish() noexcept {
    while(gate.test_and_set(std::memory_order_acquire)){
        while(gate.test(std::memory_order_relaxed))_mm_pause();
    }
    published=pending;
    sequence.fetch_add(1,std::memory_order_release);
    gate.clear(std::memory_order_release);
}
inline void reset() noexcept {
    pending={};accepting=false;publish();
}
inline void begin(U now) noexcept {
    reset();pending.stamp=now;accepting=true;
}
inline bool record(int a,int b,U now,bool fresh=false) noexcept {
    if(!accepting||now!=pending.stamp||a<=0||b<=0||!pending.add(unsigned(a),unsigned(b))){
        ++invalid;accepting=false;return false;
    }
    if(fresh)pending.changed[a]=true;
    return true;
}
inline bool finish(int count,U now) noexcept {
    bool valid=accepting&&pending.stamp==now&&count>=0&&unsigned(count)==pending.count;
    accepting=false;
    if(!valid){++invalid;return false;}
    publish();++sweeps;links+=pending.count;
    return true;
}
inline U snapshot(Board& b,U now,bool local=false) noexcept {
    if(gate.test_and_set(std::memory_order_acquire))return 0;
    U version=0;
    if((published.count||(local&&published.local100))&&hlym95::recent(published.stamp,now,36)){
        b=published;version=sequence.load(std::memory_order_relaxed);
    }
    gate.clear(std::memory_order_release);
    return version;
}
constexpr unsigned provinces=geo120::cap;
static_assert(provinces+states<65536);
inline unsigned place(const Board& b,unsigned pid,unsigned sid,const unsigned short* map,size_t size) noexcept {
    if(!pid||pid>=provinces||!sid||sid>=states||!b.first[sid])return 0;
    // Shared or contested states: at most one fallback per state, never
    // presume that every province in it is an enemy contact.
    for(auto i=geo120::get().offsets[pid];i<geo120::get().offsets[pid+1];++i){
        const auto neighborPid=geo120::get().neighbors[i];
        if(neighborPid<size && map[neighborPid]!=sid && b.has(sid,map[neighborPid]))return pid;
    }
    return b.has(sid,sid)?provinces+sid:0;
}
// Count only eligible, ordered stationary candidates. Old HQ95 votes already
// cover seats. A new edge or confirmed drain keeps half for the handover;
// otherwise keep just one. A mixed state has no exact contact geometry.
struct Coverage {
    int16_t balance[provinces+states]{};
    uint16_t touched[4096];
    unsigned used{};
    bool listed[provinces+states]{};
    void reset() noexcept {
        while(used){auto k=touched[--used];balance[k]=0;listed[k]=false;}
    }
    void count(unsigned key,bool safe,bool urgent) noexcept {
        if(!listed[key]){touched[used++]=uint16_t(key);listed[key]=true;}
        auto& d=balance[key];
        if(urgent && key<provinces)d+=safe?-1:1;
        else if(safe)d=-1;
        else if(d==0)d=1;
    }
    bool claim(unsigned key) noexcept {
        if(!key||balance[key]<=0)return false;
        balance[key]-=2;
        return true;
    }
};
}
