#pragma once
#include "heaf_core.h"
#include <intrin.h>

// One precheck and its immediately adjacent commit within one land order.
// No result is shared by two actions, even for identical units and goals.
namespace heaf::route {
using P=const uint8_t*;
using U=uint32_t;
using Q=uint64_t;
using I=int64_t;
using A=uintptr_t;
inline bool valid{},speedBound{},bound{};
inline bool compatible(A image) noexcept {
    return checkBody(image,0x156a260,0x98,0x37352130u) &&
        checkBody(image,0x156a424,5,0x0cc0d1dbu) &&
        checkBody(image,0x12c8f81,13,0xefb5962au) &&
        checkBody(image,0x12ca2c3,14,0xe9c3c6eeu) &&
        checkBody(image,0x12c9bd0,16,0x5406a92du) &&
        checkBody(image,0x12c9138,22,0xd8db1538u) &&
        checkBody(image,0xe9e66e,5,0x60d35731u) &&
        checkBody(image,0x12c90ee,5,0xed4f5bf2u) &&
        checkBody(image,0xe9f0d0,32,0xcf912c1cu) &&
        checkBody(image,0xef45c0,24,0xd7b7b907u);
}
inline bool speedCompatible(A image) noexcept {
    return checkBody(image,0x19fd7a0,0x517,0xfb676be8u) &&
        checkBody(image,0xa21bd0,0xa6,0x851ed090u) &&
        checkBody(image,0xef0b10,0x8d,0x2717d2a8u);
}
inline A image{};
struct Input {
    P world,unit,origin,destination,country,diplomacy;
    const void *nodes,*provinces,*tags,*countries,*army,*position,*first,*second;
    Q tick,session,id,flags,power,morale,speed,layout1,layout2;
    U date,tag,owner,priority,control1,control2,steps,target,pending,size,source,goal,width,
      countryCount,index,x,y,mode,h1,h2;
    uint8_t mark,m1,m2;
    bool operator==(const Input&) const=default;
};
inline bool capture(Input& k,P q,const void* pf) noexcept {
    __try {
        const auto u=k.unit;
        k.tick=currentTick.load();k.session=stats.session.load();
        k.date=read<U>(k.world,0x468);
        k.id=read<Q>(u,24);k.tag=read<U>(u,0x1e0);k.owner=read<U>(u,0x1d8);
        k.army=read<P>(u,0xc0);k.position=read<P>(u,0x1f0);
        k.steps=read<U>(u,0x20c);
        if (!k.tick || !k.army || !k.position || !k.owner || !k.tag || !k.diplomacy ||
            k.steps==1 || k.steps>8192 || read<U>(u,0x1b4) || u[0x24c])return false;
        if (k.steps) {
            P list=read<P>(u,0x200);
            if(!list || k.steps>read<U>(u,0x208))return false;
            k.target=read<U>(list,4*(k.steps-1));
        }
        k.priority=read<U>(u,0x248);k.power=read<Q>(u,0x420);k.morale=read<Q>(u,0x428);
        k.pending=read<U>(u,0x2ec);k.control1=read<U>(k.origin,0x188);k.control2=read<U>(k.destination,0x188);
        k.flags=read<Q>(q,0x28);
        k.mark=read<uint8_t>(pf);k.first=read<P>(pf,16);k.second=read<P>(pf,48);
        k.layout1=read<Q>(pf,24);k.layout2=read<Q>(pf,56);
        k.m1=read<uint8_t>(pf,32);k.m2=read<uint8_t>(pf,64);
        k.h1=read<U>(pf,36);k.h2=read<U>(pf,68);k.mode=read<U>(pf,72);
        return k.mode==1 && k.flags==(1ull<<40) && k.source && k.goal && k.source!=k.goal;
    } __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
inline bool fixedList(P v) noexcept {
    __try {
        U count=read<U>(v,0x17c);P list=read<P>(v,0x170);
        if(!list || !count || count>32)return false;
        for(U i=0;i<count;++i) {
            auto obj=read<P>(list,8*i);
            if(!obj)return false;
            auto code=read<P>(read<P>(obj),0x58);
            if(A(code)-image>0x38b5000-6)return false;
            if(code[0]==0xb8 && code[5]==0xc3)continue;
            if((code[0]==0x31 || code[0]==0x33) && read<uint16_t>(code,1)==0xc3c0)continue;
            return false;
        }
        return true;
    } __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
struct Order {
    Input before;
    U calls,gen,length,seen;
    bool invalid,native,compare,consumed;
};
struct Witness {
    struct Link {U id; I cost;} route[1025];
    struct Check {U id; bool value;} lists[256];
};
inline thread_local Witness evidence;
inline thread_local Order* current{};
using Action=A(__fastcall*)(A);
inline Action original{};
inline bool stored(const Order& o) noexcept {
    __try{
        P unit=o.before.unit;
        if(read<Q>(unit,24)!=o.before.id || o.length!=read<U>(unit,0x20c) ||
            o.length>read<U>(unit,0x208))return false;
        P data=read<P>(unit,0x200);
        if(!data)return false;
        for(U i=0;i<o.length;++i)if(read<U>(data,i*4)!=evidence.route[o.length-1-i].id)return false;
        return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
__declspec(noinline) inline A __fastcall run(A command) {
    if(current){current->invalid=true;return original(command);}
    if(!tickDepth || A(_ReturnAddress())-image!=0x156a429 || stats.routeFaults.load())return original(command);
    Order order{};
    current=&order;
    ++stats.routes;
    A result;
    __try { result=original(command); }
    __finally { current=nullptr; }
    if(order.consumed && (order.invalid || order.calls!=2 || !stored(order)))++stats.routeFaults;
    return result;
}
inline bool callSite(unsigned which) noexcept {
    void* frames[16];U host[4]{};
    unsigned depth=0;
    const auto n=CaptureStackBackTrace(0,16,frames,nullptr);
    for(unsigned i=0;i<n && depth<4;++i) {
        const auto rva=A(frames[i])-image;
        if(rva && rva<0x38b5000)host[depth++]=U(rva);
    }
    return host[0]==0xe9e673 && host[1]==0x12c90f3 &&
        (which==1 ? (host[2]==0x12ca2d1 && host[3]==0x156a2cb) : host[2]==0x156a2d8);
}
inline bool useNative(const void* pf,P q,void* out,bool nested) noexcept {
    auto* o=current;
    if(!o)return false;
    if(++o->calls>2 || nested)o->invalid=true;
    if(o->native)return true;
    if(o->invalid || !pf || !q || !out || !callSite(o->calls)){o->invalid=true;return false;}
    if(o->calls==1){
        __try {
            P u=read<P>(q,8);
            if(!u || read<U>(u,8) || read<U>(pf,72)!=1 || read<U>(q)!=2 || read<Q>(q,40)!=(1ull<<40))
                {o->invalid=true;return false;}
            U steps=read<U>(u,0x20c);
            bool special=u[0x24c]!=0,fighting=read<int>(u,0x1b4)>0;
            if((special && !fighting && steps<=1) || (!special && fighting && !steps)){
                o->native=true;++stats.native;return true;
            }
        }__except(EXCEPTION_EXECUTE_HANDLER){o->invalid=true;}
    }
    return false;
}
inline void note(P province,bool pass) noexcept {
    Order* o=current;
    if(!o || o->invalid || o->calls!=1)return;
    if(o->seen>=256 || !fixedList(province)){o->invalid=true;return;}
    evidence.lists[o->seen++]={read<U>(province,0xa4),pass};
}
template<class Node> bool chain(Order& o,Node* nodes,U* marks,U* closed,U gen,bool record) noexcept {
    U pos=o.before.goal;
    for(U i=0;i<=1024;++i){
        if(pos>=o.before.size || nodes[pos].prov_id!=pos || marks[pos]!=gen)return false;
        const auto& n=nodes[pos];
        if(record)evidence.route[i]={pos,n.g};
        else if(i>o.length || evidence.route[i].id!=pos || evidence.route[i].cost!=n.g)return false;
        if(pos==o.before.source){
            if(!i || n.g || n.parent_id || closed[pos]!=gen)return false;
            if(record)o.length=i;
            return o.length==i;
        }
        if((closed[pos]==gen)!=(i!=0))return false;
        pos=n.parent_id;
    }
    return false;
}
template<class Node,class Test>
bool reuse(const Input& k,Node* nodes,U* marks,U* closed,U gen,Test test) noexcept {
    Order& o=*current;
    if(o.invalid || o.calls!=2 || o.before!=k || !o.length || gen<=1 || o.gen!=gen-1 ||
       !chain(o,nodes,marks,closed,o.gen,false))return false;
    for(U i=0;i<o.seen;++i){
        auto v=evidence.lists[i];
        if(v.id>=k.size || !test(v.id,v.value) || o.invalid)return false;
    }
    const auto sequence=++stats.eligible;
    if(sequence<=32 || sequence%Policy::routePeriod==0){o.compare=true;return false;}
    if(stats.routeFaults.load() || stats.speedFaults.load())return false;
    o.consumed=true;
    if(++stats.reused==1)stats.firstReuse=k.tick;
    stats.lastReuse=k.tick;
    return true;
}
} // namespace heaf::route
