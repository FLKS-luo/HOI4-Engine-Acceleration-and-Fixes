// Within continuity194. Pre-hour scan, synchronized by the same publication gate.
// Distinguish simultaneous front memberships from loss/replacement of a line.
namespace waves {
struct Lines {
 U a{},b{},attack{},other{};
 void add(U type,U key){
    if(!key){other|=8;return;}
    if(type==1){if(attack&&attack!=key)other|=8;else attack=key;}
    else if(type!=2)other|=type==5?1:type==3?2:4;
    else if(!has(key)){
       if(!a)a=key;
       else if(b)other|=8;
       else if(key<a){b=a;a=key;}else b=key;
    }
 }
 bool operator==(const Lines&)const=default;
 bool has(U x)const noexcept{return x&&(x==a||x==b);}
 bool scan(Ptr g,Ptr member)noexcept{
    if(!g)return true;
    auto list=field<const Ptr*>(g,0x98);U n=field<U>(g,0xa4);
    if(n>128||(n&&!list))return false;
    for(U j=0;j<n;++j){
        Ptr task=list[j];if(!task)continue;
        U m=field<U>(task,0x21c);auto units=field<const Ptr*>(task,0x210);
        if(m>4096||(m&&!units))return false;
        for(U i=0;i<m;++i)if(units[i]==member){
            U type=field<U>(task,0x30),key=field<U>(task,0x244);
            add(type,key);if(other)return false;
            break;
        }
    }
    return true;
 }
 bool get(Ptr g,Ptr u)noexcept{
    return g&&scan(g,u+0xb8)&&scan(field<Ptr>(g,0x1b8),u+0xb8);
 }
};
#include "index196.inc"
struct Unit {
 A previousGroup{},parent{},previousParent{};
 U rebound{},prior{},priorGoal{},detach{},joined{},retained{};
 A id{},group{};
 Lines line{};
 U owner{},stamp{},goal{},steps{},before{},swap{},redraw{},hold{},heldGoal{},heldSteps{},requested{};
};
struct Demand {U owner{},goal{},count{},nearest{},disputed{},second{},third{};
 A best[3]{};
 void push(A id,U steps){
   ++count;U* slot[]={&nearest,&second,&third};
   for(int i=0;i<3;++i)if(!*slot[i]||steps<*slot[i]){
      auto a=best[i];auto b=*slot[i];best[i]=id;*slot[i]=steps;id=a;steps=b;if(!id)break;
   }
 }
 void leave(A id){
   ++disputed;
   if(best[0]==id){best[0]=best[1];nearest=second;best[1]=best[2];second=third;best[2]=0;third=0;}
   else if(best[1]==id){best[1]=best[2];second=third;best[2]=0;third=0;}
   else if(best[2]==id){best[2]=0;third=0;}
 }
 U available()const{return disputed<count?count-disputed:0;}};
struct Batch {A group{};U owner{},dest{},hour{},count{};};
inline Unit records[16384]{};
inline Demand destinations[4096]{};
inline Batch batches[1024]{};
// census validates country indices against the 8192-slot limit.
inline bool incomplete[8192]{};
inline U seen{},dual{},changes{},lost{},newLine{},full{},holes{};
inline std::atomic<U> calls{},matched{},capacity{},unsafe{},granted{},rejected{},repeats{};
inline std::atomic<unsigned long long> work{};
inline U tagOf(Ptr gs,U tag)noexcept{
 if(tag>=field<U>(gs,0x364))return 0;
 auto names=field<Ptr>(gs,0x358);if(!names)return 0;
 auto p=names+32*tag;
 if(field<A>(p,16)!=3||field<A>(p,24)!=15)return 0;
 U code=field<U>(p,0)&0xffffff;
 return hq114::rk183::registered(code)?code:0;
}
inline Unit* find(A id,U owner,bool create)noexcept{
 U h=U(id>>32)*2654435761u+U(id)*2246822519u+owner*31;
 Unit* slot=nullptr;
 for(U j=0;j<16;++j){
    auto& x=records[(h+j)&16383];
    if(x.id==id&&x.owner==owner)return &x;
    if(!slot&&(!x.id||date-x.stamp>25))slot=&x;
    if(!x.id)break;
 }
 if(create&&slot)*slot={};
 return create?slot:nullptr;
}
inline Demand* demand(U owner,U goal,bool create)noexcept{
 U h=owner*2654435761u+goal*2246822519u;
 for(U j=0;j<16;++j){
    auto& x=destinations[(h+j)&4095];
    if(x.owner==owner&&x.goal==goal)return &x;
    if(!x.owner){if(!create)return nullptr;x={owner,goal};return &x;}
 }
 return nullptr;
}
inline void start(bool reset)noexcept{
 clear196();
 std::memset(incomplete,0,sizeof incomplete);
 while(nl196)edges196[links196[--nl196]]={};
 walk196=look196=area196=landing196=mixed196=missing196=empty196=present196=gone196=unknown196=0;
 totals196=cross196=survive196=0;
 if(reset)std::memset(records,0,sizeof records);
 std::memset(destinations,0,sizeof destinations);
 std::memset(batches,0,sizeof batches);
 seen=dual=changes=lost=newLine=full=holes=0;
}
inline void observe(Ptr u,U owner,A id,U goal,U steps)noexcept{
 if(!owner||owner>=8192||incomplete[owner])return;
 auto g=field<Ptr>(u,0xc0);
 if(!g||field<U>(g,0x3c)!=owner||field<U>(u,0x1dc)){++missing196;return;}
 A group=field<A>(g,8);Lines line{};
 if(!group||!read196(g,u+0xb8,line)||!read196(field<Ptr>(g,0x1b8),u+0xb8,line)){incomplete[owner]=true;++holes;return;}
 auto upper=field<Ptr>(g,0x1b8);
 A parent=upper?field<A>(upper,8):0;
 auto slot=find(id,owner,true);if(!slot){incomplete[owner]=true;++full;return;}
 auto& x=*slot;
 if(!x.id||date-x.stamp!=1){
    U cooldown=x.hold;x={};x.hold=cooldown;
 }
 if(line.other||x.line.other){
    U cooldown=x.hold;x={};x.hold=cooldown;
    if(line.other){
       if(line.a||line.attack||(line.other!=1&&line.other!=2))++mixed196;
       else if(line.other==1)++area196;else ++landing196;
       x.id=id;x.owner=owner;x.group=group;x.parent=parent;x.stamp=date;x.line=line;x.goal=goal;return;
    }
 }
 if(line.a){
    if(auto n=edge196(owner,0,line.a,true))++n->count;else {incomplete[owner]=true;++full;}
 }
 if(x.id&&date-x.stamp==1){
   if(x.line.a&&x.line.a!=line.a){
      x.prior=x.line.a;x.priorGoal=x.goal;x.previousGroup=x.group;x.previousParent=x.parent;x.detach=date;x.joined=x.rebound=0;
      const U visible=visible196(g,x.prior)?1u:(group!=x.group||parent!=x.parent)?2u:0u;
      if(visible==2)++unknown196;else if(visible)++present196;else ++gone196;
   }
   if(line.a&&line.a!=x.line.a&&x.prior&&date-x.detach<=6){
      x.joined=date;x.retained=goal&&goal==x.priorGoal;
   }
   if(line.a&&x.joined&&date-x.joined<=6&&x.prior){
      if(!x.retained&&date>x.joined&&!x.goal&&goal&&!x.rebound)x.rebound=goal;
      if(auto e=edge196(owner,x.prior,line.a,true)){
         ++e->count;e->live+=x.retained;e->regroup+=group!=x.previousGroup;
      }else {incomplete[owner]=true;++full;}
   }
 }
 if(x.id&&(x.line!=line||x.group!=group)){
    ++changes;
    if(x.line.a&&!line.a)++lost;
    if(!x.line.a&&line.a)++newLine;
    if(x.line.a!=line.a||x.line.b!=line.b||x.group!=group)x.redraw=date;
 }
 if(x.hold&&date>x.hold&&date-x.hold<=12&&x.heldGoal){
    if(goal!=x.heldGoal||steps<x.heldSteps||date-x.hold==12){
        x.heldGoal=0;
    }
 }
 if(x.goal!=goal){
    x.before=x.goal;x.swap=date;
 }
 x.id=id;x.group=group;x.parent=parent;x.line=line;x.owner=owner;x.stamp=date;x.goal=goal;x.steps=steps;
 ++seen;dual+=line.b!=0;
 if(!goal||!line.a||field<int>(u,0x1b4)>0||field<U>(u,0x248)||field<A>(u,0x32c)||
    field<int64_t>(u,0x420)<=0||field<int64_t>(u,0x428)<=0)return;
 if(auto d=demand(owner,goal,true)){
    d->push(id,steps);
 }else {incomplete[owner]=true;++full;}
}
struct Sample {Unit unit{};Demand old{},want{};U handover{},staff{},overlap{},population{},wave{},shared{},floor{},mode{},code{};};
inline Sample request(U e,U d,U owner,A unit,A group,U goal,U want)noexcept{
 Sample r{};
 if(!active.load()||!TryAcquireSRWLockExclusive(&gate))return r;
 if(active.load()&&owner&&owner<8192&&!incomplete[owner]&&epoch==e&&d>=date&&d-date<=1&&want<size&&goal<size){
    auto x=find(unit,owner,false);
    if(x&&x->stamp==date&&x->goal==goal&&!x->line.other&&x->line.a&&x->group==group){
        ++calls;
        // A retry is not a second division. A destination being vacated
        // cannot serve as proof of independent cover in this same wave.
        const bool distinct=x->requested!=d;
        if(distinct){
            x->requested=d;
            if(auto a=demand(owner,goal,false))a->leave(unit);
        }
        U h=U(group>>32)*2654435761u+want*31+owner;
        for(U j=0;j<8;j++){
            auto& b=batches[(h+j)&1023];
            if(!b.group)b={group,owner,want,d,0};
            if(b.group==group&&b.owner==owner&&b.dest==want&&b.hour==d){if(distinct)++b.count;r.wave=b.count;break;}
        }
        if(!x->hold||(d>=x->hold&&d-x->hold>=24)){
            r.unit=*x;
            if(x->joined&&date-x->joined<=6&&x->prior){
                if(auto t=edge196(owner,x->prior,x->line.a,false))r.overlap=t->count;
                if(auto t=edge196(owner,0,x->line.a,false))r.population=t->count;
            }
            if(auto a=demand(owner,goal,false))r.old=*a;
            if(auto b=demand(owner,want,false)){r.want=*b;r.want.count=b->available();}
        }else ++repeats;
    }
 }
 ReleaseSRWLockExclusive(&gate);return r;
}
inline bool reserve(const Sample& s,U e,U d,U steps)noexcept{
 if(!TryAcquireSRWLockExclusive(&gate))return false;
 bool ok=false;
 if(active.load()&&e==epoch&&d>=date&&d-date<=1&&s.unit.owner<8192&&!incomplete[s.unit.owner]){
    auto x=find(s.unit.id,s.unit.owner,false);
    auto cover=demand(s.unit.owner,s.want.goal,false);
    if(cover&&cover->disputed==s.want.disputed&&cover->available()>=s.floor&&x&&x->stamp==date&&x->goal==s.unit.goal&&(!x->hold||(d>=x->hold&&d-x->hold>=24))){
        x->hold=d;x->heldGoal=x->goal;x->heldSteps=steps;ok=true;
    }
 }
 ReleaseSRWLockExclusive(&gate);return ok;
}
inline void report()noexcept{
 U z[16];for(int i=0;i<16;++i)z[i]=why196[i].exchange(0);
}
}
