#pragma once
#include "mp_guard.h"
#include "physfs_async_save_spool.h"
#include <array>
#include <string>
#include <vector>

// No DLL injection, game execution or contact with a real save directory.
namespace mp_test {
struct MockWorld {
    uint8_t body[heaf::mp::countOffset+4]{};
    void set(int32_t n) { std::memcpy(body+heaf::mp::countOffset,&n,sizeof n); }
};
inline bool JoinDuringSave() {
    using namespace heaf::mp;
    MockWorld w;
    const uint8_t* ptr=w.body;
    Binding b{reinterpret_cast<const uint8_t*>(&ptr),"ok"};
    Session s;
    ckit::save::PhysfsAsyncSaveSpool spool{4};
    unsigned drains=0;
    auto hour=[&](int n) {
        w.set(n);
        s.beginHour(b,ptr,[&] {
            if (s.protect()) ++drains;
            spool.FlushBarrier();
        });
    };
    hour(1);
    if (s.protect() || drains) return false;
    wchar_t tmp[MAX_PATH]{};
    DWORD n=GetTempPathW(MAX_PATH,tmp);
    if (!n || n>=MAX_PATH-64) return false;
    char utf8[4*MAX_PATH]{};
    if (!WideCharToMultiByte(CP_UTF8,0,tmp,-1,utf8,sizeof utf8,nullptr,nullptr)) return false;
    const auto prefix="heaf_mp_join_"+std::to_string(GetCurrentProcessId())+"_"+std::to_string(GetTickCount64());
    const std::string first=prefix+"_1.hoi4", second=prefix+"_2.hoi4";
    constexpr char payload[]="HOI4txt\nMP transition integrity\n";
    constexpr auto length=sizeof(payload)-1;
    void* queued=spool.OpenSpoolHandle(utf8,first.c_str());
    void* live=spool.OpenSpoolHandle(utf8,second.c_str());
    if (!queued || !live || spool.WriteBytes(queued,payload,length)!=length ||
        spool.WriteBytes(live,payload,7)!=7 || spool.CloseSpoolHandle(queued)!=1) return false;
    hour(2);
    if (!s.protect() || drains!=1 || spool.HasPendingCommits() || !spool.IsSpoolHandle(live)) return false;
    hour(1);
    if (!s.protect() || drains!=1 || spool.WriteBytes(live,payload+7,length-7)!=length-7 ||
        spool.CloseSpoolHandle(live)!=1) return false;
    spool.FlushBarrier();
    if (spool.HasPendingCommits()) return false;
    for (const auto& name: {first,second}) {
        std::wstring path;
        if (!spool.NormalizeUtf8SavePathW(utf8,name.c_str(),path)) return false;
        FILE* file=nullptr;
        if (_wfopen_s(&file,path.c_str(),L"rb")) return false;
        char check[sizeof(payload)]{};
        const auto size=std::fread(check,1,sizeof(check),file);
        std::fclose(file);
        if (size!=length || std::memcmp(payload,check,length) || !DeleteFileW(path.c_str())) return false;
    }
    return true;
}
}
static bool CheckMpGuard(const std::vector<uint8_t>& image,const hoi4_sigs::ResolvedSigs& s) {
    using namespace heaf::mp;
    auto orig=inspect(reinterpret_cast<uintptr_t>(image.data()),s);
    if (!orig.slot) {
        std::printf("[FAIL] MPGuard: %s; use --diagnose-player; retain native transport\n",orig.reason);
        return false;
    }
    auto copy=image;
    const auto base=reinterpret_cast<uintptr_t>(copy.data());
    unsigned flips=0;
    for (const auto& a:anchors) for (unsigned i=0;i<a.n;++i) {
        auto& x=copy.at(a.rva+i);
        x^=1;
        auto result=inspect(base,s);
        if (result.slot || std::strcmp(result.reason,a.name)) return false;
        x^=1;
        ++flips;
    }
    if (inspect(copy.data(),0,imageSize,worldRva,tickRva).slot ||
        inspect(copy.data(),stamp,0,worldRva,tickRva).slot ||
        inspect(copy.data(),stamp,imageSize,worldRva+8,tickRva).slot ||
        inspect(copy.data(),stamp,imageSize,worldRva,tickRva+8).slot) return false;
    auto b=inspect(base,s);
    mp_test::MockWorld a,other;
    Session x;
    auto set=[&](const uint8_t* p) { std::memcpy(&copy.at(worldRva),&p,sizeof p); };
    auto check=[&](mp_test::MockWorld& world,int n,Mode want) {
        world.set(n);
        return x.sample(b,world.body)==want && x.protect()==(want!=Mode::one);
    };
    using enum Mode;
    set(a.body);
    if (!x.protect() || x.sample({},a.body)!=unknown || x.sample(b,nullptr)!=unknown ||
        !check(a,0,unknown) || !check(a,-1,unknown) || !check(a,1,one) ||
        !check(a,2,multi) || !check(a,1,multi) || !check(other,1,unknown) ||
        !check(a,1,multi)) return false;
    x.invalidate();
    if (!x.protect() || !check(a,1,multi)) return false;
    set(other.body);
    if (!check(other,1,one) || !check(other,4,multi)) return false;
    x.invalidate(true);
    if (!check(a,1,unknown) || !check(other,1,one)) return false;
    // Interrupt between the epoch read and publication. A stale one may
    // never reopen the queue; a verified multi must survive a soft reset.
    for (int n: {1,2}) {
        other.set(n);
        if (x.observe(other.body,[&] { x.invalidate(); return other.body; })!=unknown ||
            !x.protect() || !check(other,1,n==1?one:multi)) return false;
    }
    x.report(stdout,b);
    if (!mp_test::JoinDuringSave()) { std::puts("[FAIL] join across save"); return false; }
    std::printf("[PASS] MPGuard: %u anchor mutations, 4 identity checks, unknown/one/multi, reset races, pending and open save join\n",flips);
    return true;
}
