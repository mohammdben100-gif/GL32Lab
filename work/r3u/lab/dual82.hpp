#pragma once
#include <atomic>
// Keep the original fast forwarding slots until a second backend is requested.
// Dispatch only the ABI-checked 1.1 exports. Extension procedures are queried
// on the owning context as required by WGL.
static std::atomic<bool> dualEnabled82{false};
static INIT_ONCE install82=INIT_ONCE_STATIC_INIT;
template<size_t I,class Fn>struct Routed82;
template<size_t I,class R,class...Args>struct Routed82<I,R(APIENTRY*)(Args...)>{
    static R APIENTRY call(Args...args){
        using Entry=R(APIENTRY*)(Args...);
        auto entry=reinterpret_cast<Entry>(dxAttached82()?engine82[I]:native82[I]);
        return entry(args...);
    }
};
static BOOL CALLBACK enableDual82(PINIT_ONCE,void*,void**){
#define ROUTE82(n,t) InterlockedExchangePointer((void* volatile*)(glSlots+id_##n),(void*)Routed82<id_##n,t>::call)
#define DUAL82(n) ROUTE82(n,decltype(&::n));
#include "dual82.inc"
    DUAL82(wglGetCurrentContext)
    DUAL82(wglGetCurrentDC)
    using Swap82=BOOL(WINAPI*)(HDC);
    ROUTE82(wglSwapBuffers,Swap82);
#undef DUAL82
#undef ROUTE82
    dualEnabled82.store(true,std::memory_order_release);return TRUE;
}
static bool ownsEngine82(HGLRC rc){
    return dxForced82||(rc&&dualEnabled82.load(std::memory_order_acquire)&&dxOwns82(rc));
}
static HGLRC newEngine82(HDC dc){
    if(!dxForced82&&!InitOnceExecuteOnce(&install82,enableDual82,nullptr,nullptr))return nullptr;
    auto create=reinterpret_cast<decltype(&::wglCreateContext)>(engine82[id_wglCreateContext]);
    return create(dc);
}
