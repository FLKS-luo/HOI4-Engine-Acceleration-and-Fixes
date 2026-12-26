// The contact must be a real common enemy, not simply a nearby point.
// Two friendly endpoints may be on opposite sides of a subject boundary.
inline bool partner195(A gs,const Map194& m,U controller,U enemy){
 using geo120::field;
 if(controller==m.owner)return true;
 if(!controller||controller>=m.tags||m.idx[controller]>=m.count||enemy>=m.tags)return false;
 auto countries=field<const geo120::Ptr*>(reinterpret_cast<geo120::Ptr>(gs),0x310);
 auto c=countries[m.idx[controller]];
 if(!c||field<U>(c,8)!=controller)return false;
 auto dip=field<geo120::Ptr>(c,0xf88);
 if(!dip||m.idx[enemy]>=field<U>(dip,0x14))return false;
 auto relations=field<const geo120::Ptr*>(dip,8);
 if(!relations||!relations[m.idx[enemy]])return false;
 auto war=field<geo120::Ptr>(relations[m.idx[enemy]],0x2e8);
 return war&&!war[0x49];
}
inline A decide195(A ctx,A gs,A u,A g,A pos,A target,const Order& o,U steps,U goal,U entries,Evidence& out){
 namespace w=continuity194::waves;
 using hq126::read;
 ++w::why196[0];auto stop=[](U n)->A{++w::why196[n];return 0;};
 auto s=w::request(o.epoch,o.time,o.owner,o.unit,o.group,goal,o.dest);
 const auto& x=s.unit;
 if(!x.id||!s.wave||x.steps<steps||x.steps-steps>1)return stop(1);
 w::Lines live{};
 if(!live.get(reinterpret_cast<geo120::Ptr>(g),reinterpret_cast<geo120::Ptr>(u))||!live.a)return stop(2);
 const bool returnTrip=x.before==o.dest&&x.swap&&o.time>=x.swap&&o.time-x.swap<=12;
 const bool redraw=(x.redraw&&o.time>=x.redraw&&o.time-x.redraw<=6)||x.line.a!=live.a||x.line.b!=live.b;
 // Cohort members can have split across several armies. Count the typed
 // intersection, not the similarity of names, locations or army sizes.
 const bool inherited=live==x.line&&s.overlap>=4&&s.overlap*2>s.population&&x.joined&&
    o.time>=x.joined&&o.time-x.joined<=6;
 const bool surge=!returnTrip&&!redraw&&live==x.line&&s.wave>=6&&
    s.want.count>=s.old.count+8&&s.want.count>=12;
 if(!returnTrip&&!redraw&&!surge)return stop(3);
 ++w::matched;
 Map194 m;const auto& geo=geo120::get();
 if(!m.open(gs,o.owner,geo.n)||!goal||goal>=geo.n||o.dest>=geo.n||o.source>=geo.n||A(m.provinces[o.source])!=pos||
    A(m.provinces[o.dest])!=target||!m.provinces[goal])return stop(4);
 A old=A(m.provinces[goal]);U prior=read<U>(old,0x188),home=read<U>(pos,0x188);
 Map194::Risk origin{},from{},to{};
 if(m.hostile(prior)!=0||m.hostile(o.control)!=0||m.hostile(home)!=0||
    !m.assess(o.source,home,origin)||!m.assess(goal,prior,from)||!m.assess(o.dest,o.control,to)){++w::unsafe;return stop(5);}
 if(origin.border||!origin.staff){++w::unsafe;return stop(6);}
 if(!from.border||!to.border||to.enemy>from.enemy){++w::unsafe;return stop(7);}
 if(!to.staff&&(!s.want.nearest||s.want.nearest>3)){++w::unsafe;return stop(8);}
 U hostileStack=0;
 for(U j=geo.offsets[o.dest];j<geo.offsets[o.dest+1];j++){
    U q=geo.neighbors[j];auto p=m.provinces[q];if(!p)continue;
    U enemy=geo120::field<U>(p,0x188);
    if(m.hostile(enemy)!=1)continue;
    if(!partner195(gs,m,prior,enemy)||!partner195(gs,m,o.control,enemy))return stop(9);
    bool shared=false;
    for(U z=geo.offsets[goal];z<geo.offsets[goal+1];z++)if(geo.neighbors[z]==q){shared=true;break;}
    if(!shared)return stop(9); // never disregard a different hostile axis
    s.shared=q;hostileStack+=geo120::field<U>(p,0x11c);
    if(hostileStack>8192)return stop(9);
 }
 if(!s.shared||(!hostileStack&&!from.enemy))return stop(10);
 // A pressure-dependent minimum, never an upper limit on a province.
 // Count only already marching forces from this owner. Do not count promises.
 s.floor=2+2*to.border+(hostileStack+2)/3;
 // The first members always enter the native allocator. A majority
 // overlap with a retained route may start at the third distinct request.
 // After a cleared mission, inherit only a new native allocation that
 // survived a second census and is independently supported at both ends.
 const bool rebound=inherited&&x.rebound==goal&&x.goal==goal&&x.swap<o.time&&
    o.time-x.swap>=2&&s.old.count>=2&&s.want.count>=s.floor+4&&to.staff&&
    s.want.second&&s.want.second<=steps;
 s.handover=inherited&&x.retained&&x.priorGoal==goal?1u:rebound?2u:0u;
 const U threshold=s.handover?3:4;
 if(surge)s.floor+=4;
 if((surge&&(!to.staff||!s.want.second||s.want.second>steps))||s.want.count<s.floor||!s.want.nearest||s.want.nearest>steps+4||
    s.old.count>s.want.count+to.border*2||
    (!returnTrip&&(s.wave<threshold||s.want.count<s.old.count+4))||
    (returnTrip&&s.wave<3&&s.want.count<s.floor+4)){++w::capacity;return stop(11);}
 if(!remote194(o.source,o.dest,4)||!hasRoute(ctx,u)||destination(u)!=old||
    (entries&&(!read<A>(u,0x2e0)||!read<U>(u,0x2e8))))return stop(12);
 auto path=read<A>(u,0x200);if(!path)return stop(12);
 U next=read<U>(path);
 if(!next||next>=geo.n||!m.provinces[next]||m.hostile(geo120::field<U>(m.provinces[next],0x188))!=0)return stop(12);
 s.staff=to.staff;s.code=routes178::name(reinterpret_cast<const uint8_t*>(gs),o.owner);
 if(!hq114::rk183::registered(s.code)||!w::reserve(s,o.epoch,o.time,steps))return stop(13);
 ++w::why196[14];
 s.mode=U(returnTrip)|U(redraw)*2|U(surge)*4;s.unit.line=live;
 out.wave=s;out.order=o;out.old=goal;out.steps=steps;out.entries=entries;
 return old;
}
inline void done195(A u,const Evidence& sample,bool ok){
 namespace w=continuity194::waves;
 bool held=ok&&stillMoving(u,sample);
 if(held)++w::granted;else ++w::rejected;
}
