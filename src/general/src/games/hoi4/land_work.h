#pragma once
#include "land_boundary.h"
namespace heaf::route {
struct Local {
    struct Rule {P region; U tag; bool yes;};
    struct Right {U raw,idx;bool yes;};
    struct State {P obj; I value;};
    Rule rules[32];
    Right rights[64];
    State states[32];
    U ruleMask=0,stateMask=0,saved=0,extra=0,access=0,cuts=0,queries=0,hits=0,checks=0;
    Q rightMask=0;
    bool enabled=false,fastSpeed=false;
    inline static thread_local unsigned proven{};
    template<class Fn> bool pass(P start,P next,Fn native) noexcept {
        if(!enabled)return native();
        const int count=read<int>(next,0x17c);
        if(count!=0) {
            const bool ok=native();
            note(next,ok);
            return ok;
        }
        P area=nullptr;
        if(!(read<P>(next,0xb8)[0xd2]&3)) {
            area=read<P>(next,0xc8);
            if(area==read<P>(start,0xc8))area=nullptr;
        }
        const U tag=read<U>(next,0x188);
        const unsigned i=unsigned((A(area)>>6)^tag^(tag>>8))&31;
        Rule& r=rules[i];
        if((ruleMask&(1u<<i)) && r.tag==tag && r.region==area) {++extra;return r.yes;}
        r={area,tag,native()};ruleMask|=1u<<i;
        return r.yes;
    }
    template<class Fn> bool permitted(U raw,U idx,int n,Fn native) noexcept {
        if(!enabled || !extra || !idx || !raw || idx>=U(n))return native();
        const U i=idx&63;
        auto& r=rights[i];
        if((rightMask&(1ull<<i)) && r.raw==raw && r.idx==idx){++access;return r.yes;}
        r={raw,idx,native()};rightMask|=1ull<<i;
        return r.yes;
    }
    bool loses(I currentCost,I weight,I previous) noexcept {
        // Later adjustments may double the cost; reject only when even
        // the lower bound cannot improve it and neither sum can wrap.
        if(currentCost<0 || weight<=0 || weight>(INT64_MAX-currentCost)/2 ||
           currentCost+weight<previous)return false;
        ++cuts;
        return true;
    }
    static I term(I bias,I slope,I value) noexcept {
        return I(Q(bias)+Q(I(Q(slope)*Q(value))/100000));
    }
    template<class Fn> I speed(P cur,P next,Fn native) noexcept {
        if(!fastSpeed)return native();
        using FromState=I*(__fastcall*)(P,I*);
        using Rail=I*(__fastcall*)(P,I*,P);
        P state=read<P>(next,0xc0);
        I result=0,part=0;
        if(state){
            const U i=U((A(state)>>3)^(A(state)>>8)^(A(state)>>13))&31;
            State& s=states[i];
            if((stateMask&(1u<<i)) && s.obj==state){++hits;part=s.value;}
            else{
                part=*reinterpret_cast<FromState>(image+0xa21bd0)(state,&result);
                stateMask|=1u<<i;s={state,part};
            }
        }
        // The rail term is directional. It is never carried across edges.
        I r=*reinterpret_cast<Rail>(image+0xef0b10)(cur,&result,next);
        auto get=[](U off){return *reinterpret_cast<const I*>(image+off);};
        I total=std::max(term(get(0x33f17f8),get(0x33f1888),part),
                         term(get(0x33f1918),get(0x33f19b0),r));
        ++queries;
        static thread_local unsigned cadence{};
        if(proven<2048 || (!Policy::continuousRailAudit && queries<3) || ++cadence%Policy::speedPeriod==0){
            ++checks;
            I ref=native();
            if(total!=ref) {++stats.speedFaults;fastSpeed=false;if(current)current->invalid=true;}
            else if(proven<2048)++proven;
            return ref;
        }
        return total;
    }
    ~Local(){
        add(divisionSaved,saved);
        add(stats.extra,extra);add(stats.access,access);add(stats.cuts,cuts);
        add(stats.speeds,queries);add(stats.speedChecks,checks);add(stats.stateHits,hits);
    }
};

// The heap uses cost alone: a tie moves up, a tied pair of children
// chooses the right one. Retain the high-water storage, not the live size.
template<class Vec> inline void push(Vec& heap,size_t& length,int64_t f,U id) {
    size_t dst=length;
    if(dst==heap.size())heap.emplace_back();
    ++length;
    while(dst){
        const size_t parent=(dst-1)/2;
        if(heap[parent].f<f)break;
        heap[dst]=heap[parent];dst=parent;
    }
    heap[dst]={f,id,0};
}
template<class Vec> inline auto pop(Vec& heap,size_t& length) noexcept {
    const auto result=heap[0],value=heap[--length];
    if(length) {
        size_t hole=0;
        while(hole<length/2) {
            size_t child=hole*2+1;
            if(child+1<length && heap[child+1].f<=heap[child].f)++child;
            if(value.f<heap[child].f)break;
            heap[hole]=heap[child];hole=child;
        }
        heap[hole]=value;
    }
    return result;
}
} // namespace heaf::route
