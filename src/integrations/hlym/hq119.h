#pragma once
#include <algorithm>
#include "hlym97.h"

// HQ119: an authenticated list of current opponents, not a guess from map
// ownership. Only Clausewitz country scopes (three bytes, little endian).
namespace hq119 {
using U=hlym95::U;
constexpr unsigned P=hlym97::provinces, Max=16384, Cap=256;
inline unsigned code(const char* s) noexcept {
 unsigned a=0;
 for(unsigned i=0;i<3;i++){
    unsigned b=(unsigned char)s[i];if(b>='a'&&b<='z')b-=32;
    if(!(b>='A'&&b<='Z')&&!(b>='0'&&b<='9'))return 0;
    a|=b<<(8*i);
 }
 return a;
}
inline unsigned country(int64_t x) noexcept {
 if((U(x)>>24)!=64)return 0;
 char t[]={char(x),char(x>>8),char(x>>16)};
 return code(t);
}
struct Roster {
 U stamp;
 unsigned n,ids[Cap];
 bool contains(unsigned v)const noexcept{return std::find(ids,ids+n,v)!=ids+n;}
};
inline Roster receiving{},live{};
inline bool open{};
inline unsigned revision{},rosterEpoch{};
struct Sight {
 U when;
 unsigned n,scanned,incoming,suspected;
 struct Tile{unsigned short present,coming;};
 Tile tile[P];
 unsigned short state[2048];
 bool fresh(U now)const noexcept{return when&&now>=when&&now-when<9;}
 // Pressure is a local observation, never a claim that the unit has arrived.
 unsigned proximity(unsigned p,bool forecast)const noexcept{
  if(!p||p>=P)return 0;
  unsigned sum=0;
  for(unsigned i=geo120::get().offsets[p];i<geo120::get().offsets[p+1];++i){
   const auto& t=tile[geo120::get().neighbors[i]];sum+=forecast?t.coming:t.present;
  }
  return sum;
 }
};
inline Sight view{};
inline unsigned sourceStops{},attackStops{},lastVotes{},lastMarch{},lastInheritance{};
inline void clear() noexcept{
 open=false;live={};view.when=0;++revision;++rosterEpoch;
 sourceStops=attackStops=lastVotes=lastMarch=lastInheritance=0;
}
inline bool roster(const int64_t* f,int cmd,U now)noexcept{
 constexpr int64_t scale=100000;
 if(!now||f[0]!=-119*scale||country(f[1])!=code("GER"))return false;
 if(cmd==9346){
  open=f[2]==0;receiving={};receiving.stamp=now;return open;
 }
 if(!open||receiving.stamp!=now)return false;
 if(cmd==9347){
  auto a=country(f[2]);
  if(!a||a==code("GER")||receiving.n>=Cap||receiving.contains(a)){open=false;return false;}
  receiving.ids[receiving.n++]=a;return true;
 }
 if(cmd!=9348)return false;
 open=false;
 if(f[2]!=receiving.n*scale)return false;
 // Don't reuse a warning across capitulation, diplomatic change or reload.
 bool changed=live.n!=receiving.n;
 if(!changed)for(unsigned i=0;i<live.n;i++)if(!receiving.contains(live.ids[i])){changed=true;break;}
 if(changed||!receiving.n){view.when=0;++rosterEpoch;}
 live=receiving;++revision;return true;
}
inline bool inbound(unsigned state,U now)noexcept{
 return state&&state<2048&&view.fresh(now)&&view.state[state]>=2;
}
inline bool edge(unsigned p,unsigned q)noexcept{
 if(!p||!q||p>=P||q>=P)return false;
 for(unsigned i=geo120::get().offsets[p];i<geo120::get().offsets[p+1];++i)
  if(geo120::get().neighbors[i]==q)return true;
 return false;
}

struct Track {
 U id;unsigned owner,pos,end,steps;
 bool operator<(const Track& b)const noexcept{return id<b.id;}
};
struct Round {
 Track t[Max];unsigned n;U at;
 const Track* find(const Track& k)const noexcept{
  auto a=std::lower_bound(t,t+n,k);return a!=t+n&&a->id==k.id?a:nullptr;
 }
};
struct Observer {
 Round rounds[2];unsigned cur;
 Sight next;
 U arrivals[Max]; // country code in high word, destination in low word
 void begin(U now)noexcept{
  cur^=1;rounds[cur].n=0;rounds[cur].at=now;
  std::memset(&next,0,sizeof(next));next.when=now;
 }
 bool add(const Track& k,bool march)noexcept{
  if(++next.scanned>Max)return false;
  if(!k.pos||k.pos>=P||!k.id||!k.owner)return true;
  if(geo120::get().offsets[k.pos]==geo120::get().offsets[k.pos+1])return true;
  ++next.tile[k.pos].present;
  if(!march||!k.steps||k.steps>12||k.pos==k.end||!k.end||k.end>=P)return true;
  auto& a=rounds[cur];a.t[a.n++]=k;
  ++next.suspected;
  const auto& b=rounds[cur^1];
  if(!b.at||a.at<=b.at||a.at-b.at>9)return true;
  const auto* old=b.find(k);
  if(!old||old->owner!=k.owner||old->end!=k.end||old->pos==k.pos||old->steps<=k.steps||k.steps>6)return true;
  arrivals[next.incoming]=(U(k.owner)<<32)|k.end;
  ++next.tile[k.end].coming;++next.incoming;
  const auto& mapping=geo120::get().state;
  if(k.end<sizeof(mapping)/sizeof(mapping[0])){
   const unsigned s=mapping[k.end];if(s&&s<2048&&k.pos<sizeof(mapping)/sizeof(mapping[0])&&mapping[k.pos]&&mapping[k.pos]!=s)++next.state[s];
  }
  return true;
 }
 bool finish()noexcept{
  auto& a=rounds[cur];std::sort(a.t,a.t+a.n);
  for(unsigned i=1;i<a.n;i++)if(a.t[i].id==a.t[i-1].id)return false;
  return true;
 }
};
} // namespace hq119
