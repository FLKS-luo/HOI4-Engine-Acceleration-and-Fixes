// Runs after HQ118, under the same guard. Keep a limited extra local
// reserve only in contact or facing a confirmed approach. No new donors.
inline unsigned sustain(const Unit* us,unsigned n,uint8_t* votes,uint8_t* why,U now,bool urgent) noexcept{
 const auto& intel=hq119::view;
 if(!intel.fresh(now))return 0;
 const auto& prior=formation.frames[formation.active^1];
 const bool fresh=hlym95::recent(prior.tick,now,37)&&prior.tick<now;
 unsigned kept=0;
 for(unsigned i=0;i<n&&kept<48;i++){
  const auto& u=us[i];const auto& r=u.r;
  if(votes[i]!=hlym95::Pass||r.flags||!r.type||!r.id||!r.armyType||!valid(r)||!r.front)continue;
  const bool walking=r.steps!=0;
  unsigned p=walking?r.end:r.province;
  if(!p||p>=P||!hlym99::land(p))continue;
  auto& local=formation.places[p];
  const unsigned proximity=intel.proximity(p,false),coming=intel.proximity(p,true);
  if(!proximity&&!coming)continue;
  auto key=hlym116::id(r.type,r.id);
  auto last=fresh?prior.find({key}):nullptr;
  bool redraw=last&&last->front!=r.front;
  if(walking){
   // A marching unit counts once at its destination. A re-drawn line
   // can inherit the march, never a changed goal, stalled or sea route.
   if(!last||last->end!=p||last->pos==r.province||last->steps<=r.steps||
      !u.land||r.steps>12||p==r.province||local.approaching||
      (local.count&&local.front!=r.front)||local.count>=proximity+coming+1)continue;
   ++formation.touch(p).approaching;++hq119::lastMarch;
  }else{
   // Never promote an orderless soldier. After a redraw retain one
   // verified defender at the same location even under new management.
   if(local.front!=r.front||!local.count||!last||last->steps||last->pos!=p)continue;
   const unsigned ceiling=std::min(std::max(proximity,coming)+1,(local.count*(urgent?1u:2u)+2)/3);
   if(local.held>=ceiling)continue;
   ++local.held;++hq119::lastVotes;
  }
  if(redraw)++hq119::lastInheritance;
  auto& frame=formation.frames[formation.active];
  auto rec=std::lower_bound(frame.r,frame.r+frame.n,hlym116::Record{key});
  if(rec!=frame.r+frame.n&&rec->key==key)rec->selected=true;
  votes[i]=walking?8:7;why[i]=walking?hlym116::Approach:hlym116::Stand;++kept;
 }
 return kept;
}
