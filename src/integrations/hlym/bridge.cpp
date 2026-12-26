#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "bridge.hpp"
#include "runtime.hpp"
namespace player200{
 void beginTick(void* state) noexcept{enter(state);}
 void finishTick() noexcept{leave();}
 void invalidate() noexcept{
   reset();
   // Only rearm on world invalidation, not an hourly date gap.
   geo120::current.store(&geo120::fallback,std::memory_order_release);
   geo120::attempts=geo120::result=0;
   relief191::fault=false;continuity194::fault=false;
   hlym95::fault=false;route184::report.fault=0;
 }
 void onPath(const uint8_t* gs,unsigned tag,int from,int to) noexcept{path(gs,tag,from,to);}
 bool reply(const char* name,int n,int64_t query,const int64_t* f,bool temp) noexcept{return respond(name,n,query,f,temp);}
 bool available() noexcept{return ready.load();}
 bool bind(uintptr_t host,Bind fn,void* ctx){
   return install(host,[&](const char* name,unsigned offset,unsigned char len,void* replacement,void** out){
      return fn(ctx,name,offset,len,replacement,out);
   });
 }
}
