#pragma once
#include "geo120.h"
// Commands under the HQ93 guard, single-player only. A complete set of
// North American states is published once per US campaign / save session.
namespace hq120 {
using U=hlym95::U;
constexpr int64_t scale=100000;
struct Focus {
 bool states[geo120::stateCap];
 unsigned n;
 U when;
 bool active(U now)const noexcept{return n&&hlym95::recent(when,now,30);}
 bool away(unsigned s,unsigned dest=0)const noexcept{
  return s&&s<geo120::stateCap&&!states[s]&&dest<geo120::stateCap&&!states[dest];
 }
};
inline Focus live{},pending{};
inline unsigned phase{},released{};
inline U stamp{};
inline void clear()noexcept{live={};pending={};stamp=phase=released=0;}
inline bool message(const int64_t* f,int cmd,int sid,U now)noexcept{
 if(!now||f[0]!=-120*scale||hq119::country(f[1])!=hq119::code("GER"))return false;
 if(cmd==9349){
  if(f[2]<0||f[2]>4*scale||f[2]%scale)return false;
  phase=unsigned(f[2]/scale);stamp=now;pending={};
  if(phase!=4)live={};
  else if(live.n)live.when=now;
  else pending.when=now;
  return true;
 }
 if(stamp!=now||phase!=4)return false;
 if(cmd==9350)return live.active(now);
 if(pending.when!=now)return false;
 if(cmd==9351){
  if(sid<=0||sid>=int(geo120::stateCap)||pending.states[sid]){pending={};return false;}
  pending.states[sid]=true;++pending.n;return true;
 }
 if(cmd!=9352||!pending.n||f[2]!=scale*pending.n){pending={};return false;}
 live=pending;pending={};return true;
}
}
