#pragma once
#include <atomic>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include "hlym95.h"
// German single-player director. All game views are borrowed for this call only.
// Layout references and validation: see HQ111 report. No new game functions called.
namespace air111 {
using U=unsigned long long; using I=int64_t; using P=const unsigned char*;
using hlym95::field;
constexpr unsigned N=512, alph=36*36*36;
constexpr I unit=100000;
inline constexpr unsigned short coast[]={
#include "coast111.inc"
};
inline bool configured=false,compatible=false;
inline bool version(P base) noexcept {return
#include "air111_check.inc"
;}
inline std::atomic<U> epoch{},hostile[alph+1]{},info[N]{},portSeen[N]{},superior[N]{};
inline std::atomic<U> passes{},invalid{},dock{},oppose{},reserve{},quiet{},home{},covered{},extra{},wait{},raid{},support{},protectedZones{},regionsRead{},observed{},assigned{},convoy{};
inline std::atomic<bool> broken{};
inline bool ready(U now) noexcept {
 return configured&&compatible&&!broken&&hlym95::recent(epoch.load(),now,32);
}
inline void reset() noexcept {
 epoch=0;
 for(unsigned i=0;i<N;++i){info[i]=portSeen[i]=superior[i]=0;}
 // Only reset the table on session transitions, not in the daily packet.
 for(auto& v:hostile)v.store(0,std::memory_order_relaxed);
}
inline bool packet(int cmd,unsigned r,I x,U now) noexcept {
 if(!configured||!compatible||broken||!now||r>=N)return false;
 if(cmd==9344&&!r&&x==1){epoch=now;return true;}
 const U batch=epoch.load();
 if(!hlym95::recent(batch,now,32))return false;
 if(cmd==9342&&!r&&x>0&&x<=alph){hostile[x]=batch;return true;}
 if(!r)return false;
 if(cmd==9341&&x>0&&x<=7){info[r]=(batch<<3)|x;return true;}
 if(cmd==9343&&x==1)return hlym95::recent(portSeen[r],now,32);
 if(cmd==9345&&x==1)return hlym95::recent(superior[r],now,32);
 return false;
}
struct Zone {I own{},enemy{}; unsigned ships{},fighters{},bomb{},other{},role{},flags{};};
struct Snapshot {Zone z[N]{}; unsigned recordEnd{},freeWings{},taskGroups{};};
inline unsigned code(P name) noexcept {
 unsigned v=0;
 for(int i=0;i<3;++i){unsigned c=name[i];if(c>='a'&&c<='z')c-=32;
 if(c>='A'&&c<='Z')v=v*36+c-'A'+10;else if(c>='0'&&c<='9')v=v*36+c-'0';else return 0;}
 return v+1;
}
inline bool array(P base,unsigned at,unsigned max,P& data,unsigned& len) noexcept {
 data=field<P>(base,at);len=field<unsigned>(base,at+12);
 return len<=max&&(!len||data);
}
inline bool ships(P c,unsigned tag,Snapshot& view) noexcept {
 P a;unsigned n;if(!array(c,0x278,1024,a,n))return false;
 for(unsigned i=0;i<n;++i){
  auto fleet=field<P>(a,i*8);if(!fleet)continue;
  P groups;unsigned count;if(!array(fleet,0xb8,1024,groups,count))return false;
  if((view.taskGroups+=count)>16384)return false;
  for(unsigned j=0;j<count;++j){
   auto t=field<P>(groups,j*8);if(!t)continue;
   if(field<P>(t,0x340)!=fleet)return false;
   if(field<unsigned>(t,0x1d8)!=tag||(field<int>(t,0x1dc)>0&&field<unsigned>(t,0x1dc)!=tag))continue;
   if(field<int>(t,0x1b4)||field<unsigned>(t,0x20c)||field<uint8_t>(t,0x24c))continue;
   P loc=field<P>(t,0x1f0);if(!loc)continue;
   unsigned id=field<unsigned>(loc,0xa4),k=field<unsigned>(t,0x354);
   if(id>=sizeof(coast)/sizeof(*coast)||!coast[id]||coast[id]>=N||k>8192)continue;
   view.z[coast[id]].ships+=k;
  }
 }
 return true;
}
// Never translate aircraft counts from a wing's nominal capacity. Only idle or
// training wings in pools with actual fighter missions are reserve evidence.
inline bool wings(P air,Snapshot& v) noexcept {
 P pools;unsigned n;if(!array(air,0x58,4096,pools,n))return false;
 unsigned scanned=0;
 for(unsigned i=0;i<n;++i){
  P p=field<P>(pools,i*8);if(!p)continue;
  P list;unsigned count;if(!array(p,0x28,4096,list,count)||(scanned+=count)>16384)return false;
  bool fighter=false;unsigned idle=0;
  for(unsigned j=0;j<count;++j){
   auto w=field<P>(list,j*8);if(!w)continue;
   if(field<P>(w,0x38)!=p)return false;
   if(field<U>(w,0x48)||field<P>(w,0x9c0))continue;
   auto m=field<unsigned>(w,0xa0);
   if(!m||m==0x800){++idle;continue;}
   P dest=field<P>(w,0xc0);if(!dest)continue;
   auto r=field<unsigned>(dest,0x60);if(!r||r>=N)continue;
   if(m&5){fighter=true;++v.z[r].fighters;}
   if(m&256)++v.z[r].bomb;
   if(m&~5u)++v.z[r].other;
  }
  if(fighter)v.freeWings+=idle;
 }
 return true;
}
inline bool read(P gs,P ger,unsigned offset,Snapshot& v,unsigned n,U now) noexcept {
 if(!gs||!ger||!offset||!ready(now)||!n||n>=N)return false;
 P list,tags,byTag,records;unsigned count,nt,c,nr,germanSlot=~0u;
 P holder=field<P>(gs,0x690);
 if(!holder||!array(gs,offset,8192,list,count)||!array(gs,0x358,8192,tags,nt)||
    !array(holder,0x30,8192,byTag,c))return false;
 for(unsigned i=0;i<count;++i){
  auto country=field<P>(list,i*8);if(!country)continue;
  if(country==ger){germanSlot=i;continue;}
  auto t=field<unsigned>(country,8);if(!t||t>=nt)continue;
  auto name=tags+t*32;
  if(field<U>(name,16)!=3||field<U>(name,24)!=15)continue;
  unsigned k=code(name);
  if(k&&hostile[k]==epoch.load()&&!ships(country,t,v))return false;
 }
 if(germanSlot>=c)return false;
 auto air=field<P>(byTag,germanSlot*8);
 if(!air||!array(air,0xe0,4096,records,nr)||nr<n)return false;
 // An unavailable pool must not be interpreted as no reserves.
 if(!wings(air,v)){++invalid;return false;}
 v.recordEnd=nr;
 for(unsigned i=1;i<=n&&i<nr;++i){
  auto& z=v.z[i];z.own=field<I>(records,i*0xa0);z.enemy=field<I>(records,i*0xa0+8);
  if(z.own<0||z.enemy<0||z.own>5000000*unit||z.enemy>5000000*unit)return false;
  const auto msg=info[i].load();if((msg>>3)==epoch.load())z.flags=unsigned(msg&7);
 }
 return true;
}
struct Plan { I fighter{},cas{},strat{},naval{},port{};bool hold{},urgent{},defend{}; };
inline I minimum(I a,I b) noexcept {return a<b?a:b;}
inline I need(I have,I want,I cap) noexcept {return have>=want?0:minimum(want-have,cap);}
inline Plan policy(const Zone& z,I f,I cas,I strat,I naval,I port,bool lane,bool sea,bool spares) noexcept {
 Plan p{};
 const bool core=(z.flags&1)!=0,recent=(z.flags&2)!=0,front=z.role==1||z.role==2;
 const bool weak=z.enemy>0&&z.own*11<z.enemy*9; // less than 45%: seize air first
 const bool shipsHere=z.ships&&!sea;
 const bool target=strat||naval||port||lane||shipsHere;
 p.urgent=core&&(recent||z.enemy>0);
 p.defend=front||p.urgent||z.enemy>0||recent||target;
 if(target&&weak){
  // Limit new requests only, never cancel orders or cut fighter/CAS requests.
  p.hold=true;p.strat=-strat;p.naval=-naval;p.port=-port;
 }else{
  if(shipsHere&&!port)p.port=minimum(60,6*I(z.ships))*unit;
  else if(port)p.port=minimum(60*unit,port/2);
  if(strat&&z.role)p.strat=minimum(80*unit,z.role==2?strat/2:z.role==3?strat/3:z.role==4?strat/4:0);
  if(sea)p.naval=lane?(naval?minimum(40*unit,naval/3):24*unit):minimum(40*unit,naval/4);
 }
 // Contested without a fighter wing on station: don't surge bombers
 // just because the mixed air-power estimate crossed 45%.
 if(target&&!weak&&z.enemy>z.own&&!z.fighters){
  p.strat=-(strat/2);p.naval=-(naval/2);p.port=-(port/2);
 }
 // Raise the mission, not one arbitrary airplane model. Native role, range
 // and supply tests still apply, including to multi-role tactical bombers.
 if(front&&cas&&!weak)p.cas=minimum(60*unit,cas/5);
 if(p.urgent||target||(front&&z.enemy>0)){
  I want=weak?minimum(320*unit,80*unit+z.enemy*11/10):
      z.enemy?minimum(200*unit,60*unit+z.enemy/2):p.urgent?100*unit:target?48*unit:0;
  if(!spares&&!p.urgent&&!weak)want=minimum(want,24*unit);
  p.fighter=need(f,want,p.urgent?180*unit:weak?120*unit:80*unit);
  if(weak&&!z.fighters&&!p.fighter&&f<480*unit)p.fighter=minimum(40*unit,480*unit-f);
 }
 return p;
}
}
