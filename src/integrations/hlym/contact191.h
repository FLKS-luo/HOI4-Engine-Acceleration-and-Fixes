#pragma once
#include "relief191.h"
#include "continuity194.h"
#include "geo120.h"
#include <cstring>
namespace relief191 {
using Ptr=geo120::Ptr;
using geo120::field;
inline bool fault{};
inline U hostiles[8192],seen[N];
inline bool enemyOf(Ptr dip,U index)noexcept{
    if(!dip||index>=field<U>(dip,0x14))return false;
    auto relations=field<const Ptr*>(dip,8);
    if(!relations||!relations[index])return false;
    auto war=field<Ptr>(relations[index],0x2e8);
    return war&&!war[0x49];
}
#include "travel198.inc"
struct Stats {U singles{},enclosed{},rearPlans{},offers{},localArrival{},arrived{},occupied{},gaps{},incoming{},longGap{},newGap{},filled{},lost{},ended{},opponents{},men{},peak{};};
inline void age(Board& b,const Board& prev,Stats& s)noexcept{
    const bool same=b.epoch==prev.epoch && b.date==prev.date+1 && b.owner==prev.owner && b.n==prev.n;
    for(U p=1;p<b.n;++p){
        auto& v=b.cell[p];const auto& old=prev.cell[p];
        const bool prior=same && old.watched && old.empty;
        if(v.watched && v.empty){
            v.age=prior?old.age+1:1;
            ++s.gaps;s.incoming+=v.incoming!=0;s.longGap+=v.age>=6;s.newGap+=!prior;
            if(v.age>s.peak)s.peak=v.age;
        }else{
            s.occupied+=v.watched;
            if(prior){
                if(v.enemy)++s.lost;
                else if(v.watched)++s.filled;
                else ++s.ended;
            }
        }
    }
}
// Called before the hourly jobs. Publish copied province and unit IDs only.
// Restrict the sample to German-controlled ground opposite a division
// on hostile-controlled ground. Not the wider end-save coalition measure.
inline bool build(Ptr gs,U epoch,U date,U ger,Stats& stats)noexcept{
    const auto& geo=geo120::get();
    if(!gs || !ger || !epoch || !date || &geo!=&geo120::world || !geo.edges ||
       field<U>(gs,0x2bc)!=geo.n || geo.n>N || (gs[0xc0]&1)||field<U>(gs,0x104)>1)return false;
    auto list=field<const Ptr*>(gs,0x310);
    const U count=field<U>(gs,0x31c),tags=field<U>(gs,0x34c);
    auto idx=field<const U*>(gs,0x340);
    if(!idx||!list||!count||count>8192||tags>8192||ger>=tags||idx[ger]>=count)return false;
    Ptr c=list[idx[ger]];
    if(!c||field<U>(c,8)!=ger)return false;
    auto dip=field<Ptr>(c,0xf88);
    if(!dip||field<U>(dip,0x14)>8192||!field<Ptr>(dip,8))return false;
    using Fn=const Ptr* const*(__fastcall*)(void*);
    auto self=const_cast<uint8_t*>(gs+8);
    auto vt=field<const Fn*>(self,0);
    if(!vt||!vt[2])return false;
    auto handle=vt[2](self);
    if(!handle||!*handle)return false;
    auto provinces=*handle;
    auto& b=scratch;
    std::memset(b.cell,0,sizeof b.cell);
    travel198::start(epoch,date,ger);
    b.count=0;b.epoch=epoch;b.owner=ger;b.date=date;b.n=geo.n;
    std::memset(hostiles,0,sizeof hostiles);
    std::memset(seen,0,sizeof seen);
    for(U i=0;i<count;i++){
        if(!list[i]||i==idx[ger])continue;
        auto t=field<U>(list[i],8);
        if(t&&t<tags&&idx[t]==i&&enemyOf(dip,i)){hostiles[t]=1;++stats.opponents;}
    }
    for(U i=0;i<count;i++){
        auto country=list[i];if(!country)continue;
        U tag=field<U>(country,8);
        if(!tag||tag>=tags||idx[tag]!=i||(tag!=ger&&!hostiles[tag]))continue;
        U n=field<U>(country,0x29c);auto units=field<const Ptr*>(country,0x290);
        if(n>16384||(n&&!units))return false;
        for(U j=0;j<n;j++){
            auto u=units[j];
            if(!u||field<U>(u,8)||field<U>(u,0x1d8)!=tag||field<U>(u,0x1e0)!=tag)continue;
            auto loc=field<Ptr>(u,0x1f0);if(!loc)continue;
            U p=field<U>(loc,0xa4);
            if(!p||p>=b.n||provinces[p]!=loc)continue;
            if(tag==ger){
                ++stats.men;
                auto& w=watch[p];
                if(w.unit && w.epoch==epoch && date>=w.date && date-w.date<=24 &&
                   w.unit==field<uintptr_t>(u,24)){
                    if(w.local){
                        ++stats.localArrival;
                    }else ++stats.arrived;
                    w={};
                }
                U steps=field<U>(u,0x20c);auto path=field<const U*>(u,0x200);
                if(!steps)travel198::observe(field<uintptr_t>(u,24),p,0,0,0);
                if(!steps && field<U>(loc,0x188)==ger && !field<U>(u,0x2ec) &&
                   !field<Ptr>(u,0x2f8) && !field<U>(u,0x248) && !field<U>(u,0x2b8) &&
                   !u[0x24c] && field<int64_t>(u,0x420)>0 && field<int64_t>(u,0x428)>0)
                    ++b.cell[p].ready;
                if(!steps||steps>8192||steps>field<U>(u,0x208)||!path||u[0x24c])continue;
                U end=path[steps-1];if(!end||end>=b.n||end==p)continue;
                if(path[0]&&path[0]<b.n)travel198::observe(field<uintptr_t>(u,24),p,path[0],end,steps);
                auto& v=b.cell[end];if(!v.nearest||steps<v.nearest)v.nearest=steps; ++v.incoming;v.only=field<uintptr_t>(u,24);
            }else if(!seen[p]){
                U owner=field<U>(loc,0x188);
                if(owner>=tags||!hostiles[owner]||u[0x24c])continue;
                seen[p]=1;
                for(U z=geo.offsets[p];z<geo.offsets[p+1];z++){
                    U q=geo.neighbors[z];auto pos=provinces[q];
                    if(!pos||field<U>(pos,0x188)!=ger)continue;
                    if(field<U>(pos,0xa4)!=q||field<U>(pos,0x11c)>8192)return false;
                    b.cell[q].watched=true;
                    b.cell[q].empty=!field<U>(pos,0x11c);
                }
            }
        }
    }
    if(!stats.men)return false;
    for(U p=1;p<b.n;++p)if(published.cell[p].age&&provinces[p]){
        U owner=field<U>(provinces[p],0x188);
        b.cell[p].enemy=owner<tags&&hostiles[owner];
    }
    age(b,published,stats);
    // Work outwards from uncovered seats, not all pairs of divisions.
    for(U p=1;p<b.n;p++){
        const auto& gap=b.cell[p];
        if(!gap.age || (gap.incoming && (gap.age<3 || gap.nearest<=3)))continue;
        auto offer=[&](U q,U via){
            auto& src=b.cell[q];
            const bool single=src.ready==1&&!src.watched;
            if(single){
                ++stats.singles;
                if(gap.age<6||(gap.incoming&&gap.nearest<=6)||q==p||!provinces[q]||
                   field<U>(provinces[q],0x188)!=ger||geo.offsets[q]==geo.offsets[q+1])return;
                // A reserve in the fully controlled rear, never the last
                // defender on any foreign boundary. Repeat before issuing.
                for(U z=geo.offsets[q];z<geo.offsets[q+1];++z){
                   auto neighbor=provinces[geo.neighbors[z]];
                   if(!neighbor||field<U>(neighbor,0x188)!=ger)return;
                }
                ++stats.enclosed;
            }else if(src.ready<(src.watched?3u:2u))return;
            const U hops=via?2:1;
            U evidence=0,score=travel198::cost(q,via,p,evidence);
            if(evidence&&score>=32)return;
            if(src.offer && (src.score<score ||
               (src.score==score && b.cell[src.offer].age>=gap.age)))return;
            src.score=score;src.evidence=evidence;
            if(!src.offer)++stats.offers;
            src.offer=p;src.distance=hops;src.via=via;src.rear=single;
        };
        for(U j=geo.offsets[p];j<geo.offsets[p+1];++j){
            U q=geo.neighbors[j];
            if(!provinces[q]||field<U>(provinces[q],0x188)!=ger)continue;
            offer(q,0);
            for(U z=geo.offsets[q];z<geo.offsets[q+1];++z)offer(geo.neighbors[z],q);
        }
    }
    // Sorted by local distance. The army callback resolves the typed ID again.
    if(stats.offers){
        const U n=field<U>(c,0x29c);auto units=field<const Ptr*>(c,0x290);
        for(U hops=1;hops<=2;hops++)for(U j=0;j<n&&b.count<256;j++){
            auto u=units[j];if(!u||field<U>(u,8)||field<U>(u,0x20c)||field<U>(u,0x2ec))continue;
            auto pos=field<Ptr>(u,0x1f0);if(!pos)continue;
            U p=field<U>(pos,0xa4);if(!p||p>=b.n||provinces[p]!=pos)continue;
            auto& src=b.cell[p];if(src.distance!=hops)continue;
            auto g=field<Ptr>(u,0xc0);
            if(!g||field<U>(g,0x3c)!=ger||field<U>(u,0x1d8)!=ger||field<U>(u,0x1e0)!=ger||
               field<U>(u,0x1dc)||field<Ptr>(u,0x2f8)||field<U>(u,0x248)||u[0x24c]||
               field<U>(u,0x2b8)||field<int>(u,0x1b4)>0||field<Ptr>(u,0x32c)||
               field<int64_t>(u,0x420)<=0||field<int64_t>(u,0x428)<=0)continue;
            const auto id=field<uintptr_t>(u,24),group=field<uintptr_t>(g,8);
            auto& dst=b.cell[src.offer];
            if(id&&group){
               if(src.rear){
                  // Admit only a single, positively identified front assignment.
                  U front=0;
                  if(!continuity194::line(g,u,front)||!front)continue;
                  ++stats.rearPlans;
               }
               b.plans[b.count++]={id,group,p,src.offer,b.n,dst.age,dst.nearest,src.rear,src.score,src.evidence};
            }
        }
    }
    return true;
}
inline void begin(const void* state,U epoch,U date,U owner,bool enabled)noexcept{
    AcquireSRWLockExclusive(&gate);
    active=false;pending=0;
    ReleaseSRWLockExclusive(&gate);
    if(!enabled||fault)return;
    Stats s{};
    bool valid=false;
    __try{valid=build(static_cast<Ptr>(state),epoch,date,owner,s);}
    __except(EXCEPTION_EXECUTE_HANDLER){fault=true;}
    if(valid)publish();
}
}
