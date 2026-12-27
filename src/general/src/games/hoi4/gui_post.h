#pragma once
#include "heaf_core.h"
#include <windows.h>
namespace heaf::gui_post {
inline uintptr_t minimum{}, maximum{};
inline Count completed{},malformed{},removed{},cleared{};
inline bool supported(uintptr_t base,unsigned outer,unsigned post) noexcept {
    return outer==0x22c6980 && post==0x22a9430 && checkBody(base,post,232,0x9201c3dau);
}
inline void enable() noexcept {
    SYSTEM_INFO sys{};GetSystemInfo(&sys);
    maximum=uintptr_t(sys.lpMaximumApplicationAddress);
    minimum=uintptr_t(sys.lpMinimumApplicationAddress);
}
inline bool possible(uintptr_t p,size_t width) noexcept {
    return p>=minimum && p<=maximum && width-1<=maximum-p;
}
struct View {
    uint8_t* bytes;
    int length;
    bool load(uint8_t* base) noexcept {
        bytes=read<uint8_t*>(base);length=read<int>(base,12);
        return !length || (length>0 && length<=read<int>(base,8) &&
            possible(uintptr_t(bytes),sizeof(uintptr_t)*length));
    }
    uint8_t* slot(int i) const noexcept {return bytes+sizeof(uintptr_t)*i;}
};
// No lifetime guesses: only reject values outside the user-address range.
// Run after the outer destructors, which may have replaced the subobject.
inline void repair(void* object) noexcept {
    auto p=static_cast<uint8_t*>(object);
    View refs{},pending{};
    if(!possible(uintptr_t(p),0x120) || !refs.load(p+0x110) || !pending.load(p+0x10)){
        ++malformed;return;
    }
    int keep=0;
    for(int i=0;i<refs.length;++i){
        auto ptr=read<uintptr_t>(refs.slot(i));
        if(!possible(ptr,0x146))continue;
        if(i!=keep)std::memcpy(refs.slot(keep),&ptr,sizeof ptr);
        ++keep;
    }
    if(keep!=refs.length){
        std::memcpy(p+0x11c,&keep,sizeof keep);
        removed+=refs.length-keep;
    }
    for(int i=0;i<pending.length;++i){
        auto ptr=read<uintptr_t>(pending.slot(i));
        if(ptr && !possible(ptr,sizeof ptr)){
            std::memset(pending.slot(i),0,sizeof ptr);++cleared;
        }
    }
}
}
