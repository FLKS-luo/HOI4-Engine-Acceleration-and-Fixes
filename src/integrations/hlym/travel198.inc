// Pre-hour only: no game pointers or write access. Sample completed origin,
// and prefer observed through-routes over graph distance when available.
namespace travel198 {
struct Edge {U a{},b{},time{},stamp{},count{};};
struct Motion {uintptr_t id{};U from{},next{},since{},last{},goal{},begin{},origin{};};
inline Edge times[8192]{},journeys[4096]{};
inline Motion track[8192]{};
inline U date{},epoch{},owner{},completed{},scored{},known{};
inline void start(U e,U t,U who){
 if(epoch!=e||date+1!=t||owner!=who){
    std::memset(times,0,sizeof times);std::memset(journeys,0,sizeof journeys);
    std::memset(track,0,sizeof track);
 }
 date=t;epoch=e;owner=who;completed=scored=known=0;
}
template<size_t N> inline Edge& cell(Edge (&table)[N],U a,U b){
 return table[((a*2654435761u)^(b*2246822519u))&(N-1)];
}
inline U get(const Edge& e,U a,U b){
 return e.a==a&&e.b==b&&date-e.stamp<=72?e.time:0;
}
inline void add(Edge& e,U a,U b,U duration){
 if(!duration||duration>96||a==b)return;
 if(get(e,a,b))e={a,b,(e.time+duration+1)/2,date,e.count+1};
 else e={a,b,duration,date,1};
}
inline void observe(uintptr_t id,U pos,U next,U goal,U n){
 if(!id)return;
 auto& t=track[(U(id)*2246822519u+U(id>>32)*2654435761u)&8191];
 if(t.id!=id||t.last+1!=date)t={};
 if(t.next&&t.next==pos&&pos!=t.from){
    add(cell(times,t.from,pos),t.from,pos,date-t.since);++completed;
    if(t.goal==pos&&t.begin){
       add(cell(journeys,t.origin,pos),t.origin,pos,date-t.begin);
    }
 }
 if(!next||next==pos||!goal||n>16){t={};return;}
 if(t.from!=pos||t.next!=next)t.since=date;
 if(t.goal!=goal||!t.begin){t.begin=date;t.origin=pos;}
 t.id=id;t.last=date;t.from=pos;t.next=next;t.goal=goal;
}
inline U cost(U src,U via,U dst,U& evidence){
 ++scored;evidence=0;
 auto full=get(cell(journeys,src,dst),src,dst);
 if(full){++known;evidence=3;return full;}
 auto leg=[&](U a,U b){
    U q=get(cell(times,a,b),a,b);if(q)++evidence;
    return q?q:8u;
 };
 U score=leg(src,via?via:dst);if(via)score+=leg(via,dst);
 if(evidence)++known;
 return score;
}
}

