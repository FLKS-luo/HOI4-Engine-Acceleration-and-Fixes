#pragma once
#include <windows.h>
#include <atomic>
#include <cstdint>
namespace relief191 {
using U=unsigned;
constexpr U N=16384;
struct Seat {
    U age{},incoming{},ready{},nearest{},offer{},via{},distance{};
    uintptr_t only{};
    bool watched{},empty{},enemy{},rear{};U score{},evidence{};
};
struct Plan {uintptr_t unit,group;U src,dst,n,age,nearest;bool rear{};U score{},evidence{};};
inline std::atomic<U> pending{},anchors{},matched{},cleared{},late{};
struct Board {
    Plan plans[256];U count{};
    Seat cell[N];
    U epoch{},date{},owner{},n{};
};
inline Board published{},scratch{};
inline SRWLOCK gate=SRWLOCK_INIT;
inline std::atomic<bool> active{};
inline std::atomic<U> released{},saved{},denied{};
// A confirmed retention is not an arrival. Watch the same typed unit for
// up to 24 calendar hours; never feed the outcome back into placement.
struct Watch {uintptr_t unit;U epoch,date;bool local,proactive;};
inline Watch watch[N]{};
inline void follow(U epoch,U date,U seat,uintptr_t unit,bool local=false,bool proactive=false)noexcept{
    AcquireSRWLockExclusive(&gate);
    if(active.load() && published.epoch==epoch && date>=published.date && date-published.date<=1)
        watch[seat]={unit,epoch,date,local,proactive};
    ReleaseSRWLockExclusive(&gate);
}
inline U last[N]{},lastEpoch{},lastDate{};
enum Hint {Normal,Admit,Finish};
inline Hint advise(U epoch,U date,U owner,U source,U goal,U target,uintptr_t unit,U steps) noexcept {
    if(!active.load(std::memory_order_acquire)||!TryAcquireSRWLockShared(&gate))return Normal;
    const auto& b=published;
    Hint hint=Normal;
    if(b.epoch==epoch && b.owner==owner && date>=b.date && date-b.date<=1 &&
       goal<b.n && target<b.n && source<b.n && goal!=target){
        const auto& to=b.cell[target];
        const auto& old=b.cell[goal];
        if(to.watched && to.empty)hint=Admit;
        else if(steps && steps<=6 && !to.watched && !b.cell[source].watched &&
                old.age>=2 && old.empty && old.incoming==1 && old.only==unit)hint=Finish;
    }
    ReleaseSRWLockShared(&gate);
    return hint;
}
inline bool reserve(U epoch,U date,U seat)noexcept{
    if(!seat||seat>=N||!TryAcquireSRWLockExclusive(&gate))return false;
    bool ok=active.load() && published.epoch==epoch && date>=published.date &&
        date-published.date<=1 && (!last[seat]||(date>last[seat] && date-last[seat]>=24));
    if(ok)last[seat]=date;
    ReleaseSRWLockExclusive(&gate);
    return ok;
}
inline U sent[N]{};
inline std::atomic<U> opportunities{},candidates{};
struct Offer {U goal,via,distance,keep,n;};
inline Offer nearby(U epoch,U date,U owner,U src,U want) noexcept {
    Offer r{};
    if(!active.load()||!TryAcquireSRWLockShared(&gate))return r;
    const auto& b=published;
    if(epoch==b.epoch && date>=b.date && date-b.date<=1 && owner==b.owner && src<b.n && want<b.n &&
       !b.cell[want].watched){
        if(want)++opportunities;
        const auto& s=b.cell[src];
        if(s.offer && s.offer!=want){
            if(want)++candidates;
            r={s.offer,s.via,s.distance,s.rear?0u:(s.watched?2u:1u),b.n};
        }
    }
    ReleaseSRWLockShared(&gate);
    return r;
}
// Both callers hold gate.
inline bool cooled(U date,U src,U dst)noexcept{
    if(!src||!dst||src>=N||dst>=N)return false;
    return (!sent[src]||(date>=sent[src]&&date-sent[src]>=6)) &&
           (!last[dst]||(date>=last[dst]&&date-last[dst]>=(watch[dst].proactive?24u:12u)));
}
inline bool claim(U epoch,U date,U src,U dst)noexcept{
    if(!TryAcquireSRWLockExclusive(&gate))return false;
    const bool ok=active.load() && published.epoch==epoch && date>=published.date && date-published.date<=1 &&
        cooled(date,src,dst) && published.cell[src].offer==dst;
    if(ok)last[dst]=sent[src]=date;
    ReleaseSRWLockExclusive(&gate);
    return ok;
}
inline Plan pull(U epoch,U date,U who,uintptr_t group,uintptr_t except,U avoid)noexcept{
    Plan result{};
    if(!active.load()||!TryAcquireSRWLockExclusive(&gate))return result;
    auto& b=published;
    if(active.load()&&epoch==b.epoch&&who==b.owner&&date>=b.date&&date-b.date<=1){
        Plan* best=nullptr;
        for(U i=0;i<b.count;i++){
            auto& p=b.plans[i];
            if(!p.unit||p.group!=group||p.unit==except||p.dst==avoid||
               p.src>=b.n||p.dst>=b.n||!cooled(date,p.src,p.dst)||b.cell[p.src].offer!=p.dst)continue;
            if(!best||p.score<best->score)best=&p;
        }
        if(best){result=*best;best->unit=0;++matched;}
    }else ++late;
    ReleaseSRWLockExclusive(&gate);
    return result;
}
inline void publish() noexcept {
    AcquireSRWLockExclusive(&gate);
    if(lastEpoch!=scratch.epoch || lastDate>=scratch.date){
        for(auto& h:sent)h=0;
        for(auto& h:last)h=0;
        for(auto& w:watch)w={};
    }
    lastDate=scratch.date;lastEpoch=scratch.epoch;
    published=scratch;pending.store(scratch.count?scratch.owner:0);
    active.store(true,std::memory_order_release);
    ReleaseSRWLockExclusive(&gate);
}
}
