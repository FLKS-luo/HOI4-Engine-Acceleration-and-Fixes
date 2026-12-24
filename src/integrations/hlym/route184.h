#pragma once
#include <atomic>
#include <cstdint>
#include <windows.h>
namespace route184 {
using U=uint32_t;using A=uintptr_t;
struct Report {
 std::atomic<U> installed{},calls{},eligible{},alternating{},empty{},changed{},pending{},shortPath{},retained{},failed{},fault{},busy{};
};
inline Report report;
struct Order {
 A unit,group; U epoch,time,owner,source,dest,control; bool residual;
};
struct History { Order last{};U priorB{},priorControl{},held{},heldEpoch{}; };
enum class Verdict { Pass, Empty, Changed, Pending, Short, Keep, Repeat };
// Only residual placement can defer. BB uses a separate bounded one-shot window.
// A hold consumes both samples. No sliding timer, fabricated route or saved addresses.
inline Verdict step(History& v,const Order& o,U steps,U goal,U pending){
 const Order& p=v.last;
 const bool stable=p.unit==o.unit&&p.group==o.group&&p.owner==o.owner&&p.epoch==o.epoch&&
    p.source==o.source&&o.time>p.time;
 const bool next=stable&&o.time-p.time==1;
 // A collision can only suppress an optimization. Do not slide the hold on retries.
 if(o.residual&&stable&&p.residual&&o.time-p.time<=6&&p.dest!=o.dest&&
    p.control==o.control&&o.control&&steps>=8&&!pending&&goal==p.dest&&
    (v.heldEpoch!=o.epoch||!v.held||(o.time>v.held&&o.time-v.held>=24))){
  v={};v.held=o.time;v.heldEpoch=o.epoch;
  return Verdict::Repeat;
 }
 if(o.residual&&next&&!p.residual&&v.priorB==o.dest&&p.dest!=o.dest&&
    v.priorControl==o.control&&o.control&&p.control==o.control){
  const U old=p.dest;
  v.last={};v.priorControl=v.priorB=0;
  if(!steps)return Verdict::Empty;
  if(steps<8)return Verdict::Short;
  if(pending)return Verdict::Pending;
  if(goal!=old)return Verdict::Changed;
  return Verdict::Keep;
 }
 const bool arm=next&&p.residual&&!o.residual&&p.dest!=o.dest;
 v.priorB=arm?p.dest:0;v.priorControl=arm?p.control:0;v.last=o;
 return Verdict::Pass;
}
inline History table[65536]{};
inline SRWLOCK stripes[256]{};
inline Verdict remember(const Order& o,U steps,U goal,U pending){
 const U idx=U(((o.unit^(o.unit>>32))*11400714819323198485ull)>>48);
 auto lock=&stripes[idx&255];
 if(!TryAcquireSRWLockExclusive(lock)){++report.busy;return Verdict::Pass;}
 auto result=step(table[idx],o,steps,goal,pending);
 ReleaseSRWLockExclusive(lock);return result;
}
}
