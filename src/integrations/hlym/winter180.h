#pragma once
#include <windows.h>
#include <intrin.h>
#include <initializer_list>
#include <cstdint>
#include <cstring>
#include <atomic>
#include "hlym92.h"
#include "world.hpp"

// Postern player integration. This is a simulation-hour ledger, never a list of retained CArmy pointers.
namespace winter180 {
using A=uintptr_t; using U=uint32_t; using I=int64_t;
struct Rule { U refill, duration, rest, reload, initial, cap, idleGain, missGain; };
inline constexpr Rule rules[]={
 // recovery days, shield hours, rest days, reload days, hit chances/gains in points
 {7,  8,30,30, 10, 40,10,10},
 {5, 16,30,20, 15, 50,10,15},
 {3, 24,30,10, 20, 60,15,20},
 {2, 48,15, 5, 30, 70,20,30},
 {1,240, 5, 1, 50, 90,40,40},
 {0,  0, 0, 0,100,100, 0, 0}
};
struct Unit {
 A key; U org,until,lock,shot; bool queued,dead;
 uint8_t loadedChance,shotTier;
 U damageReady,deleteReady;
};
// shot is when the single round becomes ready, NOT when it was fired.
// Start the clock in the existing peacetime census; defer idle math until a shot.
inline void primeShot(Unit& v,U level,U hour){
 if(v.loadedChance&&v.shotTier==level)return;
 v.loadedChance=uint8_t(rules[level].initial);
 v.shotTier=uint8_t(level);
 if(v.shot<hour||level==5)v.shot=hour;
}
inline U shotChance(const Unit& v,U hour){
 const Rule& r=rules[v.shotTier];
 if(!r.reload)return 100;
 if(hour<v.shot)return 0;
 const uint64_t cycles=(hour-v.shot)/(24*r.reload);
 const uint64_t chance=v.loadedChance+cycles*r.idleGain;
 return chance<r.cap?U(chance):r.cap;
}
inline bool fireShot(Unit& v,U hour,U roll){
 const Rule& r=rules[v.shotTier];
 const U chance=shotChance(v,hour);
 if(!chance)return false;
 const bool hit=roll<chance;
 const U next=hit?r.initial:chance+r.missGain;
 v.loadedChance=uint8_t(next<r.cap?next:r.cap);
 v.shot=hour+24*r.reload;
 return hit;
}
struct Report { U pulses,rows,locks,blocked,refills,fired,hits,empty,deleted,errors; };
inline Report stats{};
struct Protection { U transferReady,damage,deletion,transfer,mixed; };
inline Protection protections{};
inline bool sites182=false;

inline Unit table[65536]{};
inline SRWLOCK mutex=SRWLOCK_INIT;
struct Guard { Guard(){AcquireSRWLockExclusive(&mutex);} ~Guard(){ReleaseSRWLockExclusive(&mutex);} };
inline U now,stamp,ger,epoch,tier=6,randomState;
inline A image;
inline std::atomic<bool> running{},installed{};
using Setter=void(__fastcall*)(A,I);
inline Setter setOrg;
template<class T> inline T get(A p,U off){T x;std::memcpy(&x,(const void*)(p+off),sizeof x);return x;}
inline bool army(A p){return p&&get<A>(p,0)==image+0x29e33c8&&!get<U>(p,8);}
inline bool ours(A p){return get<U>(p,0x1d8)==ger&&get<U>(p,0x1e0)==ger;}
inline U bucket(A k){return U(((k^(k>>32))*11400714819323198485ull)>>48);}
inline Unit* slot(A k,bool create){
 if(k<2)return nullptr;
 U i=bucket(k);
 for(U n=0;n<65536;++n,i=(i+1)&65535){
  Unit& v=table[i];if(v.key==k)return &v;
  if(!v.key){if(!create)return nullptr;v={k};return &v;}
 }
 if(create)++stats.errors;
 return nullptr;
}
// Under mutex only. Move a record iff the gap lies on its linear probe path.
// No live slot pointers escape the guard; no tombstones or periodic full rebuild.
inline void eraseSlot(Unit* victim){
 U gap=U(victim-table);
 table[gap]={};
 for(U i=(gap+1)&65535;table[i].key;i=(i+1)&65535){
  const U start=bucket(table[i].key);
  if(((gap-start)&65535)<((i-start)&65535)){
   table[gap]=table[i];table[i]={};gap=i;
  }
 }
}
inline Unit* state(A u,bool create=true){return slot(get<A>(u,24),create);}
inline U draw(U n){
 U x=randomState;
 do {x^=x<<13;x^=x>>17;x^=x<<5;}while(x>UINT32_MAX-UINT32_MAX%n);
 randomState=x;return (x-1)%n;
}
inline bool active(){return running&&tier<=5&&stamp&&now>=stamp&&now-stamp<=24&&!stats.errors;}
// All access under Guard. The save owns the campaign window; the daily
// pulse republishes current GER cores. No stored map or unit pointers.
struct Theatre {
 static constexpr U states=2048;
 U end{},coreStamp[states]{},seen[states]{};
 struct Contact { U state,tag,date; } contacts[4096]{};
 void clear(){std::memset(this,0,sizeof(*this));}
 void stop(){end=0;std::memset(coreStamp,0,sizeof(coreStamp));}
 bool fresh(U t)const{return t&&now>=t&&now-t<=24;}
 bool home(U sid)const{return sid&&sid<states&&now<end&&fresh(coreStamp[sid]);}
 void record(U sid,U tag){
  if(!sid||sid>=states||!tag)return;
  seen[sid]=now;
  U i=(sid*31u+tag*2654435761u)&4095;
  for(U j=0;j<4096;++j,i=(i+1)&4095){
   auto& row=contacts[i];
   if(!fresh(row.date)||(row.state==sid&&row.tag==tag)){row={sid,tag,now};return;}
  }
 }
 bool match(U sid,U tag)const{
  if(!sid||sid>=states||!fresh(seen[sid]))return false;
  if(!tag)return true;
  U i=(sid*31u+tag*2654435761u)&4095;
  for(U j=0;j<4096;++j,i=(i+1)&4095){
   auto& row=contacts[i];if(!fresh(row.date))return false;
   if(row.state==sid&&row.tag==tag)return true;
  }
  return false;
 }
};
inline Theatre theatre{};
inline U location(A u,bool domestic){
 A pos=get<A>(u,0x1f0);if(!pos||(domestic&&get<U>(pos,0x188)!=ger))return 0;
 A st=get<A>(pos,0xc0);return st?get<U>(st,0x58):0;
}
inline bool homeland(A u){return now<theatre.end&&theatre.home(location(u,true));}
inline bool campaign(int op,U arg,U tag){
 Guard guard;if(!active())return false;
 if(op==181){
  if(arg==0)theatre.stop();
  else if(arg==1||arg==2){
   if(arg==1||!theatre.end)theatre.end=now+720;
   std::memset(theatre.coreStamp,0,sizeof(theatre.coreStamp));
  }else return false;
  return true;
 }
 if(!arg||arg>=Theatre::states)return false;
 if(op==182&&now<theatre.end){theatre.coreStamp[arg]=now;return true;}
 return op==183&&theatre.match(arg,tag);
}
inline void reset(U gen,U t){
 theatre.clear();
 std::memset(table,0,sizeof table);stats={};protections={};epoch=gen;stamp=ger=0;tier=6;randomState=t|1u;
}
// Single-player simulation only; each selected victim is a distinct debit.
inline constexpr U damageDays[]={7,5,3,2,1}, lossDays[]={30,20,15,7,3};
inline bool eligible182(){return sites182&&installed&&active()&&tier<5&&ger;}
inline bool spend182(U& ready,U days,U& count){
 if(now<ready)return false;
 ready=now+24*days;++count;return true;
}
inline bool individual182(A u,bool deletion){
 Guard guard;
 if(!sites182||!active()||!army(u)||!ours(u)||get<I>(u,0x420)<=0)return false;
 auto v=state(u);
 if(!v||v->queued||v->dead)return false;
 if(tier==5)return true;
 return deletion?spend182(v->deleteReady,lossDays[tier],protections.deletion)
                :spend182(v->damageReady,damageDays[tier],protections.damage);
}
inline bool deleteSite182(U pc,unsigned char refund,unsigned char direct){
 return pc==0x36e3c0&&!refund&&direct==1;
}
inline bool transfer182(U origin,U armies,bool mixed){
 Guard guard;
 if(!sites182||!active()||origin!=ger||!armies||armies>16384)return false;
 if(tier!=5&&!spend182(protections.transferReady,lossDays[tier],protections.transfer))return false;
 if(mixed)++protections.mixed; // subset of all blocked army transfers
 return true;
}
inline bool signal(int level){
 Guard guard;
 if(!installed||!running||!ger||stats.errors)return false;
 if(level==-1)return active();
 if(level<0||level>6)return false;
 if(level==6)theatre.clear();
 tier=U(level);stamp=now;++stats.pulses;return active();
}
inline void restore(A u,Unit& v){
 if(v.dead||v.queued||get<I>(u,0x420)<=0||(tier!=5&&now<v.org))return;
 A s=get<A>(u,0x138); if(!s)return;
 I cap=get<I>(s,0x280),org=get<I>(u,0x428);
 if(cap<=0||org<0||org>(cap-1)/20)return;
 setOrg(u,cap);
 if(get<I>(u,0x428)!=cap){++stats.errors;return;}
 v.org=now+rules[tier].refill*24;++stats.refills;
}
inline bool shield(Unit& v){
 if(tier==5)return true;
 if(now>=v.lock){
  v.until=now+rules[tier].duration;v.lock=v.until+24*rules[tier].rest;++stats.locks;
 }
 return now<v.until;
}
inline void census(A gs){
 A list=get<A>(gs,0x310);U n=get<U>(gs,0x31c);
 if(!list||n>8192)return;
 for(U i=0;i<n;++i){
  A c=get<A>(list,i*8);if(!c||get<U>(c,8)!=ger)continue;
  A units=get<A>(c,0x290);U m=get<U>(c,0x29c);if(!units||m>16384)return;
  for(U j=0;j<m;++j){
   A u=get<A>(units,j*8);if(!army(u)||!ours(u))continue;
   if(auto v=state(u)){primeShot(*v,tier,now);restore(u,*v);}
  }
  return;
 }
}
inline void begin(A gs,U gen,bool (*allowed)(A,U)=nullptr){
 Guard guard;running=false;
 if(!installed||!gs||get<A>(image,0x33ee030)!=gs||(get<unsigned char>(gs,0xc0)&1)||get<U>(gs,0x104)>1)return;
 U t=get<U>(gs,0x468);if(!t)return;
 if(epoch!=gen||t<now||t-now>1)reset(gen,t);
 now=t;
 if(!ger){
  U count=get<U>(gs,0x364);if(count>8192)return;
  for(U j=1;j<count;++j)if(hlym92::german((const uint8_t*)gs,j)){ger=j;break;}
 }
 if(allowed&&ger&&!allowed(gs,ger)){stamp=0;tier=6;return;}
 running=ger!=0;
 if(active())census(gs);
}
inline void removal(A u,bool deleting){
 if(!installed||!army(u))return;
 Guard guard;auto v=state(u,!deleting&&active());if(!v)return;
 if(deleting){if(v->dead)++stats.deleted;eraseSlot(v);}
 else v->queued=true;
}
inline bool legal(A u){
 if(!army(u)||get<unsigned char>(u,0x24c)||get<I>(u,0x420)<=0||get<I>(u,0x428)<=0)return false;
 auto v=state(u,false);return !v||(!v->queued&&!v->dead);
}
struct Front { A data; U n;
 A at(U i)const{return get<A>(data,i*8);}
 bool contains(A u)const{for(U i=0;i<n;++i)if(at(i)==u)return true;return false;}
};
inline Front front(A side){return {get<A>(side,0xe8),get<U>(side,0xf4)};}
inline thread_local A left{},right{};
inline void damage(A u,I& h,I& o,bool after){
 if(!running||!army(u))return;
 Guard guard;if(!active()||!ours(u))return;
 auto v=state(u);if(!v||v->dead||v->queued)return;
 if(after){restore(u,*v);return;}
 if(get<unsigned char>(u,0x24c))return;
 bool protectedNow=tier!=5&&now<v->until;
 if(!protectedNow&&left&&right){
  for(A side:{left,right}){
   auto f=front(side);
   if(f.n<=4096&&f.data&&f.contains(u)){protectedNow=homeland(u)||shield(*v);break;}
  }
 }
 if(protectedNow&&(h>0||o>0)){if(h>0)h=0;if(o>0)o=0;++stats.blocked;}
}
inline void volley(Front us,Front them){
 for(U i=0;i<us.n;++i){
  A u=us.at(i);if(!army(u)||!ours(u)||get<unsigned char>(u,0x24c))continue;
  Unit* v=state(u);if(!v||v->queued||v->dead||get<I>(u,0x420)<=0)continue;
  restore(u,*v);if(get<I>(u,0x428)<=0)continue;
  if(!homeland(u))shield(*v);
  primeShot(*v,tier,now);
  if(now<v->shot)continue;
  // Reservoir sampling over the still-live opposing line. No pending duplicate targets.
  A target=0;U n=0;
  for(U j=0;j<them.n;++j){
   A p=them.at(j);
   if(legal(p)&&get<U>(p,0x1d8)!=ger&&get<U>(p,0x1e0)!=ger&&draw(++n)==0)target=p;
  }
  if(!target){++stats.empty;continue;}
  ++stats.fired;
  if(!fireShot(*v,now,draw(100)))continue;
  auto enemy=state(target);if(!enemy)return;
  // Zero current combat values only. The original leave/settlement owns physical removal.
  enemy->dead=true;
  setOrg(target,0);I zero=0;std::memcpy((void*)(target+0x420),&zero,sizeof zero);
  ++stats.hits;
 }
}
inline bool pair(A a,A b){
 if(!a||!b||get<A>(a,0)!=image+0x2a30370||get<A>(b,0)!=image+0x2a30370)return false;
 A combat=get<A>(a,0x18);
 return combat&&get<A>(b,0x18)==combat&&get<A>(combat,0x28)==a&&get<A>(combat,0x30)==b;
}
using Side=A(__fastcall*)(A,A);
inline Side original;
// Capture both sides before any volley changes legal targets.
inline void observe(Front us,Front them){
 bool present=false;
 for(U i=0;i<us.n;++i){
  A u=us.at(i);if(army(u)&&ours(u)&&legal(u)){present=true;break;}
 }
 if(!present)return;
 auto gs=reinterpret_cast<const uint8_t*>(hq126::world.load());
 for(U i=0;i<them.n;++i){
  A u=them.at(i);if(!legal(u))continue;
  U tag=get<U>(u,0x1d8);if(tag==ger||get<U>(u,0x1e0)!=tag)continue;
  U name=routes178::name(gs,tag);
  theatre.record(location(u,false),name);
 }
}
inline void engage(A a,A b){
 Guard guard;if(!active())return;
 Front x=front(a),y=front(b);
 if(x.n>4096||y.n>4096||(x.n&&!x.data)||(y.n&&!y.data)){++stats.errors;return;}
 observe(x,y);observe(y,x);
 ++stats.rows;volley(x,y);volley(y,x);
}
__declspec(noinline)inline A __fastcall roundSide(A a,A b){
 if(!running)return original(a,b);
 auto pc=A(_ReturnAddress())-image;
 bool first=pc==0x1486cf3;
 if((!first&&pc!=0x1486d04)||!(first?pair(a,b):pair(b,a)))return original(a,b);
 A prev=left,other=right;left=a;right=b;
 if(first)engage(a,b);
 A result=original(a,b);
 left=prev;right=other;return result;
}
inline bool compatible(A host){
 auto p=(const unsigned char*)host;
 return
#include "winter180_contract.inc"
 ;
}
template<class Hook>inline void install(A host,Hook hook){
 if(!compatible(host))return;
 auto p=(const unsigned char*)host;
 sites182=
#include "winter182_contract.inc"
 ;
 image=host;setOrg=Setter(host+0xcefcf0);
 installed=hook("Winter180_Front",0x134f050,5,(void*)roundSide,(void**)&original);
}
}
