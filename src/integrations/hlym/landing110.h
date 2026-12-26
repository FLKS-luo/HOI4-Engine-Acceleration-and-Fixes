#pragma once
#include <intrin.h>
#include "hlym95.h"
// The command may vanish hours before the new front exists. Retain a short,
// bounded memory of the old assignment. Never pin frontless units forever.
namespace landing110 {
using namespace hlym95;
inline bool enabled=false;
inline std::atomic<U> spent{},observed{},blocked{},grace{},expired{},warm{},crisis{};
inline std::atomic_flag busy=ATOMIC_FLAG_INIT;
struct Record {U key,start,last;unsigned order;};
inline Record history[8192]{};
inline std::atomic<U> redraw{},detached{},transfer{},full{},collisions{};
inline bool continuity=false;
struct Guard {
 Guard() noexcept {while(busy.test_and_set(std::memory_order_acquire)){
        while(busy.test(std::memory_order_relaxed))_mm_pause();
    }}
 ~Guard(){busy.clear(std::memory_order_release);}
};
inline void reset() noexcept {Guard lock;std::memset(history,0,sizeof(history));warm=0;crisis=0;}
inline unsigned modeAt(U now) noexcept {
 if(!enabled||!bound||fault)return 0;
 if(auto m=mode(now))return m;
 const U boot=warm.load();
 return boot&&now+1>=boot&&now+1-boot<25?2:0;
}
inline bool decide110(U key,unsigned id,bool front,U tick) noexcept {
 if(!key||!tick)return false;
 const unsigned hash=unsigned(((key^(key>>32))*2654435761u)&8191);
 Record* slot=&history[hash];
 if(continuity){
    slot=nullptr;
    for(unsigned j=0;j<8;++j){
       auto& x=history[(hash+j)&8191];
       if(x.key==key){slot=&x;break;}
       if(!slot&&(!x.key||!recent(x.last,tick,76)))slot=&x;
    }
    if(!slot){++collisions;return false;}
 }
 auto& s=*slot;
 if(front){if(s.key==key){++transfer;s={};}return false;}
 if(id){
    if(continuity&&s.key==key&&s.order!=id&&recent(s.last,tick,49)){s.order=id;++redraw;}
    if(s.key!=key||s.order!=id||!recent(s.last,tick,49))s={key,tick,tick,id};
    s.last=tick;++observed;
    if(!recent(s.start,tick,72)){++expired;return false;}
    return true;
 }
 if(s.key==key&&recent(s.last,tick,continuity?48:36)&&recent(s.start,tick,72)){
    if(s.order){++detached;if(continuity)s.order=0;}
    ++grace;return true;
 }
 return false;
}
inline bool scan(Ptr g,Ptr member,unsigned& id,bool& front) noexcept {
 if(!g)return true;
 int n=field<int>(g,0xa4);
 auto list=field<const Ptr*>(g,0x98);
 if(n<0||n>128||(n&&!list))return false;
 for(int i=0;i<n;++i){
   const auto ord=list[i];if(!ord)continue;
   const unsigned kind=field<unsigned>(ord,0x30);
   if(kind!=3&&kind!=2)continue;

   const auto a=field<const Ptr*>(ord,0x210);
   const unsigned len=field<unsigned>(ord,0x21c);
   if(len>4096||(len&&!a))return false;
   for(unsigned j=0;j<len;++j)if(a[j]==member){
     if(kind==2)front=true;else id=field<unsigned>(ord,0x244);
     break;
   }
 }
 return true;
}
inline unsigned filter(List& list,U now) noexcept {
 if(!enabled||!list.items||list.n<2||list.n>4096||list.n>list.capacity||recent(crisis,now+1,28))return 0;
 uint8_t vote[4096]{};
 unsigned count=0;
 for(int i=0;i<list.n;++i){
   auto u=list.items[i].unit;
   if(!u||field<int>(u,8)||field<unsigned>(u,0x1d8)!=field<unsigned>(u,0x1e0)||
      field<int>(u,0x1b4)||field<uint8_t>(u,0x24c))continue;
   auto g=field<Ptr>(u,0xc0);
   const U key=(U(field<unsigned>(u,0x18))<<32)|field<unsigned>(u,0x1c);
   bool front=false;unsigned id=0;
   if(g&&(!scan(g,u+0xb8,id,front)||!scan(field<Ptr>(g,0x1b8),u+0xb8,id,front)))continue;
   // Once another group has orders, never block a release solely on history.
   bool candidate;
   { Guard lock; candidate=decide110(key,id,front,now+1); }
   if(candidate){
     if(g&&!id&&(orders(g)||orders(field<Ptr>(g,0x1b8))))continue;
     vote[i]=Battle;++count;
   }
 }
 if(count&&count==unsigned(list.n))++full;
 if(!count||count==unsigned(list.n)||modeAt(now)!=2)return 0;
 compact(list,vote);blocked+=count;return count;
}
}