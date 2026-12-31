#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <cstring>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <algorithm>
#include "symbols.inc"
#include "trace65.hpp"
extern bool dxForced82;
bool dxAttached82();
BOOL dxOwns82(HGLRC);
#define dxMode (dxForced82||(dualEnabled82.load(std::memory_order_acquire)&&dxAttached82()))
void dxInit(HMODULE,const char*const*,FARPROC*,size_t);
PROC dxProc(const char*);
BOOL dxCurrent(HDC,HGLRC);
BOOL dxDrop(HGLRC);
BOOL dxShare(HGLRC,HGLRC);
BOOL dxProfile(HGLRC,UINT,UINT);
GLenum dxError();
void dxInt(GLenum,GLint*);
extern "C" { FARPROC glSlots[sizeof(names)/sizeof(*names)]={}; }
static FARPROC native82[std::size(names)]={},engine82[std::size(names)]={};
#include "dual82.hpp"
static HMODULE localDll,systemDll;
static wchar_t systemPath[MAX_PATH];
static INIT_ONCE init=INIT_ONCE_STATIC_INIT;
extern "C" BOOL WINAPI DllMain(HINSTANCE h,DWORD why,LPVOID){
    if(why==DLL_PROCESS_ATTACH)localDll=h;
    return TRUE;
}
static BOOL CALLBACK loadOnce(PINIT_ONCE,void*,void**){
    wchar_t path[MAX_PATH];
    UINT n=GetSystemDirectoryW(path,MAX_PATH);
    if(!n||n+16>=MAX_PATH)return FALSE;
    wcscat(path,L"\\opengl32.dll");
    HMODULE mod=LoadLibraryExW(path,nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(!mod || mod==localDll || !GetModuleFileNameW(mod,systemPath,MAX_PATH))return FALSE;
    // WOW64 reports the redirected module under SysWOW64.
    if(_wcsicmp(path,systemPath)){
#ifdef _WIN64
        return FALSE;
#else
        if(!GetSystemWow64DirectoryW(path,MAX_PATH-16))return FALSE;
        wcscat(path,L"\\opengl32.dll");
        if(_wcsicmp(path,systemPath))return FALSE;
#endif
    }
    FARPROC tmp[std::size(names)];
    for(size_t i=0;i<std::size(names);i++){
        tmp[i]=GetProcAddress(mod,names[i]);
        if(!tmp[i])return FALSE;
    }
    systemDll=mod;
    wchar_t trace[3]={};
    traceOn65=GetEnvironmentVariableW(L"GL32LAB_DIAGNOSTICS",trace,3)==1&&trace[0]=='1';
    if(traceOn65)trace65("loader","system-provider");
    memcpy(native82,tmp,sizeof tmp);
    memcpy(engine82,tmp,sizeof tmp);
    dxInit(localDll,names,engine82,std::size(names));
    if(dxForced82)memcpy(tmp,engine82,sizeof tmp);
    for(size_t i=0;i<std::size(names);i++)
        InterlockedExchangePointer((void* volatile*)(glSlots+i),(void*)tmp[i]);
    return TRUE;
}
extern "C" FARPROC __cdecl warm(unsigned i){
    if(!InitOnceExecuteOnce(&init,loadOnce,nullptr,nullptr)){
        OutputDebugStringW(L"GL32Lab: system OpenGL unavailable, refusing recursive forwarding.");
        RaiseFailFastException(nullptr,nullptr,0);
    }
    return glSlots[i];
}
#define REAL(n) reinterpret_cast<decltype(&::n)>(glSlots[id_##n]?glSlots[id_##n]:warm(id_##n))
static PROC raw(const char* name){
    PROC p=REAL(wglGetProcAddress)(name);
    if((uintptr_t)p<=3 || (intptr_t)p==-1)return nullptr;
    return p;
}
