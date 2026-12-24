#pragma once
#include <cstdint>
namespace player200{
 void beginTick(void*) noexcept;
 void finishTick() noexcept;
 void invalidate() noexcept;
 void onPath(const uint8_t*,unsigned,int,int) noexcept;
 bool reply(const char*,int,int64_t,const int64_t*,bool) noexcept;
 using Bind=bool(*)(void*,const char*,unsigned,unsigned char,void*,void**);
 bool available() noexcept;
 bool bind(uintptr_t,Bind,void*);
}
