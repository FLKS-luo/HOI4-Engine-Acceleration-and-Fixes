#pragma once
#include <intrin.h>
#include "hlym95.h"
#include "hlym92.h"
#include <chrono>
#include "air111.h"
#include "industry110.h"
#include "landing110.h"
// Postern cd8b: keep only validated region ids and dates, not object addresses.
// A successful route check is evidence of a live objective, NOT of sea control.
namespace joint109 {
using U=unsigned long long;
inline U clockUs() noexcept {return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();}
using P=const unsigned char*;
using I=int64_t;
constexpr unsigned regions=512;
constexpr I one=100000;
inline bool enabled=false,boost=false,routeBound=false,airBound=false;
inline std::atomic<bool> error{},fleetOff{},defensive{};
inline std::atomic<U> observedAt[regions]{};
inline std::atomic<U> stamp{},route[regions]{},selected[regions]{},requested[regions]{};
inline std::atomic<U> reads{},passes{},boosts{},guarded{},fleetReject{},samples{},ships[10]{},work{};
template<typename T> inline T get(P p,unsigned offset) noexcept {
    T value;std::memcpy(&value,p+offset,sizeof(T));return value;
}
inline bool fresh(U then,U now,U span) noexcept {return then&&then<=now&&now-then<span;}
// Publish only complete masks; never access game memory under this lock.
struct Mask {U bits[8]{},hour{};
    bool has(unsigned id) const noexcept {return (bits[id/64]>>(id%64))&1;}
};
inline bool extended=false;
inline std::atomic<U> wanted[regions]{},gap[regions]{},targets[regions]{};
inline std::atomic<U> late{},changes[5]{},badSums{},seeded{},portSeen{};
inline Mask paths[64]{};
inline std::atomic_flag busy=ATOMIC_FLAG_INIT;
struct Lock {
    Lock() noexcept {while(busy.test_and_set(std::memory_order_acquire)){
        while(busy.test(std::memory_order_relaxed))_mm_pause();
    }}
    ~Lock(){busy.clear(std::memory_order_release);}
};
inline bool match(unsigned id,U now) noexcept {
    Mask out{}; bool found=false;
    {
        Lock guard;
        for(const auto& p:paths)if(fresh(p.hour,now,49)&&p.has(id)){
            found=true;
            for(unsigned i=0;i<8;++i)out.bits[i]|=p.bits[i];
        }
    }
    if(found)for(unsigned r=1;r<regions;++r)if(out.has(r))route[r]=now;
    return found;
}
inline void reset() noexcept {
    stamp=0;defensive=false;air111::reset();
    Lock guard;for(auto& p:paths)p=Mask{};
    for(unsigned i=0;i<regions;++i){route[i]=0;selected[i]=0;wanted[i]=0;gap[i]=0;targets[i]=0;requested[i]=0;observedAt[i]=0;}
}
inline bool live(U now) noexcept {
    return enabled&&!error.load()&&hlym95::mode(now)==2&&fresh(stamp.load(),now,32);
}
// Separate three-value array; no collision with a 93/97 frame or echo.
// 9332 renew/withdraw, 9333 live route, 9334 authorize escort, 9335 demand seen.
inline bool reply(const I* f,int cmd,U now) noexcept {
    if(!enabled||f[0]!=-109*one||f[1]%one||f[1]<0||f[1]>=regions*one||f[2]%one)return false;
    const unsigned r=unsigned(f[1]/one);
    if(cmd==9332){
        if(r||!f[2]){if(!r)reset();return false;}
        const bool alert=f[2]==2*one;
        if((!alert&&f[2]!=one)||!now||hlym95::mode(now)!=2||error||!routeBound||
           (alert&&(!extended||!airBound))){reset();return false;}
        if(!fresh(stamp,now,32))reset();
        stamp=0;defensive=alert;
        // Keep evidence, not a self-renewing authorization. A daily alert
        // alone can never extend the age of a route or an escort.
        for(unsigned i=0;i<regions;++i){
            if(!alert||!fresh(selected[i],now,32)||!fresh(observedAt[i],now,49)){
                if(route[i])route[i]=0;
                if(selected[i])selected[i]=0;
            }
            if(wanted[i])wanted[i]=0;
            if(gap[i])gap[i]=0;
            if(targets[i])targets[i]=0;
        }
        stamp=now;return true;
    }
    if(cmd==9339&&r==0&&f[2]==one&&landing110::enabled&&hlym95::bound&&!hlym95::fault){
        landing110::warm=now+1;return true;
    }
    if(cmd==9340&&!r&&f[2]==one){landing110::crisis=now+1;return true;}
    if(cmd>=9341&&cmd<=9345&&extended&&airBound&&live(now))return air111::packet(cmd,r,f[2]/one,now);
    if(!r||!live(now))return false;
    if(cmd==9338&&extended&&f[2]>=one&&f[2]<=4*one){targets[r]=(now<<3)|U(f[2]/one);return true;}
    if(f[2]!=one)return false;
    if(defensive&&(cmd==9336||cmd==9337||cmd==9334))return false;
    if(cmd==9336){wanted[r]=now;return match(r,now);}
    if(cmd==9337&&extended){gap[r]=now;return true;}
    if(!fresh(route[r],now,32))return false;
    if(cmd==9333)return true;
    if(cmd==9334){if(!airBound)return false;selected[r]=now;return true;}
    return cmd==9335&&fresh(requested[r],now,32);
}
inline bool german(P gs,P country) noexcept {
    return country&&hlym92::german(gs,get<unsigned>(country,8));
}
inline bool observe(P objective,U now) noexcept {
    auto n=get<unsigned>(objective,0x1c);
    auto ptr=get<const P*>(objective,0x10);
    if(!ptr||!n||n>128)return false;
    unsigned list[128];
    for(unsigned i=0;i<n;++i){
        if(!ptr[i])return false;
        auto id=get<unsigned>(ptr[i],0x60);
        if(!id||id>=regions)return false;
        list[i]=id;
    }
    Mask item{};item.hour=now;
    for(unsigned i=0;i<n;++i)item.bits[list[i]/64]|=1ull<<(list[i]%64);
    Lock guard;
    for(unsigned i=0;i<n;++i)observedAt[list[i]]=now;
    if(extended&&airBound&&!defensive){
        bool authorized=false;
        for(unsigned i=0;i<n;++i)if(fresh(wanted[list[i]],now,24)){authorized=true;break;}
        if(authorized)for(unsigned i=0;i<n;++i){
            const auto id=list[i];
            if((fresh(gap[id],now,24)||(air111::ready(now)&&fresh(wanted[id],now,24)))&&!fresh(selected[id],now,24)){
                if(air111::ready(now))++air111::convoy;
                route[id]=now;selected[id]=now;++late;
            }
        }
    }
    auto dest=&paths[0];
    for(auto& p:paths){
        if(!std::memcmp(item.bits,p.bits,sizeof(item.bits))){dest=&p;break;}
        if(p.hour<dest->hour)dest=&p;
    }
    *dest=item;
    ++reads;return true;
}
// One owner per mission. Work from validated native requests, not an
// equipment count. The original allocator retains legality, range and fuel.
// Run after the vanilla validation scan and before any HQ110 modifications.
// No aircraft pointers or row pointers outlive this allocation pass.
inline bool coordinate(unsigned char* data,I* totals,unsigned n,U now,air111::Snapshot& view) noexcept {
 using air111::minimum;
 air111::Plan plans[regions]{};
 constexpr unsigned mission[]={0,1,3,4,8};
 I room[]={360*one,180*one,240*one,120*one,180*one};
 auto wish=[&](unsigned id,unsigned j)->I&{
   return *reinterpret_cast<I*>(data+(id-1)*0x4f8+0x78+8*mission[j]);
 };
 // Batch only telemetry. Region freshness and decision state remain live.
 U local_observed{},local_dock{},local_oppose{},local_assigned{},local_protectedZones{},local_home{},local_wait{},local_covered{};
 // Stable priority order, no second and third scans through empty plans.
 unsigned short byTier[3][regions];unsigned used[3]{};
 const bool alert=defensive.load();
 bool urgent=false;
 for(unsigned i=1;i<=n;++i){
    auto row=data+(i-1)*0x4f8;
    auto region=get<P>(row,0);auto& z=view.z[i];
    auto sig=targets[i].load();z.role=fresh(sig>>3,now,32)?unsigned(sig&7):0;
    if(z.fighters)++local_observed;
    if(z.ships){local_dock+=z.ships;air111::portSeen[i]=now;}
    else if(air111::portSeen[i].load())air111::portSeen[i]=0;
    if((z.flags&1)&&z.enemy>0)air111::superior[i]=now;else if(air111::superior[i].load())air111::superior[i]=0;
    if(z.enemy>0)++local_oppose;
    local_assigned+=z.bomb;
    if(!region||i>=view.recordEnd||get<I>(row,16)<=0||get<unsigned>(row,8)==5){plans[i].defend=true;continue;}
    const bool sea=get<I>(region,0xa8)>one/2;
    const bool approved=fresh(selected[i],now,32)&&fresh(route[i],now,49);
    // During an alert cover previously approved lanes or a recently
    // validated sea objective with a native naval request. Neither starts an invasion.
    const bool lane=sea&&(alert?(fresh(observedAt[i],now,49)&&(approved||wish(i,3)>0)):approved);
    if(lane&&(wish(i,0)||wish(i,3)))requested[i]=now;
    auto& p=plans[i];
    auto zone=z;
    if(alert&&!wish(i,4))zone.ships=0; // observation is not a new raid request
    p=air111::policy(zone,wish(i,0),wish(i,1),wish(i,2),wish(i,3),wish(i,4),lane,sea,view.freeWings>0);
    if(alert){
        if(p.port>0)p.port=0;
        if(p.strat>0)p.strat=0;
        if(p.naval>0&&(!lane||!wish(i,3)))p.naval=0;
    }
    if(p.fighter||p.cas||p.strat||p.naval||p.port){
      const unsigned tier=p.urgent?0:(p.hold||z.enemy||z.role==2||z.ships?1:2);
      byTier[tier][used[tier]++]=static_cast<unsigned short>(i);
    }
    if(p.defend)++local_protectedZones;
    if(p.urgent){urgent=true;++local_home;}
    if(p.hold)++local_wait;
    if(z.fighters&&(wish(i,2)||wish(i,3)||wish(i,4)))++local_covered;
 }
 if(local_observed)air111::observed.fetch_add(local_observed,std::memory_order_relaxed);
 if(local_dock)air111::dock.fetch_add(local_dock,std::memory_order_relaxed);
 if(local_oppose)air111::oppose.fetch_add(local_oppose,std::memory_order_relaxed);
 if(local_assigned)air111::assigned.fetch_add(local_assigned,std::memory_order_relaxed);
 if(local_protectedZones)air111::protectedZones.fetch_add(local_protectedZones,std::memory_order_relaxed);
 if(local_home)air111::home.fetch_add(local_home,std::memory_order_relaxed);
 if(local_wait)air111::wait.fetch_add(local_wait,std::memory_order_relaxed);
 if(local_covered)air111::covered.fetch_add(local_covered,std::memory_order_relaxed);
 air111::regionsRead+=n;air111::reserve+=view.freeWings;
 // Allocate additions in three tiers; a small neutral region with a low id
 // must never use up the home-defense or first-strike cover budget.
 I homeExtra=0;
 for(int tier=0;tier<3;++tier)for(unsigned k=0;k<used[tier];++k){
    const auto i=byTier[tier][k];auto& p=plans[i];
    I delta[]={p.fighter,p.cas,p.strat,p.naval,p.port};
    for(unsigned j=0;j<5;++j){
        I d=minimum(delta[j],room[j]);auto& w=wish(i,j);
        if(!d||w+d<0||totals[mission[j]]+d<0)continue;
        if(d>0){
           if(!w&&j==3)++seeded;
           if(!w&&j==4)++air111::raid;
           if(!j){air111::extra+=d/one;if(p.urgent)homeExtra+=d;}
           if(j==1)++air111::support;
           room[j]-=d; ++boosts;
           constexpr unsigned col[]={0,4,3,1,2};++changes[col[j]];
        }
        w+=d;totals[mission[j]]+=d;
    }
 }
 // Only after the identifiable idle/training reserve has run out, free part
 // of uncontested rear patrol requests. Positive combat requests never fund it.
 if(urgent&&!view.freeWings&&homeExtra){
    for(unsigned i=1;i<=n&&homeExtra>=one;++i){
        auto& z=view.z[i];auto& f=wish(i,0);
        if(plans[i].defend||z.enemy||z.ships||z.role||z.other||!z.fighters||!(z.flags&4)||
           wish(i,1)||wish(i,2)||wish(i,3)||wish(i,4)||f<=120*one)continue;
        auto take=minimum(homeExtra,minimum(f/4,f-120*one));
        if(take<one)continue;
        f-=take;totals[0]-=take;homeExtra-=take;air111::quiet+=take/one;
    }
 }
 ++air111::passes;return true;
}

inline bool air(unsigned char* entries,I* totals,U now,air111::Snapshot* snap=nullptr) noexcept {
    if(!entries||!totals)return false;
    if(defensive&&(!snap||!boost||!extended||!air111::ready(now)))return false;
    const unsigned n=get<unsigned>(entries,12);
    auto data=get<unsigned char*>(entries,0);
    if(!data||!n||n>=regions)return false;
    constexpr unsigned mission[]={0,4,8,3,1}; // fighter, naval, port, strategic, CAS
    I sum[5]{};
    struct Slot {I* field;I delta;unsigned id;unsigned kind;unsigned rank;};
    // Retain strongest candidates per mission instead of first map IDs.
    Slot slots[5][8]{};
    unsigned count[5]{};
    for(unsigned i=0;i<n;++i){
        auto row=data+i*0x4f8;auto region=get<P>(row,0);const unsigned id=i+1;
        if(region&&get<unsigned>(region,0x60)!=id)return false;
        const bool positive=region&&get<I>(row,16)>0&&get<unsigned>(row,8)!=5;
        const bool sea=positive&&get<I>(region,0xa8)>one/2;
        const bool lane=sea&&fresh(selected[id],now,32)&&fresh(route[id],now,49);
        const U sig=targets[id].load();
        const unsigned role=fresh(sig>>3,now,32)?unsigned(sig&7):0;
        for(unsigned j=0;j<5;++j){
            auto field=reinterpret_cast<I*>(row+0x78+mission[j]*8);
            const I q=*field;
            if(q<0||q>2000000*one)return false;
            sum[j]+=q;
            if(!positive||snap)continue;
            I delta=0;unsigned rank=1;
            if(j==0&&lane&&q)delta=q/3;
            if(j==1&&sea){
                if(lane){rank=4;delta=q?q/3:(extended?24*one:0);}
                else if(extended&&q)delta=q/4;
            }
            if(extended&&j==2&&q){delta=q/2;rank=role==4?3:2;}
            if(extended&&j==3&&q&&role){
                // Near conquest: preserve ordinary industry, retain original
                // request. Enemy front-line rail hubs outrank rear industry.
                rank=role==2?5:role==3?3:role==4?2:1;
                delta=role==2?q/2:role==3?q/3:role==4?q/4:0;
            }
            if(extended&&j==4&&q&&(role==1||role==2)){rank=2;delta=q/5;}
            const I limit[]={80,40,60,80,60};
            if(delta>limit[j]*one)delta=limit[j]*one;
            if(delta<one)continue;
            unsigned k=count[j];
            while(k>0&&(slots[j][k-1].rank<rank||
                    (slots[j][k-1].rank==rank&&slots[j][k-1].delta<delta))){
                if(k<8)slots[j][k]=slots[j][k-1];--k;
            }
            if(k<8)slots[j][k]={field,delta,id,j,rank};
            if(count[j]<8)++count[j];
        }
    }
    if(sum[0]!=totals[0]||sum[1]!=totals[4])return false;
    ++passes;
    if(snap&&boost&&extended&&air111::ready(now)){
        for(unsigned j=0;j<5;++j)if(sum[j]!=totals[mission[j]]){++badSums;return false;}
        if(sum[2]>0)++portSeen;
        return coordinate(data,totals,n,now,*snap);
    }
    I room[5]={240*one,120*one,180*one,240*one,180*one};
    for(unsigned j=0;j<5;++j){
        if(!extended&&j>1)break;
        if(sum[j]!=totals[mission[j]]){++badSums;continue;}
        if(j==2&&sum[j]>0)++portSeen;
        for(unsigned i=0;i<count[j]&&room[j];++i){
            auto s=slots[j][i];
            if(s.delta>room[j])s.delta=room[j];
            if((j==0||j==1)&&*s.field>0&&fresh(selected[s.id],now,32)&&fresh(route[s.id],now,49))requested[s.id]=now;
            if(!boost)continue;
            if(j==1&&!*s.field)++seeded;
            *s.field+=s.delta;totals[mission[j]]+=s.delta;room[j]-=s.delta;
            ++boosts;++changes[j];
        }
    }
    return true;
}

// Read-only mission census. Unknown layouts must not veto the land census.
inline bool fleet(P country,unsigned tag) noexcept {
    auto f=get<const P*>(country,0x278);
    auto nf=get<unsigned>(country,0x284);
    if(!f||!nf||nf>1024)return false;
    unsigned local[10]{},total=0;
    for(unsigned i=0;i<nf;++i){
        if(!f[i])return false;
        auto group=get<const P*>(f[i],0xb8);
        auto nt=get<unsigned>(f[i],0xc4);
        if(nt>1024||(!group&&nt))return false;
        for(unsigned j=0;j<nt;++j){
            auto task=group[j];
            if(!task||get<P>(task,0x340)!=f[i])return false;
            if(get<unsigned>(task,0x1d8)!=tag||(get<int>(task,0x1dc)>0&&get<unsigned>(task,0x1dc)!=tag))continue;
            unsigned m=get<unsigned>(task,0x374),ns=get<unsigned>(task,0x354);
            if(m>=10||ns>8192||total+ns>100000)return false;
            local[m]+=ns;total+=ns;
        }
    }
    if(!total)return false;
    for(unsigned i=0;i<10;++i)ships[i]=local[i];
    ++samples;return true;
}
inline void census(P ger,unsigned tag,U now) noexcept {
    if(!live(now)||fleetOff||now%6)return;
    __try{if(!fleet(ger,tag))++fleetReject;}
    __except(1){fleetOff=true;++fleetReject;}
}
}
