#pragma once
#include "hlym99.h"
#include "hlym100_state.h"

namespace hlym100 {
using Row=hlym98::Row;
constexpr unsigned P=hlym97::provinces, depth=5;
struct Unit {Row r; bool land,sampled;};
struct Cell {
    unsigned root,anchor;
    uint16_t pending,defenders;
    uint8_t distance,used;
    bool occupied,covered108;
    uint16_t best108,eligible108;
    // Two independent, short approaches to the same live destination
    // establish a moving column even if nobody is stationary yet.
    unsigned column,lead,trail;
    uint16_t columnCount,trailUse;
    unsigned contactPlusOne;
};
struct Grid {
    // One collection, one board. Old cells are inaccessible after reset.
    struct LocalCells {
        Cell values[P];
        uint64_t touched[(P+63)/64];
        Cell& operator[](unsigned p) noexcept {
            auto& bits=touched[p/64];
            const uint64_t bit=uint64_t(1)<<(p%64);
            if(!(bits&bit)){ values[p]={}; bits|=bit; }
            return values[p];
        }
    } cells;
    void reset() noexcept { tail=0;std::memset(cells.touched,0,sizeof cells.touched); }
    uint16_t queue[P];
    unsigned tail;
    void add(unsigned pos,unsigned front,unsigned anchor,unsigned d) noexcept {
        auto& c=cells[pos];
        if(c.anchor)return;
        c.anchor=anchor;c.root=front;c.distance=uint8_t(d);
        queue[tail++]=uint16_t(pos);
    }
};
// All scratch access below is serialized. Read the game BEFORE acquiring the
// guard, so a failed read in the existing SEH wrapper cannot strand the lock.
inline Grid grid{};
// sid is always derived from the same map and pid in this collection.
inline unsigned contact(const hlym97::Board& b,unsigned p,unsigned state,const unsigned short* map,size_t size) noexcept {
    auto& value=grid.cells[p].contactPlusOne;
    if(!value)value=1+hlym97::place(b,p,state,map,size);
    return value-1;
}
inline thread_local Unit rows[4096]{};
inline unsigned sid(const unsigned short* map,size_t size,unsigned p) noexcept {
    return p&&p<P&&p<size&&map[p]<hlym97::states?map[p]:0;
}
inline bool corridor(const hlym97::Board& b,unsigned s) noexcept {
    return s && (b.rear[s]||(b.first[s]&&!b.has(s,s)));
}
inline bool valid(const Row& r) noexcept {
    return r.id&&r.province&&r.province<P&&r.army&&!(r.flags&~hlym98::Fighting);
}
// HQ107. Runs inside the existing simulation-generation guard, before history
// advances. One sort of actual short German marches; no extra world scan.
struct Column {
    unsigned front,state,end,index;
    bool returning;
    bool operator<(const Column& v) const noexcept {
        if(front!=v.front)return front<v.front;
        if(state!=v.state)return state<v.state;
        if(end!=v.end)return end<v.end;
        return index<v.index;
    }
};
inline Column columns[4096];
inline unsigned priority[4096];
inline unsigned protect(const Unit* units,unsigned n,uint8_t* votes,const hlym97::Board& b,
                        U now,const unsigned short* map,size_t size) noexcept {
    unsigned count=0,kept=0;
    for(unsigned i=0;i<n;++i){
        const auto& r=units[i].r;
        if(!valid(r)||!r.front||r.flags||!r.steps||!r.end||r.end==r.province)continue;
        unsigned from=sid(map,size,r.province),to=sid(map,size,r.end);
        if(!from||!to)continue;
        auto h=find((U(r.type)<<32)|r.id,now);
        if(!h)continue;
        if(!h->seen)h->seen=now; // reserve the slot before the history pass
        if(r.steps>=20){
            if(from==to||!hlym99::step(r.province,r.next)||!hlym99::land(r.end))continue;
            // Do not reserve twice for the same stationary long path.
            if(b.first[from]&&(!b.handoff108||h->seen>=now||
                h->lastEnd!=r.end||h->remaining>r.steps))++touchReport(from).leaving;
            h->lastLong=now;continue;
        }
        if(!units[i].land||r.steps>12||r.steps<5||votes[i]!=hlym95::Pass)continue;
        // A stalled march cannot keep reserving the same place. A fresh
        // destination alone does not justify moving an unrelated column.
        if(h->seen&&h->seen<now&&h->lastEnd==r.end&&h->remaining<=r.steps)continue;
        if(hlym95::recent(h->protectedAt,now,20))continue;
        columns[count++]={r.front,to,r.end,i,hlym95::recent(h->lastLong,now,52)};
    }
    std::sort(columns,columns+count);
    unsigned considered=0,reversals=0;
    for(unsigned i=0,j;i<count;i=j){
        const auto& group=columns[i];
        j=i+1;
        while(j<count&&columns[j].state==group.state&&columns[j].front==group.front)++j;
        if(j-i<3)continue;
        unsigned used=0;
        for(unsigned a=i,e;a<j;a=e){
            e=a+1;
            while(e<j&&columns[e].end==columns[a].end)++e;
            const auto& dest=grid.cells[columns[a].end];
            const bool local=b.first[group.state]||b.rear[group.state]||
                (dest.anchor&&dest.root==group.front&&dest.distance<=1);
            for(unsigned k=a;k<e;++k){
                const auto& c=columns[k];
                // Outside the published ring require a dense same-tile
                // destination AND a local-to-long-to-local change of plan.
                if(!local&&!(e-a>=3&&c.returning))continue;
                if(!c.returning&&e-a<3&&!(dest.anchor&&dest.root==group.front&&dest.distance<=1))continue;
                priority[used++]=k;
            }
        }
        if(used<2)continue;
        considered+=used;
        std::sort(priority,priority+used,[&](unsigned x,unsigned y){
            const auto& a=columns[x];const auto& d=columns[y];
            if(a.returning!=d.returning)return a.returning;
            const auto& r=units[a.index].r;const auto& s=units[d.index].r;
            if(r.steps!=s.steps)return r.steps<s.steps;
            return r.id<s.id;
        });
        // No group-wide freeze. Leave at least a third open, even on a reversal.
        const unsigned quota=used*2/3;
        for(unsigned k=0;k<quota;++k){
            const auto& c=columns[priority[k]];const auto& r=units[c.index].r;
            auto h=find((U(r.type)<<32)|r.id,now);
            if(!h||h->protectedAt==now)continue;
            h->protectedAt=now;
            votes[c.index]=hlym95::Transit;
            ++kept;reversals+=c.returning;
        }
    }
    eligible107+=considered;repeat107+=reversals;proposed107+=kept;
    return kept;
}
// Keep already-issued local approaches to uncovered seats. A seat is
// a real border province, not every province in a partial or occupied state.
// The collection is a sample, not a census. Never infer a vacant route from
// an absent unit alone. No new orders, writes to units, or global path search.
inline unsigned cover(const Unit* us,unsigned n,uint8_t* votes,const hlym97::Board& b,
                      U now,const unsigned short* map,size_t size) noexcept {
    unsigned open=0,nearCount=0,held=0,arrived=0;
    uint16_t seats[4096];
    uint8_t budget[hlym97::states]{};
    for(unsigned i=0;i<n;++i){
        const auto& u=us[i];const auto& r=u.r;
        if(!valid(r))continue;
        const auto key=(U(r.type)<<32)|r.id;
        auto h=find(key,now);
        if(!h)continue;
        if(h->backupEnd){
            const bool live=hlym95::recent(h->backupAt,now,50);
            if(live && r.province==h->backupEnd)++backupObserved170;
            if(!live || r.province==h->backupEnd || r.end!=h->backupEnd)h->backupEnd=0;
        }
        if(h->expected){
            if(hlym95::recent(h->expectAt,now,50)&&r.province==h->expected)++arrived;
            if(r.end!=h->expected||r.province==h->expected||!hlym95::recent(h->expectAt,now,50))
                h->expected=0;
        }
        if(!u.land||!r.front||r.flags||!r.steps||r.steps>8||!r.end||r.end>=P||r.end==r.province)continue;
        const unsigned s=sid(map,size,r.end),origin=sid(map,size,r.province);
        if(!s||!origin||!b.first[s]||grid.cells[r.end].occupied)continue;
        unsigned seat=r.end;
        if(contact(b,r.end,s,map,size)!=r.end){
            // Accept a follower arriving one tile behind a real crossing,
            // not a guessed crossing inside a mixed state. Its final tile
            // must be in the source state. Do not pull from that line.
            if(origin==s||b.has(s,s))continue;
            seat=0;
            for(auto k=geo120::get().offsets[r.end];k<geo120::get().offsets[r.end+1];++k){
                const unsigned q=geo120::get().neighbors[k];
                if(sid(map,size,q)!=s||grid.cells[q].occupied||!hlym99::step(r.end,q))continue;
                if(contact(b,q,s,map,size)==q){seat=q;break;}
            }
            if(!seat)continue;
        }
        if(h->seen&&h->seen<now&&h->lastEnd==r.end&&h->remaining<=r.steps)continue;
        auto& c=grid.cells[seat];
        if(!c.best108)seats[open++]=uint16_t(seat);
        if(!c.best108||unsigned(us[c.best108-1].r.end!=seat)*9+us[c.best108-1].r.steps>
           unsigned(r.end!=seat)*9+r.steps)c.best108=uint16_t(i+1);
        if(votes[i]!=hlym95::Pass)c.covered108=true;
        // A direct approach may be faster but ineligible. Never promote a
        // follower to stand in for a march that actually reaches this seat.
        if(!c.covered108 && seat==r.end &&
           (!c.eligible108 || us[c.eligible108-1].r.steps>r.steps) &&
           !hlym95::recent(h->protectedAt,now,20) &&
           !contact(b,r.province,origin,map,size))
            c.eligible108=uint16_t(i+1);
        if(origin!=s)++touchReport(s).approaches;
        ++nearCount;
    }
    unsigned backups=0;
    for(unsigned j=0;j<open;++j){
        const auto& c=grid.cells[seats[j]];
        unsigned i=c.best108-1;
        const auto& r=us[i].r;
        auto h=find((U(r.type)<<32)|r.id,now);
        if(!h)continue;
        h->expected=r.end;h->expectAt=now;
        const auto s=sid(map,size,r.end),origin=sid(map,size,r.province);
        // Never protect a departure from an existing contact, nor more
        // than one per seat, two per state and 24 per collection.
        if(c.covered108||budget[s]>=2||held>=24)continue;
        if(hlym95::recent(h->protectedAt,now,20)||contact(b,r.province,origin,map,size)){
            if(c.eligible108 && c.eligible108!=c.best108)
                seats[backups++]=c.eligible108-1;
            continue;
        }
        votes[i]=hlym95::Transit;h->protectedAt=now;
        ++budget[s];++held;
    }
    // Consume only spare capacity after all original decisions. The compact
    // list reused above never writes beyond the current read position.
    for(unsigned j=0;j<backups && held<24;++j){
        const unsigned i=seats[j];
        const auto& r=us[i].r;
        const auto s=sid(map,size,r.end);
        if(budget[s]>=2||votes[i]!=hlym95::Pass)continue;
        auto h=find((U(r.type)<<32)|r.id,now);
        if(!h||hlym95::recent(h->protectedAt,now,20))continue;
        // A new key otherwise expires before evaluate's history pass.
        if(!h->seen)h->seen=now;
        h->backupEnd=r.end;h->backupAt=now;h->protectedAt=now;
        ++backupProposed170;
        votes[i]=hlym95::Transit;
        ++budget[s];++held;
    }
    empty108+=open;near108+=nearCount;kept108+=held;arrived108+=arrived;
    return held;
}
inline unsigned evaluate(const Unit* units,unsigned count,uint8_t* votes,const hlym97::Board& b,
                         U now,const unsigned short* map,size_t size,unsigned* extra=nullptr,unsigned* added108=nullptr) noexcept {
    grid.reset();
    resetReports();
    auto& cell=grid.cells;
    for(unsigned i=0;i<count;++i){
        const auto& r=units[i].r;
        if(!valid(r))continue;
        unsigned s=sid(map,size,r.province);
        if(!s)continue;
        cell[r.province].occupied=true;
        if(!r.front||r.steps||!b.first[s])continue;
        // Mixed states are NOT entire contact lines. Only use confirmed fights
        // there, not the state-level fallback used by the static floor.
        const auto place=contact(b,r.province,s,map,size);
        if((place&&place<P)||(r.flags&hlym98::Fighting)){
            grid.add(r.province,r.front,r.province,0);
            ++cell[r.province].defenders;
        }
    }
    const unsigned start=grid.tail;
    // Walk only a bounded ring of the published friendly corridor. Elsewhere
    // a German physically present is necessary even for an intermediate cell.
    // Approaches, columns and renewal only distinguish distances 0 and 1.
    // A missing source outside ring 1 is farther than either. Keep the FIFO
    // cursor at the next untouched vertex; finish its entire neighbor list
    // before suspending so that equal-distance anchors keep their old order.
    unsigned cursor=0;
    const auto advance=[&](unsigned limit,unsigned wanted) noexcept {
        while(cursor<grid.tail){
            const unsigned p=grid.queue[cursor];auto& c=cell[p];
            if(c.distance>=limit)break;
            ++cursor;
            for(auto j=geo120::get().offsets[p];j<geo120::get().offsets[p+1];++j){
                unsigned n=geo120::get().neighbors[j];
                if(!n||n>=P||cell[n].anchor)continue;
                unsigned s=sid(map,size,n);
                if(s&&(corridor(b,s)||cell[n].occupied))grid.add(n,c.root,c.anchor,c.distance+1);
            }
            if(wanted&&cell[wanted].anchor)break;
        }
    };
    advance(1,0);
    // Only actual marches, not pathfinding probes. Never project a virtual
    // line through the interior of a contested state.
    for(unsigned i=0;i<count;++i){
        const auto& r=units[i].r;
        if(!valid(r)||!r.front||r.flags||!units[i].land||r.steps<1||r.steps>8||
           !r.end||r.end>=P||r.province==r.end)continue;
        auto source=sid(map,size,r.province),target=sid(map,size,r.end);
        if(!source||!target||!b.first[source]||
           !(b.has(source,target)||b.has(target,target)))continue;
        auto& dest=cell[r.end];
        if(!dest.column){dest.column=r.front;dest.lead=r.id;dest.columnCount=1;}
        else if(dest.column==r.front&&dest.lead!=r.id)++dest.columnCount;
    }
    unsigned a=0,m=0,l=0,disconnected=0;
    for(unsigned i=0;i<count;++i){
        const auto& r=units[i].r;
        if(!valid(r)||!r.front||r.flags||!units[i].land||!r.steps||r.end>=P||!r.end)continue;
        const auto& end=cell[r.end];
        auto& src=cell[r.province];
        const auto origin=sid(map,size,r.province),target=sid(map,size,r.end);
        const bool column=r.steps<=8&&end.columnCount>=2&&end.column==r.front&&
            origin&&target&&b.first[origin]&&(b.has(origin,target)||b.has(target,target));
        const auto s=sid(map,size,end.anchor);
        const bool approaching=end.anchor&&end.distance<=1&&end.root==r.front&&
            (!src.anchor||src.distance>end.distance)&&s&&target==s;
        if(!approaching&&!column)continue;
        auto h=find((U(r.type)<<32)|r.id,now);
        if(!h)continue;
        const bool stalled=h->seen&&h->seen<now&&h->lastEnd==r.end&&h->remaining<=r.steps;
        if(stalled)continue;
        if(column&&r.steps>=2)src.trail=r.end;
        auto& anchor=cell[approaching?end.anchor:r.end];
        ++anchor.pending;
        if(approaching&&origin!=s&&origin&&r.steps<=8){
            ++touchReport(s).arrivals;++a;
        }
        // HQ99 owns 1..4. Extend to the first two demonstrably local
        // approaches per occupied front seat. Never protect 70-step orders.
        if(votes[i]==hlym95::Pass&&r.steps>4&&r.steps<=12&&anchor.pending<=2){
            votes[i]=hlym95::Transit;++m;
        }
    }
    const bool jointMode=joint&&b.joint107;
    const unsigned incremental=jointMode?protect(units,count,votes,b,now,map,size):0;
    const unsigned fill=jointMode&&handoff&&b.handoff108?cover(units,count,votes,b,now,map,size):0;
    if(added108)*added108=fill;
    // A recently orphaned local unit gets at most ONE extra allocation wave,
    // not a permanent lock. Leave the rest available for immediate assignment.
    for(unsigned i=0;i<count;++i){
        const auto& r=units[i].r;
        if(!valid(r))continue;
        auto h=find((U(r.type)<<32)|r.id,now);
        if(!h)continue;
        if(r.front){h->ordered=now;h->front=r.front;}
        h->seen=now;h->lastEnd=r.end;h->remaining=r.steps;
        if(r.front||r.flags||votes[i]>=hlym95::Battle||!hlym95::recent(h->ordered,now,79))continue;
        ++disconnected;
        const auto& c=cell[r.province];
        // The engine may run several collection passes in a single hour.
        // A deleted order is not proof the local fight is over. Require an
        // actual nearby anchor, an uncovered sector and a stationary unit.
        if(air111::ready(now)&&jointMode&&c.anchor&&c.distance<=1&&!r.steps&&
           !hlym95::recent(landing110::crisis,now+1,28)&&hlym95::recent(h->ordered,now,30)&&
           h->grace>=h->ordered&&hlym95::recent(h->grace,now,26)&&h->renewed<h->ordered){
            auto& seat=cell[c.anchor];const unsigned state=sid(map,size,c.anchor);
            if(state&&seat.defenders==1&&!seat.pending&&!seat.used&&previous[state].held<2&&l<24){
                ++seat.used;++touchReport(state).held;h->renewed=now;votes[i]=hlym95::Anchor;++l;++handovers;continue;
            }
        }
        if(hlym95::recent(h->grace,now,79)||h->ordered<=h->grace)continue;
        // Pick up a stationary follower at the column's actual location.
        // Only one for that destination; the others can immediately rejoin.
        if(!r.steps&&c.trail&&cell[c.trail].trailUse==0){
            ++cell[c.trail].trailUse;
            ++touchReport(sid(map,size,r.province)).held;
            h->grace=now;votes[i]=hlym95::Anchor;++l;continue;
        }
        if(r.steps&&(!units[i].land||r.steps>4||!r.end||r.end>=P))continue;
        // Only an eligible disconnected unit can consume a deeper label.
        // On discovery of distance d all labels strictly closer are final.
        if(!c.anchor)advance(depth,r.province);
        if(!c.anchor)continue;
        if(r.steps&&(cell[r.end].anchor!=c.anchor||cell[r.end].distance>=c.distance))continue;
        auto& anchor=cell[c.anchor];
        const unsigned s=sid(map,size,c.anchor);
        const unsigned quota=(b.changed[s]||anchor.defenders==1)?2u:1u;
        if(unsigned(anchor.pending)+anchor.used>=quota)continue;
        ++anchor.used;++touchReport(s).held;
        h->grace=now;votes[i]=hlym95::Anchor;++l;
    }
    for(unsigned index=0;index<activeReports;++index){
        const unsigned s=reportIds[index];
        if(!s)continue;
        if(jointMode){
            auto& rep=previous[s];
            for(auto j=b.first[s];j;j=b.pairs[j].next){
                if(rep.links==8){rep.links=0;break;}
                rep.targets[rep.links++]=b.pairs[j].to;
            }
            observed107+=rep.leaving;
        }
        previous[s].stamp=now;previous[s].target=unique(b,s);
    }
    ++runs;seeds+=start;lost+=disconnected;relay+=l;march+=m;incoming+=a;
    if(extra)*extra=incremental;
    return l+m+incremental+fill;
}
struct LandMap {
    bool land(unsigned p)const noexcept{return hlym99::land(p);}
    template<class F> bool adjacent(unsigned p,F test)const noexcept {
        for(unsigned j=geo120::get().offsets[p];j<geo120::get().offsets[p+1];++j)
            if(test(geo120::get().neighbors[j]))return true;
        return false;
    }
};
#include "hq119_local.inc"
inline unsigned collect(const hlym95::List& list,uint8_t* votes,const hlym97::Board& b,
                        U revision,U now,const unsigned short* map,size_t size,unsigned& added,unsigned* added108,unsigned& regional,uint8_t* why) noexcept {
    for(int i=0;i<list.n;++i){
        auto u=list.items[i].unit;auto& x=rows[i];x.land=false;
        if(!x.sampled)x.r={};
        if(hlym95::field<unsigned>(u,0x1e0)!=hlym95::field<unsigned>(u,0x1d8))continue;
        if(!x.sampled&&!hlym98::read(u,x.r)){++skipped;return 0;}
        const auto& r=x.r;
        if(!valid(r)||!r.steps||r.steps>12||r.flags)continue;
        const auto path=hlym95::field<const unsigned*>(u,0x200);
        unsigned last=r.province;
        x.land=true;
        for(unsigned k=0;k<r.steps;++k){
            if(!hlym99::step(last,path[k])){x.land=false;break;}
            last=path[k];
        }
    }
    hlym93::Guard guard;
    if(revision!=hlym97::sequence.load(std::memory_order_acquire)){++skipped;return 0;}
    const unsigned prior=b.count?evaluate(rows,unsigned(list.n),votes,b,now,map,size,&added,added108):0;
    if(continuity && hlym95::mode(now)==2){
        const bool urgent=!b.joint107||hlym95::recent(landing110::crisis,now+1,28);
        regional=formation.select(rows,unsigned(list.n),votes,why,now,urgent,LandMap{});
        if(formation.frames[formation.active].tick==now&&b.joint107)
            regional+=sustain(rows,unsigned(list.n),votes,why,now,urgent);
    }
    return prior;
}
}
