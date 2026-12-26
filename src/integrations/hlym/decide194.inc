// Included inside route184. No lock is held while consulting native state.
struct Map194 {
 using P=geo120::Ptr;
 const P* provinces{};const U* idx{};P dip{};U tags{},count{},owner{};
 bool open(A state,U who,U n){
    using geo120::field;
    P gs=reinterpret_cast<P>(state);
    if(field<U>(gs,0x2bc)!=n||n!=geo120::get().n||&geo120::get()!=&geo120::world)return false;
    tags=field<U>(gs,0x34c);count=field<U>(gs,0x31c);owner=who;
    idx=field<const U*>(gs,0x340);auto list=field<const P*>(gs,0x310);
    if(tags>8192||count>8192||who>=tags||!idx||!list||idx[who]>=count)return false;
    auto c=list[idx[who]];if(!c||field<U>(c,8)!=who)return false;
    dip=field<P>(c,0xf88);
    if(!dip||field<U>(dip,0x14)>8192||!field<P>(dip,8))return false;
    using Fn=const P* const*(__fastcall*)(void*);
    auto vt=field<const Fn*>(gs+8,0);if(!vt||!vt[2])return false;
    auto pp=vt[2](const_cast<unsigned char*>(gs+8));
    if(!pp||!*pp)return false;
    provinces=*pp;return true;
 }
 int hostile(U t)const{
    using geo120::field;
    if(t==owner)return 0;
    if(!t||t>=tags||idx[t]>=count||idx[t]>=field<U>(dip,0x14))return -1;
    auto r=field<const P*>(dip,8)[idx[t]];
    if(!r)return 0;
    auto war=field<P>(r,0x2e8);
    return war&&!war[0x49];
 }
 struct Risk {U border{},enemy{},exits{},staff{};};
 bool assess(U p,U ctrl,Risk& r)const{
    using geo120::field;
    auto pos=provinces[p];
    if(!pos||field<U>(pos,0xa4)!=p||field<U>(pos,0x188)!=ctrl)return false;
    r.staff=field<U>(pos,0x11c);if(r.staff>8192)return false;
    const auto& geo=geo120::get();
    for(U j=geo.offsets[p];j<geo.offsets[p+1];++j){
        auto q=provinces[geo.neighbors[j]];if(!q)return false;
        U tag=field<U>(q,0x188);
        if(tag==ctrl||tag==owner){++r.exits;continue;}
        int enemy=hostile(tag);
        if(enemy<0)return false;
        if(enemy){++r.border;r.enemy+=field<U>(q,0x11c)!=0;}
    }
    return true;
 }
};
// Bounded lower bound over geometry, deliberately including blocked edges.
// Overflow or unknown geometry never proves that the new order is farther.
inline bool remote194(U src,U goal,U radius){
 const auto& geo=geo120::get();
 if(!src||!goal||src>=geo.n||goal>=geo.n||!geo.state[src]||!geo.state[goal])return false;
 thread_local U seen[geo120::cap]{},stamp=0;
 if(!++stamp){std::memset(seen,0,sizeof seen);++stamp;}
 U q[384];q[0]=src;seen[src]=stamp;U n=1,start=0;
 for(U depth=0;depth<radius;depth++){
    U end=n;
    while(start<end){
        U p=q[start++];if(geo.offsets[p]==geo.offsets[p+1])return false;
        for(U j=geo.offsets[p];j<geo.offsets[p+1];++j){
            U v=geo.neighbors[j];if(v==goal)return false;
            if(seen[v]==stamp)continue;
            if(n==384)return false;
            seen[v]=stamp;q[n++]=v;
        }
    }
 }
 return true;
}
inline bool connected194(const Map194& m,U src,U dst,U ctrl,U limit){
 const auto& geo=geo120::get();
 for(U i=geo.offsets[src];i<geo.offsets[src+1];i++){
    U p=geo.neighbors[i];if(p==dst)return true;
    if(limit<2||!m.provinces[p]||geo120::field<U>(m.provinces[p],0x188)!=ctrl)continue;
    for(U j=geo.offsets[p];j<geo.offsets[p+1];j++)if(geo.neighbors[j]==dst)return true;
 }
 return false;
}
inline bool urgent194(A gs,const Order& o,A target){
 if(!continuity194::active.load()||o.dest>=geo120::get().n)return false;
 Map194 m;Map194::Risk r{};
 if(!m.open(gs,o.owner,geo120::get().n)||A(m.provinces[o.dest])!=target||
    m.hostile(o.control)!=0||!m.assess(o.dest,o.control,r))return true;
 return r.border&&(!r.staff||r.enemy>r.staff);
}
inline A compare194(A ctx,A gs,A u,A g,A pos,A target,const Order& o,U steps,U goal,U entries,Evidence& out){
 namespace c=continuity194;
 using hq126::read;
 if(!o.residual||steps>3||entries>1||goal==o.dest||(!steps&&entries)||read<A>(u,0x2f8))return 0;
 auto v=c::readTask(o.epoch,o.time,o.owner,o.unit,o.dest);const auto& t=v.t;
 if(!t.id||o.source>=v.n||o.dest>=v.n||!t.goal||t.goal>=v.n||t.src!=o.source||t.control!=o.control||t.goal==o.dest||
    (steps&&(goal!=t.goal||steps>t.steps))||o.time<t.birth)return 0;
 ++c::checked;
 if(o.time-t.birth>=24){++c::expired;return 0;}
 const U left=steps?steps:t.steps;
 if(v.rival&&v.rival<=left){++c::closer;return 0;}
 Map194 m;
 if(!m.open(gs,o.owner,v.n)||A(m.provinces[o.source])!=pos||A(m.provinces[o.dest])!=target||
    m.hostile(o.control)!=0)return 0;
 Map194::Risk old{},next{},src{};
 if(!m.assess(t.goal,t.control,old)||!m.assess(o.dest,o.control,next)||!m.assess(o.source,o.control,src))return 0;
 // Never veto a short counter-move, escape from a salient, or another exposed gap.
 if(!src.staff||(src.border&&src.exits<=1)||src.enemy>=src.exits+1||
    (next.border&&(!next.staff||next.enemy>=next.staff))){++c::danger;return 0;}
 const bool open=old.border&&!old.staff;
 const bool redundant=!next.border&&(next.staff||(v.to&&v.to<=left));
 const bool outnumbered=old.staff==1&&old.enemy>=2&&redundant;
 if((!open&&!outnumbered)||(!old.enemy&&!redundant)||
    (next.border&&next.enemy>=old.enemy)){++c::thin;return 0;}
 if(left<=2&&!connected194(m,o.source,t.goal,t.control,left))return 0;
 if(!remote194(o.source,o.dest,left+1)){++c::nearby;return 0;}
 U front=0;
 if(!c::line(reinterpret_cast<geo120::Ptr>(g),reinterpret_cast<geo120::Ptr>(u),front))return 0;
 const bool changed=t.changed||t.group!=o.group||t.front!=front;
 const A oldPos=A(m.provinces[t.goal]);
 if(steps){
    if((entries&&(!read<A>(u,0x2e0)||!read<U>(u,0x2e8)))||!hasRoute(ctx,u)||destination(u)!=oldPos)return 0;
    auto path=read<A>(u,0x200);
    for(U i=0;i<steps;i++){
       U p=read<U>(path,4*i);
       if(!p||p>=v.n||!m.provinces[p]||geo120::field<U>(m.provinces[p],0x188)!=t.control)return 0;
    }
 }else{
    // Restore only a just-cleared route after an actual organization change.
    if(!changed||!front||!open||!old.enemy||t.steps>2||o.time-t.date>1||hasRoute(ctx,u)||
       !connected194(m,o.source,t.goal,t.control,t.steps)||src.staff<2||src.enemy)return 0;
 }
 if(!c::claim(t,o.epoch,o.time)){++c::expired;return 0;}
 out.order=o;out.old=t.goal;out.steps=steps;out.entries=entries;
 out.tag=routes178::name(reinterpret_cast<const uint8_t*>(gs),o.owner);
 out.policy=steps?1:2;out.rebuilt=changed;out.distance=left;out.rival=v.rival;
 out.threat=old.enemy;out.border=old.border;out.staff=old.staff;out.other=next.enemy;
 out.cover=next.staff;out.inbound=v.to;
 if(changed)++c::inherited;
 return oldPos;
}
inline void done194(A u,const Evidence& s,bool ok){
 namespace c=continuity194;
 const bool verified=ok&&(s.policy==2||stillMoving(u,s));
 if(!verified)++c::failed;
 else if(s.policy==1)++c::kept;else ++c::restored;
}
