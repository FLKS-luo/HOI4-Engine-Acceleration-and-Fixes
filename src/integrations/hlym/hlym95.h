#pragma once
#include <atomic>
#include <cstdint>
#include <cstring>

// Local memory follows the place, not the order id. Hours here are simulation
// ticks; arrival is a separate calendar timestamp, compared only to Game.Hour.
namespace hlym95 {
using U=unsigned long long;
constexpr unsigned N=2048;
inline bool bound=false;
inline std::atomic<U> lease{}, risk[N]{}, seen{}, single{}, fresh{}, combat{}, orphan{}, cut{}, errors{}, batches{}, reversals{}, holds{};
inline std::atomic<bool> fault{};
// Access to routes, turn and loss is serialized by hlym93::Guard.
struct Route { unsigned a,b; U hour; };
inline Route routes[4096]{};
inline U turn[N]{},loss[N]{},shock[N]{},observed[N]{};
inline int priorFit[N]{};
inline void clear() noexcept {
    lease.store(0);
    std::memset(observed,0,sizeof(observed));
    std::memset(shock,0,sizeof(shock));
    for(auto& x:risk)x.store(0,std::memory_order_relaxed);
    std::memset(routes,0,sizeof(routes));
    std::memset(turn,0,sizeof(turn));
    std::memset(loss,0,sizeof(loss));
}
inline bool recent(U stamp,U now,U ttl) noexcept {return stamp&&now>=stamp&&now-stamp<ttl;}
inline void route(unsigned a,unsigned b,U now) noexcept {
    // A cache collision drops evidence, never manufactures a reverse trip.
    auto& e=routes[((a+b)*2654435761u ^ (a*b*40503u))&4095u];
    if(e.a==b&&e.b==a&&recent(e.hour,now,48)){
        turn[a]=turn[b]=now;
        ++reversals;
    }
    e={a,b,now};
}
inline bool source(unsigned id,U now,bool drain,bool gap,bool reserve,bool thin,
                   int fit,bool continuous) noexcept {
    // fit is in half-strength equivalents. Only compare consecutive owner-
    // checked samples; an interrupted observation cannot establish a loss.
    if(!continuous||!recent(observed[id],now,97)){
        shock[id]=loss[id]=turn[id]=0;
    }else if(observed[id]<now){
        const int drop=priorFit[id]-fit;
        if(drop>=4&&drop*100>=15*priorFit[id])shock[id]=now;
    }
    observed[id]=now;
    priorFit[id]=fit;
    if(drain||gap)loss[id]=now;
    bool shaken=recent(loss[id],now,72);
    bool reverse=recent(turn[id],now,48);
    // A route query by itself is NOT movement. Require a real shortage or a
    // drop in readiness before it can affect the national donor ledger.
    bool hold=recent(shock[id],now,72)||(shaken&&(reverse||gap||thin));
    risk[id].store((now<<2)|(reserve||gap||thin||shaken||hold?1:0)|(hold?2:0));
    if(hold)++holds;
    return hold;
}
inline unsigned mode(U now) noexcept {
    auto a=lease.load();
    return bound&&!fault.load()&&recent(a>>2,now,36)?unsigned(a&3):0;
}
struct Entry {const uint8_t* unit; const void* slot;};
struct List {Entry* items; int capacity,n;};
static_assert(sizeof(Entry)==16 && sizeof(List)==16);
template<class T> inline T field(const uint8_t* p,unsigned offset) noexcept {
    T t;std::memcpy(&t,p+offset,sizeof(T));return t;
}
using Ptr=const uint8_t*;
inline bool orders(Ptr group) noexcept {
    if(!group)return false;
    const int n=field<int>(group,0xa4);
    return n>0&&n<4096&&field<Ptr>(group,0x98);
}
enum Vote { Pass, Free, Battle, Sole, New, Anchor, Transit };
inline Vote decide(bool ordered,bool fighting,int count,unsigned danger,int64_t age) noexcept {
    if(!ordered)return Free; // a vanished front must not maroon an army
    if(fighting)return Battle;
    if((danger&1)&&count==1)return Sole;
    if((danger&2)&&age>=0&&age<72)return New;
    return Pass;
}
inline void compact(List& list,const uint8_t* votes) noexcept {
    int write=0;
    for(int i=0;i<list.n;++i)if(votes[i]<Battle){
        if(i!=write)list.items[write]=list.items[i];
        ++write;
    }
    list.n=write;
}
}

