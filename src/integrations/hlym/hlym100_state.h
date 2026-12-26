#pragma once
#include "hlym97.h"
#include "hlym116.h"

// Guarded by hlym93::Guard. No game pointers and no cross-load history.
namespace hlym100 {
using hlym95::U;
inline bool enabled=false,joint=false,handoff=false,continuity=false;
inline hlym116::Policy<hlym97::provinces> formation{};
inline std::atomic<U> empty108{},near108{},kept108{},cut108{},arrived108{};
inline std::atomic<U> backupProposed170{},backupObserved170{};
inline std::atomic<U> eligible107{},repeat107{},proposed107{},cut107{},observed107{};
inline std::atomic<U> runs{},seeds{},lost{},relay{},march{},incoming{},cuts{},skipped{};
struct Report {
    U stamp;
    unsigned target;
    unsigned arrivals,held,leaving,links,approaches; uint16_t targets[8];
};
inline Report previous[hlym97::states]{};
// Same guard as previous[]. A state contributes at most once per pass.
inline unsigned activeReports{};
inline uint16_t reportIds[hlym97::states]{};
inline bool listed[hlym97::states]{};
inline Report& touchReport(unsigned s) noexcept {
    if(!listed[s]){
        listed[s]=true;
        reportIds[activeReports++]=uint16_t(s);
    }
    return previous[s];
}
inline void resetReports() noexcept {
    while(activeReports){
        const unsigned s=reportIds[--activeReports];
        previous[s]={};
        listed[s]=false;
    }
}
inline std::atomic<U> handovers{};
struct History {
    U key,seen,ordered,grace,lastLong,protectedAt;
    unsigned lastEnd,remaining,front,expected; U expectAt,renewed;
    unsigned backupEnd; U backupAt;
};
inline History history[16384]{};
inline void clear() noexcept {
    formation.reset();
    std::memset(history,0,sizeof(history));
    resetReports();
}
inline History* find(U key,U now) noexcept {
    // Linear probing, never substitute a different unit on collision.
    unsigned bucket=unsigned((key*11400714819323198485ull)>>50);
    History* open=nullptr;
    for(unsigned j=0;j<32;++j){
        auto& h=history[(bucket+j)&16383];
        if(h.key==key&&hlym95::recent(h.seen,now,79))return &h;
        if(!open&&!hlym95::recent(h.seen,now,79))open=&h;
        if(!h.key)break; // Only whole-session reset clears keys.
    }
    if(open){*open={};open->key=key;}
    return open;
}
inline unsigned unique(const hlym97::Board& b,unsigned sid) noexcept {
    auto i=b.first[sid];
    return i&&!b.pairs[i].next&&b.pairs[i].to!=sid?b.pairs[i].to:0;
}
inline bool report(const hlym97::Board& b,int sid,U now,int cmd) noexcept {
    if(!enabled||!hlym97::accepting||!b.local100||b.stamp!=now||sid<=0||
       sid>=int(hlym97::states)||b.changed[sid])return false;
    auto& r=previous[sid];
    if(b.joint107&&joint&&cmd!=9325){
        if(!r.links||r.links>8||!hlym95::recent(r.stamp,now,26))return false;
        unsigned count=0;
        for(auto j=b.first[sid];j;j=b.pairs[j].next)++count;
        if(count!=r.links)return false;
        for(unsigned i=0;i<count;++i)if(!b.has(sid,r.targets[i]))return false;
        if(cmd==9331)return b.handoff108&&handoff&&r.approaches>0;
        if(cmd==9328)return r.leaving>=2;
        if(cmd==9329)return r.leaving>=4;
        return cmd==9326&&r.held>0;
    }
    if(cmd!=9325&&cmd!=9326)return false;
    if(!r.target||!hlym95::recent(r.stamp,now,26)||unique(b,sid)!=r.target)return false;
    // A previous batch is evidence of intent only, never credit as arrived strength.
    return cmd==9325?r.arrivals>=2:r.held>0;
}
}
