#pragma once
#include <windows.h>
#include <cstdint>
#include <atomic>
namespace hq126 {
using W=unsigned;
inline std::atomic<uintptr_t> world{};
inline std::atomic<unsigned long long> tick{};
inline std::atomic<bool> placement{};
using Addr=uintptr_t;
template<class T> inline T read(Addr a,Addr delta=0) noexcept {
    return *reinterpret_cast<const T*>(a+delta);
}
inline bool valid(W id,W count) noexcept {return count<=8192&&id<count;}
struct Country { W index; Addr ptr; };
inline Country resolve(Addr gs,W id) noexcept {
    if(!id||!valid(id,read<W>(gs,0x34c))||!valid(id,read<W>(gs,0x364)))return {};
    auto map=read<Addr>(gs,0x340),list=read<Addr>(gs,0x310);
    if(!map||!list)return {};
    W idx=read<W>(map,id*4);
    if(!valid(idx,read<W>(gs,0x31c)))return {};
    auto c=read<Addr>(list,idx*8);
    if(!c||read<W>(c,8)!=id)return {};
    return {idx,c};
}
} namespace routes178 {using U=unsigned;
inline U name(const uint8_t* gs,U tag) noexcept {
    if(!tag || !gs || *reinterpret_cast<const int32_t*>(gs+0x364)<=static_cast<int64_t>(tag))return 0;
    const auto names=*reinterpret_cast<const uint8_t* const*>(gs+0x358);
    if(!names)return 0;
    const auto str=names+size_t(tag)*32;
    if(*reinterpret_cast<const uint64_t*>(str+16)!=3 || *reinterpret_cast<const uint64_t*>(str+24)!=15)return 0;
    return str[0]|(U(str[1])<<8)|(U(str[2])<<16);
}
}
namespace hq114 {using U=unsigned;
namespace rk183 {
inline bool registered(U code)noexcept{
 switch(code){
  case 0x4e4547: // GEN
  case 0x313052: // R01
  case 0x323052: // R02
  case 0x333052: // R03
  case 0x343052: // R04
  case 0x353052: // R05
  case 0x363052: // R06
  case 0x373052: // R07
  case 0x383052: // R08
  case 0x393052: // R09
  case 0x303152: // R10
  case 0x313152: // R11
  case 0x323152: // R12
  case 0x333152: // R13
  case 0x343152: // R14
  case 0x353152: // R15
  case 0x363152: // R16
  case 0x373152: // R17
  case 0x383152: // R18
  case 0x393152: // R19
  case 0x303252: // R20
  case 0x313252: // R21
  case 0x323252: // R22
  case 0x333252: // R23
  case 0x343252: // R24
  case 0x353252: // R25
  case 0x363252: // R26
  case 0x373252: // R27
  case 0x383252: // R28
  case 0x393252: // R29
  case 0x303352: // R30
  case 0x313352: // R31
  case 0x323352: // R32
  case 0x333352: // R33
  case 0x343352: // R34
  case 0x353352: // R35
  case 0x363352: // R36
  case 0x373352: // R37
  case 0x383352: // R38
  case 0x393352: // R39
  case 0x303452: // R40
  case 0x313452: // R41
  case 0x323452: // R42
  case 0x333452: // R43
  case 0x343452: // R44
  case 0x353452: // R45
  case 0x363452: // R46
  case 0x373452: // R47
  case 0x383452: // R48
  case 0x393452: // R49
  case 0x303552: // R50
  case 0x313552: // R51
  case 0x323552: // R52
  case 0x333552: // R53
  case 0x343552: // R54
  case 0x353552: // R55
  case 0x414152: // RAA
  case 0x4e4152: // RAN
  case 0x524152: // RAR
  case 0x4f4352: // RCO
  case 0x424752: // RGB
  case 0x444852: // RHD
  case 0x414b52: // RKA
  case 0x424b52: // RKB
  case 0x434b52: // RKC
  case 0x474b52: // RKG
  case 0x484b52: // RKH
  case 0x494b52: // RKI
  case 0x4b4b52: // RKK
  case 0x4c4b52: // RKL
  case 0x4d4b52: // RKM
  case 0x4e4b52: // RKN
  case 0x4f4b52: // RKO
  case 0x544b52: // RKT
  case 0x554b52: // RKU
  case 0x564b52: // RKV
  case 0x414e52: // RNA
  case 0x414f52: // ROA
  case 0x535552: // RUS
   return true;
  default:return false;
 }
}
}}

