// Private scratch, only while publication is closed. No engine objects are owned.
// Each visible army and parent contributes one list, including empty orders.
struct Link196 {Ptr army{},member{};Lines info{};};
struct Army196 {Ptr p{};bool good{};};
inline Link196 index196[32768]{};
inline Army196 armies196[4096]{};
inline unsigned short touched196[32768]{},groups196[4096]{};
inline U used196{},ng196{},walk196{},look196{},area196{},landing196{},mixed196{},missing196{},empty196{},present196{},gone196{},unknown196{};
inline void clear196(){
 while(used196)index196[touched196[--used196]]={};
 while(ng196)armies196[groups196[--ng196]]={};
}
inline Link196* link196(Ptr g,Ptr m,bool add){
 U h=U(((A(g)>>4)*0x9e3779b97f4a7c15ull+(A(m)>>3)*0xbf58476d1ce4e5b9ull)>>49);
 for(U i=0;i<32;++i){
    U n=(h+i)&32767;auto& r=index196[n];
    if(r.army==g&&r.member==m)return &r;
    if(!r.army){
       if(!add)return nullptr;
       touched196[used196++]=static_cast<unsigned short>(n);
       r.army=g;r.member=m;return &r;
    }
 }
 return nullptr;
}
inline bool fill196(Ptr g){
 auto list=field<const Ptr*>(g,0x98);U n=field<U>(g,0xa4);
 if(n>128||(n&&!list))return false;
 for(U j=0;j<n;++j){
    Ptr t=list[j];if(!t)continue;
    U m=field<U>(t,0x21c);auto units=field<const Ptr*>(t,0x210);
    if(m>4096||(m&&!units))return false;
    empty196+=!m;
    U type=field<U>(t,0x30),key=field<U>(t,0x244);
    for(U i=0;i<m;++i){
       ++walk196;if(!units[i])continue;
       auto r=link196(g,units[i],true);if(!r)return false;
       r->info.add(type,key);
    }
 }
 return true;
}
inline bool read196(Ptr g,Ptr m,Lines& info){
 if(!g)return true;
 U h=U(((A(g)>>4)*0x9e3779b97f4a7c15ull)>>52);
 for(U i=0;i<24;++i){
   U n=(h+i)&4095;auto& r=armies196[n];
   if(!r.p){groups196[ng196++]=static_cast<unsigned short>(n);r.p=g;r.good=fill196(g);}
   if(r.p!=g)continue;
   if(!r.good)return false;
   ++look196;
   if(auto l=link196(g,m,false)){
      const auto& a=l->info;
      if(a.a)info.add(2,a.a);
      if(a.b)info.add(2,a.b);
      if(a.attack)info.add(1,a.attack);
      info.other|=a.other;
   }
   return true;
 }
 return false;
}
// Only consult the currently visible chain; absence does not prove destruction.
inline bool visible196(Ptr g,U key){
 for(unsigned level=0;g&&level<2;level++){
    auto list=field<const Ptr*>(g,0x98);U n=field<U>(g,0xa4);
    if(n>128||(n&&!list))return true; // Unknown is not evidence of a deleted front.
    for(U j=0;j<n;j++)if(list[j]&&field<U>(list[j],0x30)==2&&field<U>(list[j],0x244)==key)return true;
    if(!level)g=field<Ptr>(g,0x1b8);
 }
 return false;
}
struct Edge196 {U owner{},old{},now{},count{},live{},regroup{};};
inline Edge196 edges196[2048]{};
inline U links196[2048]{},nl196{};
inline Edge196* edge196(U owner,U old,U now,bool insert){
 U h=(owner*2654435761u+old*2246822519u+now*3266489917u)>>21;
 for(U i=0;i<24;i++){
    U j=(h+i)&2047;auto& e=edges196[j];
    if(!e.owner){if(!insert)return nullptr;e={owner,old,now};links196[nl196++]=j;}
    if(e.owner==owner&&e.old==old&&e.now==now)return &e;
 }
 return nullptr;
}
inline std::atomic<U> why196[16]{};
inline U totals196{},cross196{},survive196{},cache196{};
inline void publish196(){
 cache196=ng196;clear196();
 for(U i=0;i<nl196;++i){
    auto& t=edges196[links196[i]];if(!t.old)continue;
    auto dest=edge196(t.owner,0,t.now,false);
    if(!dest)continue;
    ++totals196;cross196+=t.count;survive196+=t.live;
 }
}
