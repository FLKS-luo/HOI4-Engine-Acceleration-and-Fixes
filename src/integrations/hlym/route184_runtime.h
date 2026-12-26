#pragma once
#include "route184.h"
#include "relief191.h"
#include <intrin.h>
#include "geo120.h"
#include "continuity194.h"
// Postern player runtime. Called from the AI's two placement branches only.
namespace route184 {
using Move=bool(__fastcall*)(A,A,A);
using Destination=A(__fastcall*)(A);
inline Move original{};
inline Destination destination{};
using HasRoute=bool(__fastcall*)(A,A);
inline HasRoute hasRoute{};
inline A image{};
inline bool eligibleOwner(A gs,U who){
 using hq126::read;
 auto c=hq126::resolve(gs,who);
 return c.ptr&&hq126::valid(c.index,read<U>(gs,0x37c))&&hq126::valid(c.index,read<U>(gs,0x394))&&
  read<A>(gs,0x370)&&read<A>(gs,0x388)&&read<unsigned char>(read<A>(gs,0x370),c.index)==1&&
  !read<unsigned char>(read<A>(gs,0x388),c.index);
}
struct Evidence { Order order{}; U old{},steps{},tag{},repeat{},entries{},relief{},hops{}; A redirect{};
 U policy{},rebuilt{},distance{},rival{},border{},threat{},staff{},other{},cover{},inbound{};continuity194::waves::Sample wave{};U priority{},front198{};
};
inline bool stillMoving(A,const Evidence&)noexcept;
#include "decide194.inc"
#include "main195.inc"
// Called under inspect's SEH, without holding the snapshot lock.
inline A localTarget(A gs,A pos,A u,const Order& o,U& hops,bool proactive=false,U expected=0){
 using hq126::read;
 const auto r=relief191::nearby(o.epoch,o.time,o.owner,o.source,o.dest);
 if(!r.goal||(expected&&expected!=r.goal)||o.source>=r.n||r.goal>=r.n||r.via>=r.n||read<U>(gs,0x2bc)!=r.n)return 0;
 const auto& geo=geo120::get();
 if(&geo!=&geo120::world||geo.n!=r.n)return 0;
 // Never replace an already local order.
 if(!proactive)for(U j=geo.offsets[o.source];j<geo.offsets[o.source+1];++j){
    U q=geo.neighbors[j];if(q==o.dest)return 0;
    for(U k=geo.offsets[q];k<geo.offsets[q+1];++k)if(geo.neighbors[k]==o.dest)return 0;
 }
 using Fn=const A* const*(__fastcall*)(void*);
 auto vt=read<const Fn*>(gs+8);
 if(!vt||!vt[2])return 0;
 auto pp=vt[2](reinterpret_cast<void*>(gs+8));
 if(!pp||!*pp||(*pp)[o.source]!=pos)return 0;
 A to=(*pp)[r.goal];
 if(!to||read<U>(to,0xa4)!=r.goal||read<U>(to,0x188)!=o.owner||read<U>(to,0x11c))return 0;
 if(r.via && (!(*pp)[r.via]||read<U>((*pp)[r.via],0x188)!=o.owner))return 0;
 const U n=read<U>(pos,0x11c);const A list=read<A>(pos,0x110);
 if(!list||n<=r.keep||n>8192)return 0;
 if(!r.keep){
    if(!proactive||geo.offsets[o.source]==geo.offsets[o.source+1])return 0;
    U front=0;
    if(!continuity194::line(reinterpret_cast<geo120::Ptr>(read<A>(u,0xc0)),
        reinterpret_cast<geo120::Ptr>(u),front)||!front)return 0;
    for(U j=geo.offsets[o.source];j<geo.offsets[o.source+1];++j){
       A p=(*pp)[geo.neighbors[j]];
       if(!p||read<U>(p,0x188)!=o.owner)return 0;
    }
    Map194 world;Map194::Risk gap{};
    if(!world.open(gs,o.owner,r.n)||!world.assess(r.goal,o.owner,gap)||!gap.enemy||gap.staff)return 0;
 }
 U left=0;bool present=false;
 for(U j=0;j<n;j++){
    A v=read<A>(list,8*j);
    if(v==u){present=true;continue;}
    if(v && read<A>(v)==image+0x29e33c8 && !read<U>(v,8) && read<A>(v,0x1f0)==pos &&
       read<U>(v,0x1d8)==o.owner && read<U>(v,0x1e0)==o.owner &&
       !read<U>(v,0x20c)&&!read<U>(v,0x2ec)&&!read<A>(v,0x2f8)&&!read<U>(v,0x248)&&
       !read<U>(v,0x2b8)&&read<int>(v,0x1b4)<=0&&!read<unsigned char>(v,0x24c)&&read<int64_t>(v,0x420)>0&&
       read<int64_t>(v,0x428)>0)++left;
 }
 if(!present||left<r.keep||!relief191::claim(o.epoch,o.time,o.source,r.goal))return 0;
 hops=r.distance;return to;
}
#include "priority198.inc"
#include "respond193.inc"
inline A inspect(A ctx,A u,A target,A pc,Evidence* out=nullptr)noexcept{
 using hq126::read;
 if((pc!=0x1570851&&pc!=0x15728d8)||!ctx||!u||!target||report.fault||!report.installed)return 0;
 ++report.calls;
 __try{
  A gs=hq126::world.load();
  if(!gs||gs!=read<A>(image,0x33ee030)||(read<unsigned char>(gs,0xc0)&1)||read<U>(gs,0x104)>1)return 0;
  if(read<A>(u)!=image+0x29e33c8||read<U>(u,8)||read<U>(u,0x248)||read<U>(u,0x2b8)||
     read<int>(u,0x1b4)>0||read<unsigned char>(u,0x24c)||read<int64_t>(u,0x420)<=0||
     read<int64_t>(u,0x428)<=0||read<A>(u,0x32c))return 0;
  const A g=read<A>(u,0xc0),pos=read<A>(u,0x1f0);
  const U who=read<U>(u,0x1d8);
  if(!g||!pos||!who||read<U>(u,0x1e0)!=who||read<U>(u,0x1dc)||read<U>(g,0x3c)!=who||
     !eligibleOwner(gs,who))return 0;
  const Order o{read<A>(u,24),read<A>(g,8),U(hlym93::generation.load()),read<U>(gs,0x468),
   who,read<U>(pos,0xa4),read<U>(target,0xa4),read<U>(target,0x188),pc==0x15728d8};
  if(!o.unit||!o.group||!o.source||!o.dest||!o.control||o.source==o.dest||!o.time)return 0;
  const U limit=read<U>(gs,0x2bc);
  if(o.source>=limit||o.dest>=limit||limit>geo120::cap)return 0;
  if(out)out->order=o;
  ++report.eligible;
  const U steps=read<U>(u,0x20c);
  if(steps>8192||steps>read<U>(u,0x208))return 0;
  // Postern: count includes entry zero. Only indices >=1 may override the path endpoint.
  const U entries=read<U>(u,0x2ec);
  const bool extra=entries>1;
  U goal=0;
  if(steps&&!extra){
   const A data=read<A>(u,0x200);
   if(!data)return 0;
   goal=read<U>(data,(steps-1)*4);
   if(!goal||goal>=limit||goal==o.source)return 0;
  }
  if(out)if(A chosen=priority198::choose(ctx,gs,u,g,pos,target,o,steps,goal,entries,*out)){
     Order actual=o;actual.dest=out->old;remember(actual,steps,out->old,false);return chosen;
  }
  if(out&&!o.residual&&goal&&goal!=o.dest&&steps>=12&&!extra&&continuity194::active.load()&&
     hq114::rk183::registered(routes178::name(reinterpret_cast<const uint8_t*>(gs),who))){
    const A chosen=decide195(ctx,gs,u,g,pos,target,o,steps,goal,entries,*out);
    if(chosen){
        Order actual=o;actual.dest=goal;remember(actual,steps,goal,false);
        return chosen;
    }
  }
  if(out && o.residual && steps<=3 && !extra && continuity194::active.load()){
    const A chosen=compare194(ctx,gs,u,g,pos,target,o,steps,goal,entries,*out);
    if(chosen){
        Order actual=o;actual.dest=out->old;remember(actual,steps,goal,extra);
        return chosen;
    }
  }
  if(out && o.residual && !steps && !entries && o.control==who && read<U>(pos,0x188)==who &&
     !read<A>(u,0x2f8) && read<U>(target,0x11c)>0 && read<U>(target,0x11c)<=8192){
    if(A nearPos=localTarget(gs,pos,u,o,out->hops)){
        out->order=o;out->old=read<U>(nearPos,0xa4);out->redirect=nearPos;
        continuity194::line(reinterpret_cast<geo120::Ptr>(g),reinterpret_cast<geo120::Ptr>(u),out->front198);
        Order actual=o;actual.dest=out->old;remember(actual,0,0,false);
        return 0;
    }
  }
  const auto v=remember(o,steps,goal,extra);
  // Main allocation and emergency orders are never changed. A fresh
  // exposed destination can release a long-route hold. Only a verified
  // sole short reinforcement may finish instead of a rear duplication.
  const bool held=v==Verdict::Repeat || v==Verdict::Keep;
  const bool local=o.residual && o.control==who && goal && goal!=o.dest && !extra;
  const auto hint=local && (held || (v==Verdict::Pass && steps<=6)) ?
      relief191::advise(o.epoch,o.time,who,o.source,goal,o.dest,o.unit,steps) : relief191::Normal;
  if(held && hint==relief191::Admit && !read<U>(target,0x11c)){
    ++relief191::released;return 0;
  }
  if(held){
    const bool urgent=urgent194(gs,o,target);
    if(urgent){++continuity194::longReleased;return 0;}
  }
  const bool finish=(steps>3||!continuity194::active.load()) && hint==relief191::Finish && v==Verdict::Pass && entries==1 &&
      read<U>(target,0x11c)>0 && read<U>(target,0x11c)<=8192 &&
      read<U>(pos,0x188)==who && !read<A>(u,0x2f8);
  if(v==Verdict::Pass && !finish)return 0;
  ++report.alternating;
  switch(v){
   case Verdict::Pass:
   case Verdict::Repeat:
   case Verdict::Keep:{
    // Only resolve the live destination for a candidate. Never retain its pointer.
    // Same predicate as the engine's own target comparison. Never infer
    // a valid move just from the existence of an entry or from path length.
    if(extra||(entries==1&&(!read<A>(u,0x2e0)||!read<U>(u,0x2e8)))||!hasRoute(ctx,u)){
     ++report.changed;return 0;
    }
    A old=destination(u);
    if(!old||read<U>(old,0xa4)!=goal||read<U>(old,0x188)!=o.control){++report.changed;return 0;}
    if(finish && (read<U>(old,0x11c)||!relief191::reserve(o.epoch,o.time,goal))){
        ++relief191::denied;++report.changed;return 0;
    }
    if(out)*out={o,goal,steps,routes178::name(reinterpret_cast<const uint8_t*>(gs),who),U(v==Verdict::Repeat),entries,U(finish)};
    return old;
   }
   case Verdict::Empty:++report.empty;break;
   case Verdict::Short:++report.shortPath;break;
   case Verdict::Pending:++report.pending;break;
   default:++report.changed;break;
  }
 }__except(EXCEPTION_EXECUTE_HANDLER){++report.fault;}
 return 0;
}
inline bool stillMoving(A u,const Evidence& e)noexcept{
 using hq126::read;
 __try{
  if(read<A>(u,24)!=e.order.unit||read<U>(u,0x2ec)!=e.entries||
     read<U>(u,0x20c)!=e.steps||read<U>(u,0x208)<e.steps)return false;
  const A path=read<A>(u,0x200);
  return path&&read<U>(path,4*(e.steps-1))==e.old;
 }__except(EXCEPTION_EXECUTE_HANDLER){++report.fault;return false;}
}
__declspec(noinline)inline bool __fastcall move(A ctx,A u,A target){
 if(!hq126::placement.load(std::memory_order_acquire))return original(ctx,u,target);
 Evidence sample{};
 const A pc=A(_ReturnAddress())-image;
 const A old=inspect(ctx,u,target,pc,&sample);
 // The original compares its own current destination and owns the result/backoff.
 const bool ok=original(ctx,u,old?old:(sample.redirect?sample.redirect:target));
 if(sample.redirect){
    const auto& o=sample.order;
    if(ok){relief191::follow(o.epoch,o.time,sample.old,o.unit,true);
      priority198::issue(o.unit,o.group,o.epoch,o.owner,o.time,o.source,sample.old,sample.hops,sample.front198);}
 }
 if(sample.priority){
    const auto& o=sample.order;
    if(!ok){
      auto t=priority198::readTicket(o);
      if(t.unit&&t.dst==sample.old)priority198::update(t,o.time,0,true);
    }
 }
 else if(sample.wave.mode)done195(u,sample,ok);
 else if(sample.policy)done194(u,sample,ok);
 else if(old){
  const bool held=ok&&stillMoving(u,sample);
  if(held)++report.retained;else ++report.failed;
  if(held&&sample.relief){
    ++relief191::saved;
    relief191::follow(sample.order.epoch,sample.order.time,sample.old,sample.order.unit);
  }
 }
 if(!sample.redirect && relief191::pending.load() && sample.order.owner)
    respond193(ctx,u,pc,old?sample.old:sample.order.dest);
 return ok;
}
template<class Hook>inline void install(A host,Hook hook){
 const auto p=(const unsigned char*)host;
 if(!(
#include "route184_contract.inc"
 ))return;
 image=host;hasRoute=HasRoute(host+0x1577380);destination=Destination(host+0xc56670);
 report.installed=hook("HQ184_ResidualPlacement",0x156c3a0,6,(void*)move,(void**)&original)?1u:0u;
}
}
