#pragma once
// Optional single-player integration only. Never required by the general accelerator.
#include <iterator>
#include <algorithm>
#include <cstdio>
#include "entry.hpp"
#include "hlym93.h"
#include "hlym95_collect.h"
#include "scout.hpp"
#include "contact191.h"
#include "route184_runtime.h"

namespace player200 {
using A=uintptr_t;using U=uint32_t;using I=int64_t;
using Hit=A(__fastcall*)(A,I,I,unsigned char);
using Pair=A(__fastcall*)(A,A);
using Del=A(__fastcall*)(A,A,unsigned char,unsigned char);
using Collect=A(__fastcall*)(void*,hlym95::List*);
inline Hit hitFn{};inline Pair queueFn{};inline Del deleteFn{};inline Collect poolFn{};
inline std::atomic<bool> ready{},live{};
inline std::atomic<uint64_t> hours{};
inline A base{};
inline U authorization{},granted{},previousDate{};
inline bool eligible(A gs,U id) {
 return id&&route184::eligibleOwner(gs,id)&&hlym92::german(reinterpret_cast<const uint8_t*>(gs),id);
}
inline bool scope(A gs) {
 using hq126::read;
 return gs&&base&&gs==read<A>(base,0x33ee030)&&!(read<unsigned char>(gs,0xc0)&1)&&read<U>(gs,0x104)<=1;
}
inline void leave() noexcept{
 hq126::placement=false;live=false;winter180::running=false;hq126::world=0;
}
inline void reset() noexcept {
 leave();{winter180::Guard guard;authorization=granted=previousDate=0;}
 hlym93::reset();relief191::active=false;continuity194::active=false;
}
inline void enter(void* state) noexcept {
 leave();
 if(!ready)return;
 A gs=A(state);
 if(!scope(gs))return;
 U date=hq126::read<U>(gs,0x468);if(!date)return;
 if(previousDate&&date-previousDate!=1)reset();
 previousDate=date;
 const auto now=++hours;
 hq126::tick=now+1;hq126::world=gs;
 const U gen=U(hlym93::generation.load());
 winter180::begin(gs,gen,eligible);
 U ger=winter180::ger;
 if(!winter180::running){winter180::Guard guard;authorization=0;hlym95::lease=0;}
 live=true;
 bool active=winter180::running&&hlym95::mode(now)==2&&!route184::report.fault;
 if(active){
   auto game=static_cast<geo120::Ptr>(state);
   geo120::acquire(game);
   active=geo120::result==1;
   if(active)hlym98::scout::update(game,now);
 }
 continuity194::begin(static_cast<geo120::Ptr>(state),gen,date,active);
 relief191::begin(state,gen,date,ger,active);
 hq126::placement=active;
}
inline bool authorized(){
 winter180::Guard guard;
 using namespace winter180;
 return live&&running&&active()&&authorization==(tier==5?2u:1u)&&now-granted<=24;
}
inline bool respond(const char* name,int n,I query,const I* f,bool temporary) noexcept {
 if(!ready||!live||!f||!name||hlym95::fault||route184::report.fault)return false;
 {winter180::Guard guard;if(winter180::stats.errors)return false;}
 auto now=hours.load();auto gs=hq126::world.load();
 if(!scope(gs))return false;
 if(query==9201*hlym92::scale){
    engine_accelerator::hlym::Session session;
    session.begin(gs,true,ready&&live);
    return session.respond(gs,{name,9},f,n,query);
 }
 if(temporary||!winter180::running||!eligible(gs,winter180::ger))return false;
 if(hlym92::packet(name,9,n,query))return hlym92::answer(f,query,now);
 if(!hlym93::packet(name,9,n,query))return false;
 if(query==9353*hlym92::scale){
   constexpr auto s=hlym92::scale;
   const auto country=hq119::country(f[1]);
   if(!country)return false;
   if(f[0]==-183*s){
     const int sid=hlym93::sidOf(f[2]);
     return sid>0&&winter180::campaign(183,unsigned(sid),country==hq119::code("GER")?0:country);
   }
   if(country!=hq119::code("GER"))return false;
   if(f[0]==-181*s)return f[2]>=0&&f[2]<=2*s&&f[2]%s==0&&winter180::campaign(181,U(f[2]/s),0);
   if(f[0]==-182*s){
     const int sid=hlym93::sidOf(f[2]);
     return sid>0&&winter180::campaign(182,unsigned(sid),0);
   }
   if(f[0]==-126*s||f[0]==-135*s){
     if(f[2]<0||f[2]>2*s||f[2]%s)return false;
     winter180::Guard guard;
     if(f[0]==-135*s&&(f[2]==s||(!f[2]&&authorization==1)))return false;
     authorization=U(f[2]/s);granted=winter180::now;
     return false; // No claim for unrelated national protections.
   }
   if(f[0]!=-180*s)return false;
 }
 return hlym93::answer(f,query,now);
}
inline void path(const uint8_t* gs,U tag,int from,int to){
 if(!hq126::placement||!hlym92::german(gs,tag))return;
 const auto& atlas=geo120::get();
 if(U(from)<atlas.n&&U(to)<atlas.n)hlym93::path(atlas.state[from],atlas.state[to],hours.load());
}
inline A __fastcall pool(void* ctx,hlym95::List* list){
 bool fresh=list&&list->n==0;
 auto result=poolFn(ctx,list);
 if(!fresh||!list->n||!hq126::placement)return result;
 __try{
   auto& map=geo120::get();
   if(!hlym95::examine(*list,reinterpret_cast<const uint8_t*>(hq126::world.load()),hours.load(),2,map.state,std::size(map.state)))++hlym95::errors;
 }__except(EXCEPTION_EXECUTE_HANDLER){hlym95::fault=true;}
 return result;
}
extern "C" {
 void HQ126Damage();void HQ126Units();
 void* hq126_original[3]{};
 void* hq126_skip[3]{};
 bool HQ126Decide(U kind,A a,A b,A c) noexcept{
   if(!authorized())return false;
   __try{
     using hq126::read;auto gs=hq126::world.load();
     if(!scope(gs)||!eligible(gs,winter180::ger))return false;
     if(kind==0)return I(b)>=0&&I(c)>=0&&(b||c)&&winter180::army(a)&&!read<U>(a,0x1dc)&&winter180::individual182(a,false);
     if((kind!=6&&kind!=7)||!c||a==b||U(a)!=winter180::ger||!hq126::resolve(gs,U(b)).ptr)return false;
     auto home=hq126::resolve(gs,U(a)).ptr;
     return home&&read<A>(home,0x290)&&winter180::transfer182(U(a),read<U>(home,0x29c),kind==7);
   }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
 }
}
__declspec(noinline) inline A __fastcall hit(A u,I hp,I org,unsigned char air){
 U pc=U(A(_ReturnAddress())-base);
 if(!live||(pc!=0x1342123&&pc!=0x134a66b))return hitFn(u,hp,org,air);
 winter180::damage(u,hp,org,false);
 A out=hitFn(u,hp,org,air);
 winter180::damage(u,hp,org,true);return out;
}
inline A __fastcall enqueue(A gs,A u){
 if(live&&gs==hq126::world&&winter180::running)winter180::removal(u,false);
 return queueFn(gs,u);
}
__declspec(noinline) inline A __fastcall erase(A gs,A u,unsigned char refund,unsigned char direct){
 if(live&&gs==hq126::world&&winter180::running){
    if(winter180::deleteSite182(U(A(_ReturnAddress())-base),refund,direct)&&authorized()&&winter180::army(u)&&
       !hq126::read<U>(u,0x1dc)&&winter180::individual182(u,true))return 0;
    winter180::removal(u,true);
 }
 return deleteFn(gs,u,refund,direct);
}
template<class Hook>inline bool install(A image,Hook hook){
 auto p=(const unsigned char*)image;
 using hq126::read;auto pe=hq126::read<U>(image,0x3c);
 if(hq126::read<U>(image,pe+8)!=0x6b201de4u||hq126::read<U>(image,pe+0x50)!=0x38b5000u)return false;
 if(!hlym95::compatible(p+hlym95::collectRva)||!winter180::compatible(image)||!(
#include "winter182_contract.inc"
 )||!(
#include "route184_contract.inc"
 )||!(
#include "hq166c_contract.inc"
 ))return false;
 base=image;
 auto match=[&](U at,const char* bytes,size_t size){return !std::memcmp(p+at,bytes,size);};
 unsigned mask=0;
#include "guards.inc"
 if(mask!=5)return false;
 if(!hook("WinterDamage",0xcf0090,6,(void*)hit,(void**)&hitFn)||
    !hook("WinterQueued",0x1edd50,7,(void*)enqueue,(void**)&queueFn)||
    !hook("WinterDelete",0x1ecf80,5,(void*)erase,(void**)&deleteFn))return false;
 winter180::install(image,hook);
 if(!winter180::installed||!winter180::sites182)return false;
 route184::install(image,hook);
 if(!route184::report.installed||!hook("Optional_LandPool",hlym95::collectRva,5,(void*)pool,(void**)&poolFn))return false;
 hlym98::countriesOffset=0x310;
 hlym99::enabled=true;
 hlym95::bound=hlym92::requested=hlym93::enabled=true;
 hlym100::continuity=hlym100::enabled=hlym100::joint=hlym100::handoff=true;
 ready=true;return true;
}
}
