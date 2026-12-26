namespace hlym98 {
namespace scout {
inline hq119::Observer obs{};
inline U epoch{},last{},bad{};
inline unsigned rosterEpoch{};
inline bool readWorld(Ptr gs,const hq119::Roster& watch)noexcept{
 const int foreign_count=field<int>(gs,0x364);
 const auto names=field<Ptr>(gs,0x358);
 const auto list=field<const Ptr*>(gs,countriesOffset);
 unsigned n=field<unsigned>(gs,countriesOffset+12);
 if(!names||foreign_count<2||foreign_count>8192||!list||!n||n>8192)return false;
 for(unsigned i=0;i<n;i++){
  auto c=list[i];if(!c)continue;
  unsigned id=field<unsigned>(c,8);if(!id||id>=unsigned(foreign_count))continue;
  auto s=names+size_t(id)*32;
  if(field<U>(s,16)!=3||field<U>(s,24)!=15)continue;
  auto foreign_tag=hq119::code(reinterpret_cast<const char*>(s));
  if(!foreign_tag||!watch.contains(foreign_tag))continue;
  ++obs.next.n;
  unsigned num=field<unsigned>(c,0x29c);
  auto us=field<const Ptr*>(c,0x290);
  if(num>hq119::Max||(num&&!us))return false;
  for(unsigned j=0;j<num;j++){
   auto u=us[j];
   if(!u||field<unsigned>(u,8)||field<unsigned>(u,0x1d8)!=id||field<unsigned>(u,0x1e0)!=id)continue;
   auto loc=field<Ptr>(u,0x1f0);if(!loc)continue;
   unsigned p=field<unsigned>(loc,0xa4),steps=field<unsigned>(u,0x20c);
   U key=(U(field<unsigned>(u,0x18))<<32)|field<unsigned>(u,0x1c);
   bool ok=steps&&steps<=12&&steps<=field<unsigned>(u,0x208)&&
     !field<uint8_t>(u,0x24c)&&!field<Ptr>(u,0x2f8)&&!field<int>(u,0x1b4);
   unsigned foreign_last=p;
   if(ok){
    auto foreign_path=field<const unsigned*>(u,0x200);
    if(!foreign_path)ok=false;
    for(unsigned l=0;ok&&l<steps;l++){
     unsigned to=foreign_path[l];ok=hq119::edge(foreign_last,to);foreign_last=to;
    }
   }
   if(!obs.add({key,foreign_tag,p,foreign_last,steps},ok))return false;
  }
 }
 return obs.next.n&&obs.finish();
}
inline void markBad()noexcept{hlym93::Guard guard;bad=epoch;}
inline bool safe(Ptr gs,const hq119::Roster& w)noexcept{
 __try{return readWorld(gs,w);}__except(EXCEPTION_EXECUTE_HANDLER){markBad();return false;}
}
inline void update(Ptr gs,U now)noexcept{
 if(!now||now%6||!hlym100::continuity||hlym95::mode(now)!=2)return;
 hq119::Roster watch;unsigned seq;
 {
  hlym93::Guard guard;
  U gen=hlym93::generation.load();
  if(epoch!=gen||now<last){epoch=gen;last=0;obs.rounds[0].at=obs.rounds[1].at=0;}
  if(bad==epoch||last==now||!hq119::live.n||!hlym95::recent(hq119::live.stamp,now,30))return;
  if(rosterEpoch!=hq119::rosterEpoch){rosterEpoch=hq119::rosterEpoch;obs.rounds[0].at=obs.rounds[1].at=0;}
  last=now;watch=hq119::live;seq=hq119::revision;
 }
 obs.begin(now);
 bool good=safe(gs,watch);
 const auto& snap=obs.next;

 {
  hlym93::Guard guard;
  if(epoch!=hlym93::generation.load()||seq!=hq119::revision||hlym95::mode(now)!=2){obs.rounds[obs.cur].at=0;return;}
  if(good)hq119::view=snap;
  else{hq119::view.when=0;obs.rounds[obs.cur].at=0;}
 }
}
}
}
