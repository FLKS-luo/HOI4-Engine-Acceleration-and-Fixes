#pragma once
#include <algorithm>
#include <cstdint>

// GER donor policy, executed once on the existing copy of HQ100's candidates.
// No order cancellation, no second world scan, no persistent engine addresses.
// Call under the existing HQ93 session lock. Input order is never changed.
namespace hlym116 {
using Time=unsigned long long;
enum Reason : uint8_t { Other=0, Prior, Unassigned, Conflict, NoLand, LongRoute,
    NonLocal, NewDuty, NoWitness, Surplus, Stand, Approach, Dormant, NoCopy, FloorFull, ColumnFull };
struct Record {
    Time key,army;
    unsigned front,pos,end,steps;
    bool selected{};
    bool operator<(const Record& x)const noexcept{return key<x.key;}
};
struct Frame {
    Record r[4096];
    unsigned n;
    Time tick;
    const Record* find(const Record& x)const noexcept {
        auto p=std::lower_bound(r,r+n,x);
        return p!=r+n && p->key==x.key?p:nullptr;
    }
};
struct Candidate {
    Time army,key;
    unsigned front,place,index,rank;
    bool wasSelected{};
    bool operator<(const Candidate& b)const noexcept {
        if(place!=b.place)return place<b.place;
        if(front!=b.front)return front<b.front;
        if(rank!=b.rank)return rank<b.rank;
        if(wasSelected!=b.wasSelected)return wasSelected;
        return key<b.key;
    }
};
inline Time id(unsigned t,unsigned i)noexcept{return (Time(t)<<32)|i;}
template<unsigned P> struct Policy {
    Frame frames[2];
    unsigned active;
    Candidate sorted[4096];
    // Ambiguous positions (two fronts) cannot act as proof for either front.
    struct Place {unsigned front,count,held,approaching;};
    Place places[P]{};
    unsigned touched[P], touchedN{};
    Place& touch(unsigned i) noexcept {
        auto& p=places[i];
        if(!p.count&&!p.approaching)touched[touchedN++]=i;
        return p;
    }
    void reset() noexcept {frames[0].tick=frames[1].tick=0;active=0;}
    template<class Unit,class Map>
    unsigned select(const Unit* units,unsigned n,uint8_t* votes,uint8_t* reason,
                    Time now,bool emergency,const Map& map) noexcept {
        if(!now||!n||n>4096)return 0;
        if(frames[active].tick>now)reset();
        if(frames[active].tick!=now)active^=1;
        Frame& cur=frames[active];const Frame& old=frames[active^1];
        cur.n=0;cur.tick=now;
        const bool recent=old.tick && now>old.tick && now-old.tick<=36;
        while(touchedN)places[touched[--touchedN]]={};
        unsigned count=0;
        for(unsigned i=0;i<n;++i){
            const auto& x=units[i].r;
            reason[i]=Prior;
            if(!x.type||!x.id){reason[i]=Other;continue;}
            if(!x.armyType||!x.army||!x.front){reason[i]=Unassigned;continue;}
            if(x.flags){reason[i]=Conflict;continue;}
            if(x.province>=P||!map.land(x.province)){reason[i]=NoLand;continue;}
            Record z{id(x.type,x.id),id(x.armyType,x.army),x.front,x.province,x.end,x.steps};
            cur.r[cur.n++]=z;
            if(!x.steps){
                auto& p=touch(x.province);
                if(!p.count)p.front=x.front;
                else if(p.front!=x.front)p.front=0;
                ++p.count;
                if(votes[i]>=2)++p.held;
            }else if(votes[i]>=2 && x.end<P){
                ++touch(x.end).approaching; // in transit is never a garrison
            }
            sorted[count++]={z.army,z.key,x.front,x.steps?x.end:x.province,i,9};
        }
        std::sort(cur.r,cur.r+cur.n);
        for(unsigned i=1;i<cur.n;++i)if(cur.r[i-1].key==cur.r[i].key){
            cur.tick=0;std::fill_n(reason,n,uint8_t(Conflict));return 0;
        }
        for(unsigned i=0;i<count;++i){
            auto& k=sorted[i];const auto& u=units[k.index];const auto& x=u.r;auto& why=reason[k.index];
            if(votes[k.index]!=0)continue; // respect HQ95..108; never recapture Free
            if(x.steps>64){why=LongRoute;continue;}
            if(x.steps && (x.steps<=4||k.place>=P||!map.land(k.place)||x.end==x.province)){
                why=NonLocal;continue; // 1..4 belongs to HQ99
            }
            const auto* last=recent?old.find({k.key}):nullptr;
            // A change of army alone need not break a proven approach on the same front.
            const bool progress=last && x.steps && last->end==x.end &&
                last->steps>x.steps && last->pos!=x.province &&
                map.adjacent(x.province,[&](unsigned v){return v==x.next;});
            // A standing local duty can survive a group rename, never a changed
            // front, switched route, stale report or lost witness. The tie-break
            // remembers a proposal, not an assumption about engine execution.
            const bool stayed=last && last->selected && !last->steps && !x.steps && last->pos==x.province;
            if(!last||last->front!=k.front||(!progress && !stayed && last->army!=k.army)||
               (x.steps ? last->end!=x.end : (last->pos!=x.province && last->end!=x.province))){
                why=NewDuty;continue;
            }
            const auto& p=places[k.place];
            // An unverified or long path needs a shrinking route to an occupied
            // destination; one current land edge does not prove a full route.
            if(x.steps && (!u.land||x.steps>12) &&
               !(progress && p.front==k.front)){
                why=NonLocal;continue;
            }
            bool witness=p.front==k.front && p.count>unsigned(!x.steps);
            if(!witness)witness=map.adjacent(k.place,[&](unsigned a){
                return a<P && places[a].front==k.front;
            });
            if(!witness||(!x.steps&&p.front!=k.front)){why=NoWitness;continue;}
            k.wasSelected=last->selected;
            k.rank=x.steps?(progress?1u:2u):0u;
            why=Surplus;
        }
        std::sort(sorted,sorted+count);
        unsigned kept=0;
        // HQ118: allocate against occupied places, not army-wide shares.
        // No redistribution between distant stacks with identical front IDs.
        for(unsigned h=0;h<count;++h){
            const auto& k=sorted[h];
            if(k.rank==9)continue;
            auto& p=touch(k.place);
            const bool march=k.rank!=0;
            if(march){
                // Credit already protected arrivals and prefer proven progress.
                // Only a large, occupied destination can keep a second column.
                const unsigned slots=(!emergency && p.count>=8 && k.rank==1)?2u:1u;
                if(p.approaching>=slots){reason[k.index]=ColumnFull;continue;}
                ++p.approaching;
            }else{
                const unsigned seats=(p.count*(emergency?1u:2u)+4)/5;
                if(p.held>=seats){reason[k.index]=FloorFull;continue;}
                ++p.held;
            }
            auto* record=std::lower_bound(cur.r,cur.r+cur.n,Record{k.key});
            if(record==cur.r+cur.n||record->key!=k.key)continue;
            record->selected=true;
            votes[k.index]=march?8:7;
            reason[k.index]=march?Approach:Stand;
            ++kept;
        }
        return kept;
    }
};
} // namespace hlym116
