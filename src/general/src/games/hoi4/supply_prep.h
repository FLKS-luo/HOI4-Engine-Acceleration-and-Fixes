#pragma once
#include "supply_radius.h"

// A previous batch predicts only the order of numeric requests. No old answer,
// game pointer or map read crosses the batch boundary. One helper may prepare
// the next requests; the thread executing the game always owns the writes.
namespace heaf::supply_prep {
using namespace heaf::radius;
constexpr unsigned window=16, capacity=640, maxLinks=16;
struct Input {
    int origin;
    I initial,step,growth,discount,extra;
    bool operator==(const Input&) const =default;
};
struct Node {
    I scale,share;
    uint16_t to[maxLinks],surcharge;
    B count;
};
struct Snapshot {
    Node nodes[65536];
    I factors[256];
    // Permission and links are published independently, once per batch.
    // The owner drains the callback before starting another generation.
    std::atomic<Key> stamp[65536]{},levels{};
    Key generation{};
    void reset() {
        if(!(generation+=8)){
            for(auto& s:stamp)s.store(0,std::memory_order_relaxed);
            generation=8;
        }
        levels.store(0,std::memory_order_relaxed);
    }
    Key state(int i) const {
        Key v=stamp[i].load(std::memory_order_acquire);
        return v>=generation?v:generation;
    }
};
template<class M> struct Capture {
    M& src; Snapshot& copy; I discount,extra;
    bool valid(int i) const {return unsigned(i)<65536 && src.valid(i);}
    bool permit(int i) {
        bool allowed=src.permit(i);
        Key v=copy.state(i);
        if(!(v&3))copy.stamp[i].store(v|(allowed?2:1),std::memory_order_release);
        return allowed;
    }
    bool gather(int i,Search& s){return src.gather(i,s);}
    bool factor(int d,I& v) {
        if(!src.factor(d,v))return false;
        if(unsigned(d)>copy.levels.load(std::memory_order_relaxed)){
            copy.factors[d]=v;
            copy.levels.store(d,std::memory_order_release);
        }
        return true;
    }
    auto links(int i) {
        auto edges=src.links(i);
        Key v=copy.state(i);
        if((v&4) || !edges.ok || unsigned(edges.count)>maxLinks)return edges;
        auto& n=copy.nodes[i];
        n.count=B(edges.count);n.surcharge=0;n.scale=edges.scale;n.share=edges.share;
        for(int j=0;j<edges.count;++j){
            auto link=edges.get(j);
            if(unsigned(link.to)>=65536)return edges;
            n.to[j]=uint16_t(link.to);
            n.surcharge|=uint16_t(unsigned(link.surcharge)<<j);
        }
        copy.stamp[i].store(v|4,std::memory_order_release);
        return edges;
    }
};
struct Frozen {
    const Snapshot& graph; I discount,extra;
    bool valid(int i) const {return unsigned(i)<65536 && (graph.state(i)&3);}
    bool permit(int i) const {return (graph.state(i)&2)!=0;}
    bool gather(int,Search&) const {return true;} // replayed live by the owner
    bool factor(int d,I& v) const {
        if(unsigned(d)>graph.levels.load(std::memory_order_acquire))return false;
        v=graph.factors[d];return true;
    }
    struct Edges {
        const Node* node;int count;bool ok;I scale,share;
        struct Link {int to;bool surcharge;};
        Link get(int j) const {return {node->to[j],bool((node->surcharge>>j)&1u)};}
    };
    Edges links(int i) const {
        if(!(graph.state(i)&4))return {};
        auto& n=graph.nodes[i];
        return {&n,n.count,true,n.scale,n.share};
    }
};
struct Proposal {
    std::atomic<bool> ready{};
    int count,levels;
    Output rows[8192];
    void compute(Search& s,const Snapshot& graph,const Input& k) {
        Frozen view{graph,k.discount,k.extra};
        s.clear(0);
        if(!s.expand(view,k.origin,k.initial,k.step,k.growth))return;
        count=s.n;levels=s.levels;
        std::memcpy(rows,s.output,count*sizeof(Output));
        ready.store(true,std::memory_order_release);
    }
    // Recheck every input read by expansion, including rejected neighbors,
    // in the current world. Rebuild motor edits before publishing any row.
    template<class M> bool validate(M& m,Search& s,const Snapshot& graph) const {
        for(int d=1;d<=levels;++d){
            I f;
            if(!m.factor(d,f) || f!=graph.factors[d])return false;
        }
        auto check=[&](int id){
            if(s.status[id]==s.generation)return true;
            if(!m.valid(id) || m.permit(id)!=bool(graph.state(id)&2))return false;
            s.status[id]=s.generation;
            return true;
        };
        for(int i=0;i<count;++i){
            int id=rows[i].id;
            if(!check(id) || !m.gather(id,s))return false;
            s.stop[i]=static_cast<unsigned short>(s.changes);
            const auto& n=graph.nodes[id];
            auto edges=m.links(id);
            if(!edges.ok || edges.count!=n.count || edges.scale!=n.scale || edges.share!=n.share)return false;
            for(int j=0;j<edges.count;++j){
                auto link=edges.get(j);
                if(link.to!=n.to[j] || unsigned(link.surcharge)!=((n.surcharge>>j)&1u) || !check(link.to))return false;
            }
        }
        std::memcpy(s.output,rows,sizeof(Output)*count);
        s.n=count;s.levels=levels;
        return true;
    }
};
struct Bank {
    Snapshot graph;
    Input previous[capacity],next[capacity];
    unsigned size{};
    uint64_t accepted{};
    Search scratch;
    Proposal plans[window];
    std::atomic<unsigned> consumed{};
    std::atomic<bool> done{};
    unsigned begin{},end{};
    static void CALLBACK run(PTP_CALLBACK_INSTANCE,void* context,PTP_WORK) noexcept {
        auto& b=*static_cast<Bank*>(context);
        for(unsigned i=b.begin;i<b.end;++i){
            if(i>=b.consumed.load(std::memory_order_acquire))
                b.plans[i-b.begin].compute(b.scratch,b.graph,b.previous[i]);
        }
        b.done.store(true,std::memory_order_release);
    }
    void submit(PTP_WORK job,unsigned start) {
        begin=start;end=(std::min)(size,start+window);
        consumed.store(start);done.store(false);
        for(unsigned i=0;i<end-begin;++i)plans[i].ready.store(false);
        SubmitThreadpoolWork(job);
    }
};
struct Cache {
    std::unique_ptr<Bank> bank;
    uint64_t session{},tick{};
    int country{-1};
};
inline Cache cache;
inline std::atomic_flag gate=ATOMIC_FLAG_INIT;
inline Count accepted{},rejected{},checks{},faults{};
struct Task;
inline thread_local Task* current{};
struct Task {
    Task* outer=current;
    Bank* bank{};
    PTP_WORK job{};
    uint64_t tick;
    int country;
    unsigned calls{},cursor{};
    bool acquired{},live{},stale{},published{};
    Task(int slot,int key):tick(currentTick.load()),country(key) {
        current=this;
        if(outer || slot!=0 || key<0 || !tick || faults.load())stale=true;
    }
    Task(const Task&)=delete;
    void acquire() {
        if(gate.test_and_set(std::memory_order_acquire))return;
        acquired=true;
        uint64_t session=stats.session.load();
        bool same=cache.country==country && cache.session==session &&
                  tick>cache.tick && tick-cache.tick<=8;
        cache.session=session;cache.tick=tick;cache.country=country;
        if(!cache.bank)cache.bank.reset(new(std::nothrow) Bank);
        bank=cache.bank.get();
        if(!bank)return;
        if(!same){bank->size=0;bank->accepted=0;}
        if(bank->size<96)return;
        bank->graph.reset();
        job=CreateThreadpoolWork(Bank::run,bank,nullptr);
    }
    void drain() {
        WaitForThreadpoolWorkCallbacks(job,TRUE);
        live=false;
    }
    ~Task() {
        current=outer;
        if(live){bank->consumed.store(capacity);drain();}
        if(job)CloseThreadpoolWork(job);
        if(bank){
            bank->size=(std::min)(calls,capacity);
            std::memcpy(bank->previous,bank->next,bank->size*sizeof(Input));
        }
        if(acquired)gate.clear(std::memory_order_release);
    }
    // Never wait for a prediction to become ready. Join only completed
    // windows before reusing their storage, or cancel and drain at teardown.
    Proposal* take(const Input& k) {
        unsigned i=cursor;
        while(i<bank->size && !(bank->previous[i]==k))++i;
        if(i==bank->size)return nullptr;
        cursor=i+1;
        if(live && i>=bank->end){
            bank->consumed.store(cursor);
            if(!bank->done.load(std::memory_order_acquire))return nullptr;
            drain();
        }
        if(!live){
            if(cursor<bank->size){bank->submit(job,cursor);live=true;}
            return nullptr;
        }
        bank->consumed.store(cursor,std::memory_order_release);
        auto& plan=bank->plans[i-bank->begin];
        return plan.ready.load(std::memory_order_acquire)?&plan:nullptr;
    }
    bool auditNative() const {
        return published && (bank->accepted<=8 || bank->accepted%128==0);
    }
    template<class M> bool solve(M& m,Search& s,const Input& k,int room) {
        published=false;
        auto serialSolve=[&](){return s.expand(m,k.origin,k.initial,k.step,k.growth);};
        if(stale || faults.load() || tick!=currentTick.load())return serialSolve();
        if(!calls)acquire();
        if(!bank || calls>=capacity || cache.session!=stats.session.load())return serialSolve();
        bank->next[calls++]=k;
        if(!job)return serialSolve();
        auto* plan=take(k);
        if(!plan){
            Capture<M> capture{m,bank->graph,k.discount,k.extra};
            return s.expand(capture,k.origin,k.initial,k.step,k.growth);
        }
        if(!plan->validate(m,s,bank->graph)){
            ++rejected;stale=true;s.clear(room);return serialSolve();
        }
        if(bank->accepted<16 || bank->accepted%64==0){
            static thread_local std::unique_ptr<Search> shadow;
            if(!shadow)shadow.reset(new(std::nothrow) Search);
            if(!shadow){s.clear(room);return serialSolve();}
            ++checks;
            shadow->clear(room);
            if(!shadow->expand(m,k.origin,k.initial,k.step,k.growth) ||
               shadow->n!=s.n || shadow->changes!=s.changes || shadow->keys!=s.keys ||
               std::memcmp(shadow->output,s.output,sizeof(Output)*s.n) ||
               std::memcmp(shadow->stop,s.stop,sizeof(unsigned short)*s.n) ||
               std::memcmp(shadow->edits,s.edits,sizeof(Change)*s.changes) ||
               std::memcmp(shadow->motors,s.motors,sizeof(Motor)*s.keys)){
                ++faults;s.clear(room);return serialSolve();
            }
        }
        ++bank->accepted;++accepted;published=true;
        return true;
    }
};
inline void report(FILE* fp) {
    fprintf(fp,"SupplyPrep: accepted=%llu rejected=%llu checks=%llu faults=%llu\n",
            accepted.load(),rejected.load(),checks.load(),faults.load());
}
} // namespace heaf::supply_prep
