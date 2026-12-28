#pragma once
#include "heaf_memo.h"
#include "tick_speed.h"
#include "gui_post.h"
#include "land_work.h"
#include "modifier_limits.h"
#include "supply_radius_game.h"
#include <vector>
#ifdef HEAF_TICK_PLACEMENT
#include "runtime_placement.h"
#endif
namespace core_test {
#define REQUIRE_HEAF(x) do {if(!(x)){printf("[FAIL] shared core line %d: %s\n",__LINE__,#x);return false;}}while(0)
struct Graph {
    using I=int64_t;
    bool valid(int id) const {return id>=0 && id<5;}
    bool permit(int id) const {return id!=4;}
    bool gather(int id,heaf::radius::Search& s) const {return s.raise(1,uint8_t(id+1));}
    bool factor(int,I& f) const {f=0;return true;}
    I discount=100000,extra=20000;
    struct Neighbors {
        int count;int target[3];
        bool ok=true;
        I scale=0,share=0;
        struct Edge {int to;bool surcharge;};
        Edge get(int i) const {return {target[i],target[i]==3 && count==3};}
    };
    Neighbors links(int id) const {
        if(id==0)return {3,{1,2,4}};
        if(id==2)return {3,{3,1,0}};
        if(id==1)return {1,{3}};
        return {};
    }
};
#ifdef HEAF_SUPPLY_PREP
inline bool preparation(){
    namespace prep=heaf::supply_prep;
    struct Mutable : Graph {
        bool denied=true;
        int alternate=2;
        int toll=0;
        bool permit(int id) const {return id!=4 || !denied;}
        bool factor(int,I& x) const {x=toll;return true;}
        Neighbors links(int id) const {
            auto r=Graph::links(id);
            if(id==0)r.target[1]=alternate;
            return r;
        }
    } map;
    auto snapshot=std::make_unique<prep::Snapshot>();
    auto serial=std::make_unique<heaf::radius::Search>();
    auto live=std::make_unique<heaf::radius::Search>();
    auto plan=std::make_unique<prep::Proposal>();
    const prep::Input input{0,500000,100000,10000,map.discount,map.extra};
    snapshot->reset();
    prep::Capture<Mutable> capture{map,*snapshot,map.discount,map.extra};
    serial->clear(1);
    REQUIRE_HEAF(serial->expand(capture,0,input.initial,input.step,input.growth));
    plan->compute(*live,*snapshot,input);
    REQUIRE_HEAF(plan->ready);
    auto valid=[&](int room=1){live->clear(room);return plan->validate(map,*live,*snapshot);};
    REQUIRE_HEAF(valid() && live->n==serial->n && live->changes==serial->changes);
    REQUIRE_HEAF(!std::memcmp(live->output,serial->output,serial->n*sizeof(heaf::radius::Output)));
    REQUIRE_HEAF(!std::memcmp(live->edits,serial->edits,serial->changes*sizeof(heaf::radius::Change)));
    REQUIRE_HEAF(!valid(0));
    map.denied=false; REQUIRE_HEAF(!valid()); map.denied=true;
    map.alternate=3; REQUIRE_HEAF(!valid()); map.alternate=2;
    map.toll=1; REQUIRE_HEAF(!valid()); map.toll=0;
    REQUIRE_HEAF(valid());
    snapshot->reset();
    plan->ready=false;
    plan->compute(*live,*snapshot,input);
    REQUIRE_HEAF(!plan->ready);
    printf("[PASS] Supply preparation: ordered replay, capacity, permissions, edges, factors and stale snapshot\n");
    return true;
}
#endif
#ifdef HEAF_TICK_PLACEMENT
inline bool runtimeSites(const uint8_t* image,size_t size){
    namespace rp=heaf::runtime_placement;
    auto matches=[&](uintptr_t offset,const auto& pat){
        return offset+sizeof(pat)-1<=size && !std::memcmp(image+offset,pat,sizeof(pat)-1);
    };
    REQUIRE_HEAF(rp::commandSites(matches) && rp::restoreSites(matches));
    const auto nt=heaf::read<uint32_t>(image,0x3c);
    REQUIRE_HEAF(nt+56<=size && rp::restoreSlot+8<=size);
    const auto base=heaf::read<uint64_t>(image,nt+48);
    REQUIRE_HEAF(heaf::read<uint64_t>(image,rp::restoreSlot)==base+rp::restoreEntry);
    REQUIRE_HEAF(image[rp::resume-5]==0xe8 &&
                 rp::resume+heaf::read<int32_t>(image,rp::resume-4)==rp::commandEntry);
    REQUIRE_HEAF(!rp::commandSites([&](uintptr_t at,const auto& pat){
        return at!=rp::caller && matches(at,pat);
    }));
    REQUIRE_HEAF(!rp::restoreSites([&](uintptr_t at,const auto& pat){
        return at!=rp::restoreEntry && matches(at,pat);
    }));
    printf("[PASS] Player placement: command caller and target, first device restore, rejection on drift\n");
    return true;
}
#endif
inline bool supply(uintptr_t image){
    using namespace heaf::radius;
    REQUIRE_HEAF(compatible(image));
    REQUIRE_HEAF(heaf::checkBody(image,0x12b22a0,499,0x1242bc4c));
    REQUIRE_HEAF(heaf::checkBody(image,0x12b99c0,0x16d5,0xe2fb02d1));
    Candidate top[]={{5,1,2,7,10},{5,1,2,7,11},{5,1,2,7,12}};
    repair(top,3);
    REQUIRE_HEAF(top[0].depth==12 && top[1].depth==11 && top[2].depth==10);
    top[1].remaining=-1;top[2].stride=8;
    repair(top,3);REQUIRE_HEAF(top[0].stride==8);
    Graph g;
    auto s=std::make_unique<Search>();
    s->clear(1);
    REQUIRE_HEAF(s->expand(g,0,500000,100000,10000));
    Output expected[]={{0,0,500000},{2,0,400000},{1,0,400000},{3,1,290000}};
    REQUIRE_HEAF(s->n==4 && !std::memcmp(expected,s->output,sizeof expected));
    Replay r{*s};
    B values[]={1,3,3,4};
    Motor m{1,0,{}};
    for(int i=0;i<4;++i){
        m.level=values[i];REQUIRE_HEAF(r.compare(reinterpret_cast<B*>(expected+i),&m,1));
    }
    Replay bad{*s};
    REQUIRE_HEAF(!bad.compare(reinterpret_cast<B*>(expected),&m,1));
    s->clear(0);REQUIRE_HEAF(!s->expand(g,0,500000,100000,10000));
    s->generation=UINT32_MAX-3;s->clear(2);
    REQUIRE_HEAF(s->expand(g,0,500000,100000,10000) && s->n==4);
    REQUIRE_HEAF(!s->expand(g,4,1,1,0));
    // Same remaining at depths two and three. Only a growing stride
    // promotes province 1 above 3; at zero growth the larger id wins.
    struct Fork : Graph {
        Neighbors links(int id) const {
            if(id==0)return {3,{2,3,4}};
            if(id==2)return {1,{1}};
            return {};
        }
    } fork;
    for(int step:{-10000,0,10000}){
        fork.extra=100000+step;
        s->clear(1);
        REQUIRE_HEAF(s->expand(fork,0,500000,100000,step) && s->n==4);
        REQUIRE_HEAF(s->output[2].value==300000-step && s->output[3].value==300000-step);
        REQUIRE_HEAF(s->output[2].id==(step>0?1:3) && s->output[3].id==(step>0?3:1));
        REQUIRE_HEAF(s->output[step>0?2:3].parent==2);
    }
    // Standalone callers can enqueue equal offers with different parents.
    s->clear(1);
    REQUIRE_HEAF(s->offer({5,1,2,7,10}) && s->offer({5,1,3,7,9}));
    REQUIRE_HEAF(s->take().from==3 && s->take().from==2);
    REQUIRE_HEAF(charge(-12,30000,70000)==-12 && charge(123456,60000,40000)==103703);
    Output data[6]{};
    data[2].id=0x10002;data[4].id=0x10002;
    B* base=reinterpret_cast<B*>(data);
    REQUIRE_HEAF(find(2,base,base+sizeof data,1)==base+32);
    REQUIRE_HEAF(find(2,base+48,base+sizeof data,1)==base+64);
    REQUIRE_HEAF(!find(65538,base,base+sizeof data,1));
    B scan[16*137+1]{};
    for(int i=0;i<137;++i){
        B* chosen=scan+1+16*i;
        chosen[0]=1;
        auto* start=scan+1;auto* end=scan+sizeof scan;
        REQUIRE_HEAF(find(1,start,end,0)==chosen && skipFour(start,end,1)==start+64*(i/4));
        if(vectorCapable())REQUIRE_HEAF(skipEight(start,end,1)==start+128*(i/8));
        chosen[0]=0;
    }
    return true;
}
inline bool orders(uintptr_t image) {
    using namespace heaf::route;
    REQUIRE_HEAF(compatible(image) && speedCompatible(image));
    struct N {U prov_id,parent_id;I g;};
    N nodes[]={{0,0,0},{1,0,0},{2,1,7},{3,2,21}};
    U marks[]={0,7,7,7},closed[]={0,7,7,0};
    Order o{};
    o.before.size=4;o.before.source=1;o.before.goal=3;
    o.calls=2;o.gen=7;
    REQUIRE_HEAF(chain(o,nodes,marks,closed,7,true) && o.length==2);
    current=&o;
    Input k=o.before;
    auto ok=[&]{return reuse(k,nodes,marks,closed,8,[](unsigned,bool){return true;});};
    k.owner=9;REQUIRE_HEAF(!ok());k=o.before;
    k.tick=7;REQUIRE_HEAF(!ok());k=o.before;
    ++nodes[2].g;REQUIRE_HEAF(!ok());--nodes[2].g;
    marks[3]=1;REQUIRE_HEAF(!ok());marks[3]=7;
    for(int i=0;i<32;++i)REQUIRE_HEAF(!ok() && o.compare);
    o.compare=false;
    REQUIRE_HEAF(ok() && o.consumed);
    current=nullptr;
    struct Item {I f;U id,pad;};
    std::vector<Item> heap;size_t used=0;
    for(unsigned i=0;i<4;++i)push(heap,used,3,i);
    REQUIRE_HEAF(pop(heap,used).id==3 && pop(heap,used).id==1);
    push(heap,used,-1,8);REQUIRE_HEAF(pop(heap,used).id==8 && heap.size()==4);
    REQUIRE_HEAF(dominated(10,3,100000,13) && !dominated(10,3,100001,13));
    REQUIRE_HEAF(!dominated(10,0,200000,9) && !dominated(INT64_MAX,1,1,3));
    Boundary cut;U seen[]={9,0};cut.capture(8,2,seen,9);
    uint8_t left[512]{},right[512]{},def[144]{},edge[48]{};
    P map[]={left,right};P d=def,link=edge;
    std::memcpy(left+0xb8,&d,8);std::memcpy(def+0x70,&link,8);
    def[0x7c]=edge[8]=edge[24]=1;
    bool open=false;
    auto exitEdge=[&](P,P,P){return open;};
    REQUIRE_HEAF(cut.sealed(8,2,0,1,map,exitEdge) && !cut.sealed(9,2,0,1,map,exitEdge));
    open=true;REQUIRE_HEAF(!cut.sealed(8,2,0,1,map,exitEdge));
    open=false;right[0x17c]=1;REQUIRE_HEAF(!cut.sealed(8,2,0,1,map,exitEdge));
    Local local;
    REQUIRE_HEAF(local.loses(2,3,5) && !local.loses(2,2,5) && !local.loses(INT64_MAX,2,1));
    return true;
}
inline bool scopes(){
    using namespace heaf;
    Templates tab;
    Context k{1,1,2,3,4,5,6};
    int reads=0;
    auto get=[&]{return tab.lookup(48,[&]{++reads;return uint8_t(9);});};
    tab.enter(k);REQUIRE_HEAF(get()==9 && get()==9 && reads==1);tab.leave();
    ++k.check;tab.enter(k);get();REQUIRE_HEAF(reads==2);tab.leave();
    tab.epoch=UINT64_MAX>>8;++k.tick;tab.enter(k);get();
    REQUIRE_HEAF(reads==3 && tab.epoch==1);
    tab.visits=Policy::templatePeriod-1;
    REQUIRE_HEAF(tab.lookup(48,[]{return uint8_t(8);})==8 && stats.roleFaults==1 && !tab.active);
    tab.leave();stats.roleFaults=0;
    uint8_t data[240]{};
    mods::Array arr(data,sizeof data);
    REQUIRE_HEAF(mods::contains(&arr.items,1) && !mods::contains(&arr.items,2));
    arr.size=-1;REQUIRE_HEAF(!mods::contains(&arr.items,0));
    struct Score {uint32_t gen,key;int64_t base_score,factor;};
    auto ways=std::make_unique<Secondary<Score>>();
    Score main{1,10,7,8};
    int64_t a=0,b=0;
    uint64_t hits=0;
    auto lookup=[&](unsigned gen,unsigned id){ways->replace(main,gen,id,1,[&]{a=id;b=id+1;},a,b,hits);};
    lookup(1,11);lookup(1,10);REQUIRE_HEAF(a==7 && b==8 && hits==1);
    lookup(2,11);REQUIRE_HEAF(a==11 && hits==1);
    for(int i=1;i<=770;++i){
        beginTick();REQUIRE_HEAF(currentTick!=0 && tickDepth==1);endTick();recordActivity(i);
    }
    REQUIRE_HEAF(progress[0].hours==770 && progress[0].blocks==0x1ffffffffull && !tickDepth && !currentTick);
    REQUIRE_HEAF(!idle(true,3000) && !idle(false,UINT32_MAX) && idle(false,1200));
    return true;
}
inline bool run(const uint8_t* image,size_t n){
    REQUIRE_HEAF(n==0x38b5000);
#ifdef HEAF_TICK_PLACEMENT
    if(!runtimeSites(image,n))return false;
#endif
#ifdef HEAF_SUPPLY_PREP
    if(!preparation())return false;
#endif
    REQUIRE_HEAF(heaf::balance::bodies(uintptr_t(image)));
    REQUIRE_HEAF(heaf::checkBody(uintptr_t(image),0x12b8650,104,0x9e65c617));
    REQUIRE_HEAF(heaf::gui_post::supported(uintptr_t(image),0x22c6980,0x22a9430));
    REQUIRE_HEAF(!heaf::gui_post::supported(uintptr_t(image),0x22c6980,0x22a9431));
    if constexpr(heaf::tick_speed::enabled) {
        for (int level=-1;level<=4;++level) {
            REQUIRE_HEAF(heaf::tick_speed::allowVisualSkip(level,false)==(level==4));
            REQUIRE_HEAF(heaf::tick_speed::allowVisualSkip(level,true)==(level==4));
        }
        REQUIRE_HEAF(heaf::Policy::renderGap==0);
    }
    if(!supply(uintptr_t(image)) || !orders(uintptr_t(image)) || !scopes())return false;
    printf("[PASS] Shared core %s: 5 radius contracts, ordered rows/motors, heap ties, path witnesses, memo isolation, modifier limits and 770 ticks\n",heaf::Policy::label);
    return true;
}
#undef REQUIRE_HEAF
}
