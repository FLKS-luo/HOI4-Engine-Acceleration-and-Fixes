#pragma once
#include <intrin.h>
#include "hlym92.h"
#include "joint109.h"
#include "hlym97.h"
#include "hlym100_state.h"
#include "hq119.h"
#include "hq120.h"
#include "world.hpp"
#include "winter180.h"
// Synchronous single-player queries, no writes to the game, no persistent engine pointers.
// 10 fields: version, state, kind, 7 measurements. Numerical results read from one
// immutable snapshot per transaction, not seven calculations against a moving world.
namespace hlym93 {
using hlym92::scale;
using U=hlym92::U;
inline bool enabled=false;
inline constexpr unsigned limit=2048;
inline std::atomic<U> generation{1}, frames{}, rejected{}, flips{}, releases{}, echoes{}, vetoes{};
inline std::atomic_flag lock=ATOMIC_FLAG_INIT;
struct Guard {
    Guard() noexcept {while(lock.test_and_set(std::memory_order_acquire)){
        while(lock.test(std::memory_order_relaxed))_mm_pause();
    }}
    ~Guard() {lock.clear(std::memory_order_release);}
};
struct Track {
    U hour, turn, reversed;
    int band, zone, direction, stable;
};
struct State {
    Track edge, source;
    U inward,outward;
};
inline State states[limit]{};
struct Result { int score=0, release=0; bool retain=false,shake=false,in=false,out=false,press=false,damp=false; };
struct Reply { int64_t frame[10]; U generation,hour; Result result; bool valid; };
inline thread_local Reply cache{};
inline void reset() noexcept {
    Guard guard;
    generation.fetch_add(1,std::memory_order_release);
    joint109::reset();landing110::reset();industry110::clear();
    hlym95::clear();
    hlym100::clear();hq119::clear();hq120::clear();
    hlym97::reset();
    std::memset(states,0,sizeof(states));
    hlym92::lastAny.store(0);
    for(auto& t:hlym92::lastRoute)t.store(0,std::memory_order_relaxed);
}
inline void path(unsigned from,unsigned to,U now) noexcept {
    Guard guard;
    hlym92::route(to,now);
    // Unmapped endpoints and intra-state paths are not evidence of a crossing.
    if(!enabled||!now||!from||!to||from>=limit||to>=limit||from==to)return;
    hlym95::route(from,to,now);
    if(states[from].outward<now)states[from].outward=now;
    if(states[to].inward<now)states[to].inward=now;
}
inline bool recent(U t,U now,U ttl) noexcept {return t&&t<=now&&now-t<ttl;}
inline bool packet(const char* name,size_t len,int n,int64_t q) noexcept {
    if(q==9353*scale)return enabled&&hlym92::requested&&n==3&&len==9&&!std::memcmp(name,"hlym26bus",9);
    if(q>=9349*scale&&q<=9352*scale)
        return enabled&&hlym92::requested&&n==3&&len==9&&q%scale==0&&!std::memcmp(name,"hlym20bus",9);
    if(q>=9346*scale&&q<=9348*scale)
        return enabled&&hlym92::requested&&n==3&&len==9&&q%scale==0&&!std::memcmp(name,"hlym19bus",9);
    if(q>=9332*scale&&q<=9345*scale)
        return enabled&&hlym92::requested&&n==3&&len==9&&q%scale==0&&!std::memcmp(name,"hlym09bus",9);
    if(n==3 && len==9 && (q==9321*scale||q==9322*scale||q==9323*scale))
        return enabled&&hlym92::requested&&!std::memcmp(name,"hlym97bus",9);
    return enabled&&hlym92::requested&&n==10&&len==9&&q>=9301*scale&&q<=9500*scale&&
        (q<9346*scale||q>9348*scale)&&q!=9321*scale&&q!=9322*scale&&q!=9323*scale&&q%scale==0&&!std::memcmp(name,"hlym93bus",9);
}
inline int ratio(int a,int b) noexcept {return b<=0?0:(100*a+b/2)/b;}
inline int sidOf(int64_t raw) noexcept {
    const auto bits=static_cast<uint64_t>(raw);
    if((bits&0xFFFFFFFFF0000000ULL)==0xFFFFFFFFC0000000ULL){
        const int sid=int(bits&0x0FFFFFFF);return sid>0&&sid<int(limit)?sid:-1;
    }
    return raw>=0&&raw<limit*scale&&raw%scale==0?int(raw/scale):-1;
}
inline bool score(const int64_t* f,U now,Result& r) noexcept {
    if(f[0]!=-93*scale)return false;
    const int id=sidOf(f[1]);
    if(id<0||f[2]<0||f[2]>3*scale||f[2]%scale)return false;
    const int kind=int(f[2]/scale);
    if((kind==0)!=(id==0))return false;
    for(int i=3;i<10;++i)
        if(f[i]<((kind==1&&i==5)?-4096:-1)*scale||f[i]>4096*scale||(i>5&&f[i]%scale))return false;
    if(!kind){
        for(int i=3;i<10;++i)if(f[i]!=(i-2)*scale)return false;
        r.score=int((now/24)%101);return true;
    }
    if(!now)return false;
    auto& s=states[id];
    r.in=recent(s.inward,now,24);r.out=recent(s.outward,now,24);
    const auto bits=[&](int first,int last){
        for(int i=first;i<=last;++i)if(f[i]!=0&&f[i]!=scale)return false;
        return true;
    };
    if(kind==1){
        // Readiness, floor, confirmed surplus, continuity, drain, gap, protected.
        if(f[3]<0||f[4]<0||f[3]%(scale/2)||f[4]%scale||f[5]%(scale/2)||
           !bits(6,9)||f[5]>f[3])return false;
        const int fit=int(f[3]*2/scale), floor=int(f[4]*2/scale), margin=int(f[5]*2/scale);
        if(margin>0&&margin>fit-floor)return false;
        if(margin<-2&&margin!=fit-floor)return false;
        r.score=ratio(fit,fit+floor);
        auto& t=s.source;
        r.retain=hlym95::source(unsigned(id),now,f[7]!=0,f[8]!=0,f[9]!=0,margin<=0,fit,f[6]!=0);
        // A contested position with converging reinforcements is not spare.
        if(hlym95::mode(now)==2&&hq119::inbound(id,now)&&margin<=4&&!(hq120::live.active(now)&&hq120::live.away(id))){
            if(!r.retain)++hq119::sourceStops;
            r.retain=true;
        }
        const bool safe=!r.retain&&f[6]&&!f[7]&&!f[8]&&!f[9]&&margin>=2;
        if(!safe || !recent(t.hour,now,97))t={};
        if(safe&&(!t.hour||now-t.hour>=20)){
            if(t.stable<3)++t.stable;
            t.hour=now;
        }
        // Advisory share of readiness-equivalents, never a second national pool.
        // Do not release on a new front or erase the final spare equivalent.
        if(safe&&t.stable>=2&&fit>=20&&margin>=4){
            if(t.stable>=3&&fit>=28&&(margin-2)*100>=15*fit)r.release=15;
            else if((margin-2)*100>=10*fit)r.release=10;
        }
        return true;
    }
    if(kind==2){
        // Raw demand BEFORE damping, mode, primary, guard, local coverage, zone, continuity.
        if(f[3]<0||f[3]>3*scale||f[4]<0||f[4]>3*scale||f[4]%scale||
           !bits(5,6)||f[7]<0||f[7]>2*scale||f[8]<scale||f[8]>11*scale||
           f[9]<0||f[9]>2*scale)return false;
        auto& t=s.edge;
        const int zone=int(f[8]/scale),band=f[3]<=scale/2?0:f[3]>=scale*3/2?2:1;
        if(!recent(t.hour,now,97)||t.zone!=zone||(!f[9]&&t.hour!=now))t={};
        if(!t.hour||t.hour!=now){
            if(t.hour&&t.band!=band){
                const int dir=band>t.band?1:-1;
                if(t.direction==-dir&&recent(t.turn,now,169))t.reversed=now;
                t.direction=dir;t.turn=now;
            }
            t.band=band;t.zone=zone;t.hour=now;
        }
        r.shake=recent(t.reversed,now,73);
        r.damp=r.shake&&t.direction>0&&(f[3]==scale||(hlym97::pending.joint107&&hlym100::joint&&f[3]>scale))&&!f[4]&&!f[5]&&!f[6]&&f[7]==2*scale&&f[9];
        r.score=ratio(int(f[3]),int(3*scale));
        return true;
    }
    // Qualified Germans, enemies, high-ready Germans, high-ready enemies, guard, primary, zone.
    if(f[3]<3*scale||f[4]<0||f[4]>10*scale||f[5]<0||f[5]>f[3]||
       f[3]%scale||f[4]%scale||f[5]%scale||f[6]<0||f[6]>f[4]||
       !bits(7,8)||f[9]<scale||f[9]>11*scale)return false;
    const int fit=int(f[3]/scale), enemy=int(f[4]/scale), strong=int(f[5]/scale), ready=int(f[6]/scale);
    const int ours=fit+strong, theirs=2*enemy+ready;
    r.score=ratio(ours,ours+theirs+4);
    r.shake=s.edge.zone==f[9]/scale&&recent(s.edge.hour,now,97)&&recent(s.edge.reversed,now,73);
    const int threshold=theirs+4+(r.shake?2:0);
    r.press=!f[7]&&fit>enemy&&strong>=2&&strong*2>=fit&&ours>=threshold;
    if(hq120::live.active(now)&&hq120::live.away(id))r.press=false;
    if(r.press&&hlym95::mode(now)==2&&hq119::inbound(id,now)&&ours<threshold+2){
        r.press=false;++hq119::attackStops;
    }
    return true;
}
inline bool answer(const int64_t* f,int64_t query,U now) noexcept {
    if(!enabled||!hlym92::requested||query%scale||query<9301*scale||query>9500*scale)return false;
    const int cmd=int(query/scale);
    // 3 fields only: dispatch before all ten-field cache access.
    if(cmd==9353&&f&&f[0]==-180*scale){
        if(hq119::country(f[1])!=hq119::code("GER")||f[2]%scale||f[2]<-scale||f[2]>6*scale||
           !hq126::world.load()||hq126::tick.load()!=now+1)return false;
        return winter180::signal(int(f[2]/scale));
    }
    if(cmd==9353)return false;
    if(cmd>=9349&&cmd<=9352){
        Guard guard;
        return hlym100::continuity&&hlym95::mode(now)==2&&hq120::message(f,cmd,sidOf(f[2]),now);
    }
    if(cmd>=9346&&cmd<=9348){
        Guard guard;
        return hlym100::continuity&&hlym95::mode(now)==2&&hq119::roster(f,cmd,now);
    }
    if(cmd>=9332&&cmd<=9345)return false;
    if(cmd==9323){
        Guard guard;
        const int sid=sidOf(f[1]);
        if(!hlym100::enabled||!hlym95::mode(now)||!hlym97::accepting||
           !hlym97::pending.local100||hlym97::pending.stamp!=now||
           f[0]!=-100*scale||sid<=0||f[2]!=scale)return false;
        hlym97::pending.rear[sid]=true;return true;
    }
    if(cmd==9321||cmd==9322){
        Guard guard;
        if(!hlym95::mode(now)||(f[0]!=-97*scale&&!(cmd==9321&&f[0]==-98*scale)))return false;
        if(cmd==9321)return hlym97::record(sidOf(f[1]),sidOf(f[2]),now,f[0]==-98*scale);
        const bool ok=!f[2]&&f[1]>=0&&f[1]<=hlym97::capacity*scale&&f[1]%scale==0;
        return hlym97::finish(ok?int(f[1]/scale):-1,now);
    }
    if(cmd==9301){
        Guard guard;
        cache={};
        if(!score(f,now,cache.result)){++rejected;return false;}
        cache.generation=generation.load(std::memory_order_relaxed);
        cache.hour=now;
        std::memcpy(cache.frame,f,sizeof(cache.frame));cache.valid=true;
        ++frames;
        if(cache.result.shake&&f[2]==2*scale)++flips;
        if(cache.result.release)++releases;
        return true;
    }
    if(!cache.valid||cache.generation!=generation.load(std::memory_order_acquire)||
       now!=cache.hour||std::memcmp(f,cache.frame,sizeof(cache.frame)))return false;
    const auto& r=cache.result;
    if(cmd>=9400){if(cmd==9400+r.score){++echoes;return true;}return false;}
    if(cmd>=9310&&cmd<=9316)return (r.score&(1<<(cmd-9310)))!=0;
    switch(cmd){
      case 9320:{
        Guard guard;
        if(f[2]!=0||!hlym95::mode(now)||cache.generation!=generation.load())return false;
        hlym97::begin(now);return true;
      }
      case 9324:{
        Guard guard;
        if(!hlym100::enabled||f[2]||!hlym95::mode(now)||!hlym97::accepting||
           hlym97::pending.stamp!=now||cache.generation!=generation.load())return false;
        hlym97::pending.local100=true;return true;
      }
      case 9327:{
        Guard guard;
        if(!hlym100::joint||!hlym100::enabled||f[2]||!hlym95::mode(now)||!hlym97::accepting||
           !hlym97::pending.local100||hlym97::pending.stamp!=now||cache.generation!=generation.load())return false;
        hlym97::pending.joint107=true;return true;
      }
      case 9330:{
        Guard guard;
        if(!hlym100::handoff||!hlym100::joint||f[2]||!hlym95::mode(now)||
           !hlym97::accepting||!hlym97::pending.joint107||hlym97::pending.stamp!=now||
           cache.generation!=generation.load())return false;
        hlym97::pending.handoff108=true;return true;
      }
      case 9331:case 9328:case 9329:case 9325:case 9326:{
        Guard guard;
        if(f[2]!=scale||cache.generation!=generation.load()||!hlym95::mode(now))return false;
        return hlym100::report(hlym97::pending,sidOf(f[1]),now,cmd);
      }
      case 9302:return r.shake;
      case 9309:return f[2]==scale&&r.retain;
      case 9317:case 9318:case 9319:{
        if(f[2]!=0||!now||!hlym95::bound||hlym95::fault.load())return false;
        Guard guard;
        if(cache.generation!=generation.load())return false;
        hlym97::reset();
        // 9320/9324 reuse this same validated heartbeat. Do not age the world here.
        landing110::warm=0;
        hlym95::lease.store(cmd==9319?0:((now<<2)|U(cmd-9316)));
        return true;
      }
      case 9303:return r.damp;
      case 9304:return r.in;
      case 9305:return r.out;
      case 9306:return r.release==10;
      case 9307:return r.release==15;
      case 9308:if(!r.press&&f[2]==3*scale)++vetoes;return r.press;
      default:return false;
    }
}
}



