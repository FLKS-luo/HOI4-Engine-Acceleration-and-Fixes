#pragma once
#include "hlym93.h"
namespace hlym98 {
using hlym95::Ptr;
using hlym95::field;
using hlym95::U;
inline unsigned countriesOffset{};
constexpr unsigned limit=8192,window=264;
struct Row {
    unsigned type,id,armyType,army,front,province,steps,next,end,flags;
};
struct Header {
    unsigned magic,epoch,tick,calendar,phase,rows,mode,errors;
};
static_assert(sizeof(Row)==40 && sizeof(Header)==32);
enum Flag:unsigned { Fighting=1,Retreat=2,Busy=4,Multi=8,UnknownOrder=16,OtherTask=32 };
inline void orders(Ptr group,Ptr member,Row& r,unsigned* landing=nullptr) noexcept {
    if(!group)return;
    const int n=field<int>(group,0xa4);
    const auto list=field<const Ptr*>(group,0x98);
    if(n<0||n>128||(n&&!list)){r.flags|=UnknownOrder;return;}
    for(int i=0;i<n;++i){
        auto ord=list[i];
        if(!ord)continue;
        const int size=field<int>(ord,0x21c);
        const auto units=field<const Ptr*>(ord,0x210);
        if(size<0||size>4096||(size&&!units)){r.flags|=UnknownOrder;continue;}
        for(int j=0;j<size;++j)if(units[j]==member){
            if(field<int>(ord,0x30)==2){
                auto id=field<unsigned>(ord,0x244);
                if(!id)r.flags|=UnknownOrder;
                if(r.front&&r.front!=id)r.flags|=Multi;
                r.front=id;
            }else{
                r.flags|=OtherTask;
                if(landing&&field<int>(ord,0x30)==3)*landing=1;
            }
            break;
        }
    }
}
inline bool read(Ptr u,Row& r,unsigned* landing=nullptr) noexcept {
    r={};
    r.type=field<unsigned>(u,0x18);r.id=field<unsigned>(u,0x1c);
    const auto loc=field<Ptr>(u,0x1f0);
    if(loc)r.province=field<unsigned>(loc,0xa4);
    r.steps=field<unsigned>(u,0x20c);
    if(r.steps){
        const auto route=field<const unsigned*>(u,0x200);
        if(!route||r.steps>8192||r.steps>field<unsigned>(u,0x208))return false;
        r.next=route[0];r.end=route[r.steps-1];
    }
    if(r.province>65535||r.next>65535||r.end>65535)return false;
    if(field<int>(u,0x1b4)>0)r.flags|=Fighting;
    if(field<uint8_t>(u,0x24c))r.flags|=Retreat;
    if(field<Ptr>(u,0x2f8))r.flags|=Busy;
    if(auto a=field<Ptr>(u,0xc0)){
        r.armyType=field<unsigned>(a,8);r.army=field<unsigned>(a,12);
        orders(a,u+0xb8,r,landing);
        orders(field<Ptr>(a,0x1b8),u+0xb8,r,landing);
    }
    return true;
}
}
