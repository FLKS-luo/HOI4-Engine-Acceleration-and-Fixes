// A native acceptance is a short reservation, not a fabricated success.
// A stale, diverted, oversized or unsafe task can never own a new placement.
namespace priority198 {
struct Ticket {A unit{},group{};U epoch{},owner{},stamp{},source{},dst{},via{},hops{},front{},pending{},last{},length{};};
inline Ticket reserved[512][4]{};
inline SRWLOCK lock=SRWLOCK_INIT;
inline U index(A id){return (U(id)*2654435761u+U(id>>32)*2246822519u)&511;}
inline void issue(A unit,A group,U epoch,U who,U d,U source,U goal,U hops,U front){
 if(!unit||!group||!goal||!hops||hops>2)return;
 AcquireSRWLockExclusive(&lock);
 auto& bucket=reserved[index(unit)];
 Ticket* pick=&bucket[0];
 for(auto& t:bucket){
    if(t.unit==unit){pick=&t;break;}
    if(!t.unit||t.epoch!=epoch||t.stamp>d||t.stamp<pick->stamp)pick=&t;
 }
 *pick={unit,group,epoch,who,d,source,goal,0,hops,front,0,d,0};
 ReleaseSRWLockExclusive(&lock);
}
inline Ticket readTicket(const Order& o){
 Ticket t{};
 if(!TryAcquireSRWLockShared(&lock))return t;
 for(const auto& x:reserved[index(o.unit)])if(x.unit==o.unit){t=x;break;}
 ReleaseSRWLockShared(&lock);
 if(t.unit!=o.unit||t.epoch!=o.epoch||t.owner!=o.owner||o.time<t.stamp||o.time-t.stamp>=12)return {};
 return t;
}
inline bool update(Ticket old,U d,U steps,bool cancel){
 AcquireSRWLockExclusive(&lock);
 Ticket* found=nullptr;
 for(auto& x:reserved[index(old.unit)])if(x.unit==old.unit){found=&x;break;}
 if(!found){ReleaseSRWLockExclusive(&lock);return false;}
 auto& t=*found;
 bool ok=t.unit==old.unit&&t.stamp==old.stamp&&t.epoch==old.epoch&&t.dst==old.dst&&t.owner==old.owner;
 if(ok){
   if(cancel)t={};
   else if(!steps&&t.pending)ok=false;
   else{
      if(!steps)t.pending=1;
      if(steps)t.pending=0;
      if(steps&&(!t.length||steps<t.length)){t.length=steps;t.last=d;}
   }
 }
 ReleaseSRWLockExclusive(&lock);
 return ok;
}
inline A choose(A ctx,A gs,A u,A g,A pos,A target,const Order& o,U steps,U goal,U entries,Evidence& out){
 using hq126::read;
 if(!relief191::active.load())return 0;
 auto t=readTicket(o);if(!t.unit||t.dst==o.dest)return 0;
 if(t.dst>=relief191::N||!TryAcquireSRWLockShared(&relief191::gate))return 0;
 auto w=relief191::watch[t.dst];auto& board=relief191::published;
 bool live=board.epoch==o.epoch&&board.owner==o.owner&&o.time>=board.date&&o.time-board.date<=1&&
   w.unit==t.unit&&w.local&&w.epoch==o.epoch&&w.date==t.stamp;
 ReleaseSRWLockShared(&relief191::gate);
 if(!live||o.time<t.last)return 0;
 auto release=[&](U)->A{
    update(t,o.time,0,true);
    return 0;
 };
 const auto n=geo120::get().n;
 if(o.source>=n||o.dest>=n||t.dst>=n||o.source==t.dst||entries>1||read<A>(u,0x2f8))return release(1);
 if(steps&&(goal!=t.dst||steps>t.hops+1||steps>3||o.time-t.last>=8))return release(2);
 U front=0;
 if(!continuity194::line(reinterpret_cast<geo120::Ptr>(g),reinterpret_cast<geo120::Ptr>(u),front))return release(3);
 const bool changed=t.group!=o.group||front!=t.front;
 if(changed&&(!front||!t.front||(!steps&&(!t.length||o.time-t.last>2||entries))))return release(4);
 if(!steps&&(t.pending||(!changed&&(o.time!=t.stamp||o.source!=t.source))))return release(5);
 Map194 m;Map194::Risk gap{},next{},src{};
 if(!m.open(gs,o.owner,n)||A(m.provinces[o.source])!=pos||A(m.provinces[o.dest])!=target||
    !m.assess(o.source,o.owner,src)||!m.assess(t.dst,o.owner,gap)||!m.assess(o.dest,o.control,next)||
    m.hostile(o.control)!=0)return release(6);
 if(!gap.enemy||gap.staff||!src.staff||(src.border&&src.exits<=1)||
    (next.border&&(!next.staff||next.enemy>=next.staff)))return release(7);
 A keep=A(m.provinces[t.dst]);
 if(steps){
    if(!hasRoute(ctx,u)||destination(u)!=keep)return release(8);
    const auto path=read<A>(u,0x200);
    for(U i=0;i<steps;++i){
       const U q=read<U>(path,4*i);
       if(!q||q>=n||!m.provinces[q]||geo120::field<U>(m.provinces[q],0x188)!=o.owner)return release(9);
    }
 }else if(!connected194(m,o.source,t.dst,o.owner,t.hops))return release(10);
 if(!update(t,o.time,steps,false))return 0;
 out.priority=changed?(steps?3u:4u):(steps?2u:1u);out.old=t.dst;out.steps=steps;out.entries=entries;
 return keep;
}
}
