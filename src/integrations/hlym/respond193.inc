#pragma once
// Inside route184, at the end of a native placement. A different idle division
// in the same army can respond without waiting for its own residual placement.
inline bool lineOnly193(A group,A member){
 using hq126::read;
 if(!group)return true;
 const U n=read<U>(group,0xa4);A list=read<A>(group,0x98);
 if(n>128||(n&&!list))return false;
 for(U i=0;i<n;i++){
    A order=read<A>(list,i*8);if(!order||read<int>(order,0x30)==2)continue;
    U count=read<U>(order,0x21c);A roster=read<A>(order,0x210);
    if(count>4096||(count&&!roster))return false;
    for(U j=0;j<count;j++)if(read<A>(roster,j*8)==member)return false;
 }
 return true;
}
struct Action193{A unit{},to{};relief191::Plan plan{};U epoch{},date{},hops{},owner{},front{};};
inline Action193 choose193(A ctx,A anchor,A pc,U avoid)noexcept{
 using hq126::read;
 if(!relief191::pending.load()||!ctx||!anchor||!report.installed||report.fault||
    (pc!=0x1570851&&pc!=0x15728d8))return {};
 __try{
    A gs=hq126::world.load();
    if(!gs||gs!=read<A>(image,0x33ee030)||(read<unsigned char>(gs,0xc0)&1)||read<U>(gs,0x104)>1||
       read<A>(anchor)!=image+0x29e33c8||read<U>(anchor,8))return {};
    U who=read<U>(anchor,0x1d8),epoch=U(hlym93::generation.load()),date=read<U>(gs,0x468);
    if(!who||who!=relief191::pending.load()||!eligibleOwner(gs,who))return {};
    A g=read<A>(anchor,0xc0);
    if(!g||read<U>(g,0x3c)!=who||read<U>(anchor,0x1e0)!=who||read<U>(anchor,0x1dc))return {};
    ++relief191::anchors;
    if(read<A>(ctx)&&read<U>(read<A>(ctx),0x3c)!=who)return {};
    for(U attempt=0;attempt<8;++attempt){
        auto plan=relief191::pull(epoch,date,who,read<A>(g,8),read<A>(anchor,24),avoid);
        if(!plan.unit)return {};
        auto vt=read<const A* const*(__fastcall* const*)(void*)>(gs+8);
        if(!vt||!vt[2]||read<U>(gs,0x2bc)!=plan.n)return {};
        auto pp=vt[2](reinterpret_cast<void*>(gs+8));
        if(!pp||!*pp)return {};
        A pos=(*pp)[plan.src];
        if(!pos||read<U>(pos,0xa4)!=plan.src||read<U>(pos,0x188)!=who)continue;
        A list=read<A>(pos,0x110);U count=read<U>(pos,0x11c);
        if(!list||count<(plan.rear?1u:2u)||count>8192)continue;
        for(U j=0;j<count;j++){
            A v=read<A>(list,8*j);
            if(!v||v==anchor||read<A>(v)!=image+0x29e33c8||read<A>(v,24)!=plan.unit||
               read<A>(v,0xc0)!=g||read<A>(v,0x1f0)!=pos||read<U>(v,8)||
               read<U>(v,0x1d8)!=who||read<U>(v,0x1e0)!=who||read<U>(v,0x1dc)||
               read<U>(v,0x20c)||read<U>(v,0x2ec)||read<A>(v,0x2f8)||read<U>(v,0x248)||
               read<U>(v,0x2b8)||read<int>(v,0x1b4)>0||read<unsigned char>(v,0x24c)||
               read<int64_t>(v,0x420)<=0||read<int64_t>(v,0x428)<=0||read<A>(v,0x32c)||
               !lineOnly193(g,v+0xb8)||!lineOnly193(read<A>(g,0x1b8),v+0xb8))continue;
            ++relief191::cleared;
            Order o{plan.unit,plan.group,epoch,date,who,plan.src,0,who,false};
            U hops=0;
            U front=0;
            continuity194::line(reinterpret_cast<geo120::Ptr>(g),reinterpret_cast<geo120::Ptr>(v),front);
            if(A to=localTarget(gs,pos,v,o,hops,true,plan.dst))return {v,to,plan,epoch,date,hops,who,front};
        }
    }
 }__except(EXCEPTION_EXECUTE_HANDLER){++report.fault;}
 return {};
}
inline void respond193(A ctx,A anchor,A pc,U avoid){
 auto a=choose193(ctx,anchor,pc,avoid);
 if(!a.unit)return;
 auto& p=a.plan;
 bool accepted=original(ctx,a.unit,a.to);
 if(accepted){relief191::follow(a.epoch,a.date,p.dst,p.unit,true,true);
   priority198::issue(p.unit,p.group,a.epoch,a.owner,a.date,p.src,p.dst,a.hops,a.front);}
}
