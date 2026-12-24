#pragma once
#include "geo120.h"
#include "hq116_cost.h"
#include <windows.h>
#include <atomic>
#include <cstdint>
#include <cstdio>
namespace continuity194 {
using U=unsigned;using A=uintptr_t;using geo120::Ptr;using geo120::field;
constexpr U N=geo120::cap,K=32768;
struct Arrival {
    A first{}; U best{},second{};
    void add(A id,U steps)noexcept{
        if(!best||steps<best){second=best;best=steps;first=id;}
        else if(!second||steps<second)second=steps;
    }
    U rival(A id)const noexcept{return first==id?second:best;}
};
struct Task {
    A id{},group{};U owner{},date{},src{},goal{},steps{},control{},front{},birth{},changed{};
};
struct Ticket {A id{};U owner{},start{},count{},arrived{},diverted{};};
struct Record {Task task;U last{};};
inline Record history[K]{};
inline Arrival incoming[N]{};
inline Ticket seat[N]{};
inline U epoch{},date{},size{},tracked{},arrivals{},diversions{};
inline bool fault{};
inline SRWLOCK gate=SRWLOCK_INIT;
inline std::atomic<bool> active{};
inline std::atomic<unsigned long long> elapsed{};
inline std::atomic<U> checked{},danger{},closer{},nearby{},thin{},expired{},inherited{},kept{},failed{},restored{},longReleased{};
#include "wave195.inc"
inline Record* lookup(A id,U owner,bool insert)noexcept{
    U at=(U(id>>32)*2654435761u+U(id)*2246822519u+owner*31)&(K-1);
    Record* freeSlot=nullptr;
    for(U j=0;j<12;++j){
        auto& x=history[(at+j)&(K-1)];
        if(x.task.id==id&&x.task.owner==owner)return &x;
        if(!freeSlot&&(!x.task.id||date-x.task.date>25))freeSlot=&x;
        if(!x.task.id)break;
    }
    if(insert&&freeSlot)*freeSlot={};
    return insert?freeSlot:nullptr;
}
// A front number is evidence of reorganization, never the identity of a task.
inline bool frontOf(Ptr g,Ptr member,U& front)noexcept{
    if(!g)return true;
    auto orders=field<const Ptr*>(g,0x98);U n=field<U>(g,0xa4);
    if(n>128||(n&&!orders))return false;
    for(U j=0;j<n;j++){
        Ptr o=orders[j];if(!o)continue;
        U m=field<U>(o,0x21c);auto a=field<const Ptr*>(o,0x210);
        if(m>4096||(m&&!a))return false;
        for(U z=0;z<m;z++)if(a[z]==member){
            if(field<U>(o,0x30)!=2)return false;
            U k=field<U>(o,0x244);
            if(!k||(front&&front!=k))return false;
            front=k;break;
        }
    }
    return true;
}
inline bool line(Ptr g,Ptr u,U& front)noexcept{
    return g&&frontOf(g,u+0xb8,front)&&frontOf(field<Ptr>(g,0x1b8),u+0xb8,front);
}
inline void observe(Task t)noexcept{
    auto r=lookup(t.id,t.owner,true);if(!r)return;
    auto& old=r->task;
    if(old.id&&old.date+1==date&&old.goal==t.goal&&old.control==t.control){
        t.birth=old.birth;
        t.changed=old.changed||old.front!=t.front||old.group!=t.group;
    }
    old=t;++tracked;
}
inline void outcome(U p,A id,U owner,U dest)noexcept{
    auto& s=seat[p];
    if(s.id!=id||s.owner!=owner||s.arrived||date-s.start>24)return;
    if(dest&&dest!=p){
        if(!s.diverted){
            s.diverted=date;++diversions;
        }
    }else if(!dest){
        s.arrived=date;++arrivals;
    }
}
// Called only at the existing pre-hour barrier. Publish IDs, never game objects.
inline bool census(Ptr gs,U e,U d)noexcept{
    const auto& geo=geo120::get();
    if(!gs||!e||!d||&geo!=&geo120::world||!geo.edges||!geo.n||geo.n>N||
       field<U>(gs,0x2bc)!=geo.n||(gs[0xc0]&1)||field<U>(gs,0x104)>1)return false;
    auto countries=field<const Ptr*>(gs,0x310);auto idx=field<const U*>(gs,0x340);
    U n=field<U>(gs,0x31c),tags=field<U>(gs,0x34c);
    if(!countries||!idx||!n||n>8192||tags>8192)return false;
    using Fn=const Ptr* const*(__fastcall*)(void*);
    auto vt=field<const Fn*>(gs+8,0);
    if(!vt||!vt[2])return false;
    auto pp=vt[2](const_cast<uint8_t*>(gs+8));if(!pp||!*pp)return false;
    auto provinces=*pp;
    waves::start(e!=epoch||date+1!=d||size!=geo.n);
    if(e!=epoch||date+1!=d||size!=geo.n){
        std::memset(history,0,sizeof history);std::memset(seat,0,sizeof seat);
    }
    std::memset(incoming,0,sizeof incoming);
    epoch=e;date=d;size=geo.n;tracked=arrivals=diversions=0;
    for(U i=0;i<n;i++){
        auto c=countries[i];if(!c)continue;
        U owner=field<U>(c,8);if(!owner||owner>=tags||idx[owner]!=i)continue;
        const U rk=waves::tagOf(gs,owner);
        auto units=field<const Ptr*>(c,0x290);U m=field<U>(c,0x29c);
        if(m>16384||(m&&!units))return false;
        for(U j=0;j<m;j++){
            auto u=units[j];if(!u||field<U>(u,8)||field<U>(u,0x1d8)!=owner||field<U>(u,0x1e0)!=owner)continue;
            auto pos=field<Ptr>(u,0x1f0);if(!pos)continue;
            U p=field<U>(pos,0xa4);A id=field<A>(u,24);
            if(!id||!p||p>=size||provinces[p]!=pos)continue;
            if(seat[p].id)outcome(p,id,owner,0);
            U steps=field<U>(u,0x20c);
            if(rk){
                U end=0;
                if(steps&&steps<=8192&&steps<=field<U>(u,0x208)&&!u[0x24c]&&field<U>(u,0x2ec)<=1){
                    auto route=field<const U*>(u,0x200);
                    if(route&&route[steps-1]<size&&route[steps-1]!=p)end=route[steps-1];
                }
                waves::observe(u,owner,rk,id,end,end?steps:0);
            }
            if(!steps||steps>8192||steps>field<U>(u,0x208)||u[0x24c])continue;
            auto path=field<const U*>(u,0x200);if(!path)continue;
            U q=path[steps-1];if(!q||q>=size||q==p||!provinces[q])continue;
            auto r=lookup(id,owner,false);
            if(r&&r->task.goal!=q)outcome(r->task.goal,id,owner,q);
            U ctrl=field<U>(provinces[q],0x188);
            if(!ctrl||ctrl!=field<U>(pos,0x188))continue;
            incoming[q].add(id,steps);
            if(steps>3||field<U>(u,0x2ec)>1||field<U>(u,0x1dc)||field<int>(u,0x1b4)>0)continue;
            auto g=field<Ptr>(u,0xc0);U front=0;
            if(!g||!field<A>(g,8)||field<U>(g,0x3c)!=owner||!line(g,u,front))continue;
            observe({id,field<A>(g,8),owner,d,p,q,steps,ctrl,front,d,0});
        }
    }
    return true;
}
inline void begin(Ptr gs,U e,U d,bool enabled)noexcept{
    AcquireSRWLockExclusive(&gate);active=false;ReleaseSRWLockExclusive(&gate);
    if(!enabled||fault||!gs||!e||!d||&geo120::get()!=&geo120::world)return;
    bool ok=false;
    __try{ok=census(gs,e,d);}__except(EXCEPTION_EXECUTE_HANDLER){fault=true;}
    if(!ok){epoch=0;waves::clear196();}else {waves::publish196();}
    active.store(ok);
    if(ok)waves::report();
}
struct View {Task t{};U rival{},to{},n{};};
inline View readTask(U e,U d,U owner,A id,U want)noexcept{
    View v{};
    if(!active.load()||!TryAcquireSRWLockShared(&gate))return v;
    if(active.load()&&e==epoch&&d>=date&&d-date<=1&&want<size){
        auto r=lookup(id,owner,false);
        if(r&&date-r->task.date<=1){
            v.t=r->task;v.rival=incoming[v.t.goal].rival(id);v.to=incoming[want].best;v.n=size;
        }
    }
    ReleaseSRWLockShared(&gate);return v;
}
inline bool claim(const Task& t,U e,U d)noexcept{
    if(!TryAcquireSRWLockExclusive(&gate))return false;
    bool ok=false;
    if(active.load()&&e==epoch&&d>=date&&d-date<=1&&t.goal<size){
        auto r=lookup(t.id,t.owner,false);auto& s=seat[t.goal];
        bool renew=s.id==t.id&&s.owner==t.owner&&!s.arrived&&d-s.start<=8&&s.count<2;
        if(r&&r->task.goal==t.goal&&(!s.id||s.arrived||(d>=s.start&&d-s.start>=24)||renew)&&
           (!r->last||(d>=r->last&&d-r->last>=24)||(renew&&d>r->last))){
            if(!renew)s={t.id,t.owner,d,0,0,0};
            ++s.count;r->last=d;ok=true;
        }
    }
    ReleaseSRWLockExclusive(&gate);return ok;
}
}
