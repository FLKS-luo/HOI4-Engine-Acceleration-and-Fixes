#pragma once
#include "supply_balance.h"
#include "supply_radius.h"
#ifdef HEAF_SUPPLY_PREP
#include "supply_prep.h"
#endif
#include "hook_util.h"

namespace heaf::radius {
inline uintptr_t module{};
template<class F> inline F engine(unsigned offset) noexcept {return reinterpret_cast<F>(module+offset);}
inline I setting(unsigned offset) noexcept {return read<I>(engine<P>(offset));}
inline Key owner(P ref) noexcept {
    return read<Key>(ref)?engine<Key(__fastcall*)(P)>(0xc0c530)(ref):0;
}
struct Adjacent {
    P data{};
    int count{};
    bool ok{};
    I scale{},share{};
    struct Link {int to;bool surcharge;};
    Link get(int j) const noexcept {
        P e=data+48ull*j;
        return {read<int>(e,8),e[16]==2 || e[16]==3};
    }
};
struct Map {
    P* list;
    int total;
    P territory,gate;
    bool special;
    I discount,extra,denominator;
    bool valid(int id) const noexcept {return unsigned(id)<unsigned(total) && list[id];}
    bool permit(int id) const noexcept {
        Key i=owner(list[id]+0x188);
        if(special)return i!=read<uint16_t>(gate) && read<int>(read<P>(gate,8),8)==5;
        return gate[int(i)]!=0; // Same tag index as the current native policy.
    }
    bool gather(int id,Search& s) const noexcept {
        P p=list[id];
        int n=read<int>(p,0x11c);
        P* a=read<P*>(p,0x110);
        if(unsigned(n)>8192 || (n && !a))return false;
        for(int j=0;j<n;++j)if(!a[j] || !s.raise(owner(a[j]+0x1d8),a[j][0x2d]))return false;
        return true;
    }
    Adjacent links(int id) const noexcept {
        P def=read<P>(list[id],0xb8);
        if(!def || !read<P>(def,0xa8))return {};
        P edges=read<P>(def,0x70);
        int n=read<int>(def,0x7c);
        return {edges,n,unsigned(n)<=2048 && (!n || edges),read<I>(read<P>(def,0xa8),0x1f0),
            I(territory[id*32+22])*10000000000LL/denominator};
    }
    bool factor(int depth,I& result) const noexcept {
        I x=product(I(Wide(depth)*100000-Wide(setting(0x33f28d0))),I(0ull-Wide(setting(0x33f27e8))));
        I tmp{};
        auto powFixed=engine<I*(__fastcall*)(P,I*,I)>(0x257fe20);
        I d=I(100000ull+Wide(*powFixed(engine<P>(0x2a2b830),&tmp,x)));
        I num=setting(0x33f2a18);
        if(!d || num>INT64_MAX/100000 || num<INT64_MIN/100000)return false;
        result=(std::max)(num*100000/d,setting(0x33f2af0));
        return true;
    }
};
using Solve=void(__fastcall*)(P,P,int,P,P,P,P);
using Writer=void(__fastcall*)(P,P,const B*,const B*,const B*);
inline Writer writeScore{};
inline Solve original[5]{};
inline thread_local Replay* active{};
inline thread_local P watching{};
inline bool enabled{};
inline void witness(const B* cache,const B* item) noexcept {
    if(active && (cache!=watching || !cache ||
        !active->compare(item,read<const Motor*>(cache,8),read<int>(cache,20))))active->mismatch=true;
}
struct Request {
    P sys,params;
    int origin;
    P hub,dest,context,policy;
    bool stage(Search& s,bool special,bool cooperate) const noexcept {
        if(!sys || !params || !hub || !dest || !context || !policy || read<P>(context)!=sys ||
            read<P>(context,16)!=dest || !read<P>(context,8) || read<int>(dest,44) || read<int>(dest,72))return false;
        P gs=*engine<P*>(0x33ee030);
        if(!gs)return false;
        int n=read<int>(gs,0x2bc),room=read<int>(dest,16);
        if(n<=0 || n>65536 || room<0 || (room && !read<P>(dest,8)))return false;
        using Get=P*(__fastcall*)(P);
        auto ptr=read<Get>(read<P>(gs,8),16)(gs+8);
        if(!ptr || !*ptr || !read<P>(sys,16))return false;
        P rule=policy;
        if(special){if(!read<P>(rule,8))return false;}
        else {
            if(!read<P>(policy))return false;
            rule=read<P>(read<P>(policy),0xd0);
            if(!rule)return false;
        }
        P defs=engine<P(__fastcall*)()>(0x332dc0)();
        if(!defs || !read<P>(defs,0x3b0))return false;
        I d=I(engine<int(__fastcall*)(P)>(0x155be60)(read<P>(defs,0x3b0)))*100000;
        if(!d)return false;
        Map g{reinterpret_cast<P*>(*ptr),n,read<P>(sys,16),rule,special,
            I(100000ull-Wide(setting(0x33f24f0))),setting(0x33f2728),d};
        I bias{};
        engine<I*(__fastcall*)(I*,I)>(0x1583420)(&bias,-100000);
        s.clear(room);
#ifdef HEAF_SUPPLY_PREP
        if(cooperate && supply_prep::current){
            supply_prep::Input k{origin,I(read<Wide>(params)+Wide(bias)),read<I>(params,8),read<I>(params,16),g.discount,g.extra};
            return supply_prep::current->solve(g,s,k,room);
        }
#endif
        return s.expand(g,origin,I(read<Wide>(params)+Wide(bias)),read<I>(params,8),read<I>(params,16));
    }
    bool matches(const Search& s) const noexcept {
        P rows=read<P>(dest,32);
        return rows && read<int>(dest,44)==s.n && read<int>(dest,72)==s.n &&
            !std::memcmp(rows,s.output,sizeof(Output)*s.n);
    }
    void apply(const Search& s) const noexcept {
        struct Inserted {P data;B fresh,pad[7];};
        const auto append=engine<void(__fastcall*)(P,Output*)>(0x23c480);
        const auto index=engine<Inserted*(__fastcall*)(P,Inserted*,Key,Output*,Output*)>(0x12a2410);
        int count=0,at=0;
        P table=read<P>(dest,8);
        std::memcpy(dest+20,&count,4);
        for(int i=0;i<s.n;++i){
            while(at<s.stop[i]){
                Change e=s.edits[at++];
                if(e.index==count){
                    std::memcpy(table+8*count,&s.motors[count].key,4);
                    ++count;
                    std::memcpy(dest+20,&count,4);
                }
                table[8*e.index+4]=e.level;
            }
            alignas(16) Output v=s.output[i];
            append(dest+32,&v);
            Key hash=v.id;
            for(int r=0;r<2;++r)hash=(hash^(hash>>16))*0x45d9f3bu;
            Inserted slot{};
            index(dest+56,&slot,hash^(hash>>16),&v,&v);
            if(!slot.fresh)std::memcpy(slot.data+16,&v,sizeof v);
            writeScore(sys,hub,reinterpret_cast<const B*>(&v),dest,read<P>(context,8));
        }
    }
};
inline thread_local std::unique_ptr<Search> work;
inline thread_local bool running{};
inline bool prepare(const Request& job,bool special,bool cooperate) noexcept {
    __try {return job.stage(*work,special,cooperate);}
    __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
template<int K> void __fastcall dispatch(P sys,P params,int id,P hub,P dest,P context,P policy){
    Lane& l=lanes[K];
    auto native=[&]{original[K](sys,params,id,hub,dest,context,policy);};
    if(!enabled || running || !workerDepth || !currentTick.load() || l.errors.load())return native();
    struct Guard {Guard(){running=true;}~Guard(){active=nullptr;watching=nullptr;running=false;}} guard;
    Request job{sys,params,id,hub,dest,context,policy};
    Wide sequence=++l.calls;
    if(!work)work.reset(new(std::nothrow) Search);
    if(!work || !prepare(job,K==0,K==4) || l.errors.load()){++l.declines;return native();}
    bool ok;
    bool checkPlan=false;
#ifdef HEAF_SUPPLY_PREP
    if constexpr(K==4)checkPlan=supply_prep::current && supply_prep::current->auditNative();
#endif
    if(checkPlan || l.tests.load()<32 || l.rows.load()<4096 || sequence%Policy::radiusPeriod==0){
        Replay audit{*work};
        watching=dest;active=&audit;
        native();
        active=nullptr;
        ok=!audit.mismatch && audit.row==work->n && job.matches(*work);
        ++stats.rangeChecks;
        if(ok){l.rows+=work->n;++l.tests;}
    }else{
        job.apply(*work);
        ok=job.matches(*work);
        ++stats.ranges;++l.fast;
    }
    if(!ok){++l.errors;++stats.rangeFaults;} // Never replay after a write.
}
inline const B* __fastcall liveScore(Key a,const B* first,const B* last,Key b) noexcept {
    return balance::job.score(a,first,last,b,&find);
}
inline bool installFind(uintptr_t base) noexcept {
    if(!checkBody(base,0x12b99c0,0x16d5,0xe2fb02d1u))return false;
    // Existing x64 call area. Both keys are zero extended by the caller.
    constexpr B oldLoop[]={15,183,2,59,193,117,14,15,183,66,2,59,68,36,104,15,132,
        41,1,0,0,72,131,194,16,73,59,208,117,226};
    B replacement[]={0x44,0x8b,0x4c,0x24,0x68,0x48,0xb8,0,0,0,0,0,0,0,0,0xff,0xd0,
        0x48,0x8b,0xd0,0x48,0x85,0xd2,0x90,0x0f,0x85,0,0,0,0};
    static_assert(sizeof replacement==sizeof oldLoop);
    const uintptr_t method=reinterpret_cast<uintptr_t>(&liveScore);
    constexpr int jump=0x12baff0-0x12baeb2-sizeof replacement;
    std::memcpy(replacement+7,&method,8);
    std::memcpy(replacement+26,&jump,4);
    return eng::patch::InstallCodeBytesPatch("HOI4_FirstSupplyScore",base+0x12baeb2,oldLoop,replacement,sizeof replacement);
}
} // namespace heaf::radius
