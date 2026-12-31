#define GL32_APP_TEST
#include "probe5.cpp"
#include "probe_samples5.hpp"
#undef main
#include <psapi.h>
struct State65{DWORD handles,gdi,usr;SIZE_T bytes;};
static State65 sample65(int n){
 HANDLE self=GetCurrentProcess();
 State65 s{};require(GetProcessHandleCount(self,&s.handles),"handles");
 s.gdi=GetGuiResources(self,GR_GDIOBJECTS);
 s.usr=GetGuiResources(self,GR_USEROBJECTS);
 PROCESS_MEMORY_COUNTERS_EX m{};
 require(GetProcessMemoryInfo(self,(PROCESS_MEMORY_COUNTERS*)&m,sizeof m),"process memory");
 s.bytes=m.PrivateUsage;
 printf("iteration=%d handles=%lu gdi=%lu user=%lu private_bytes=%llu\n",n,s.handles,s.gdi,s.usr,(unsigned long long)s.bytes);
 return s;
}
#ifndef STRESS_ONLY65
int main(){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;
 require(wglMakeCurrent(w.dc,w.rc),"context");dx=addr("gl32LabD3DInfoV2")!=nullptr;setup();
 State65 base{},last{};
 for(int i=1;i<=24;++i){
  depth5();glFinish();ok("iteration");
  require(wglGetCurrentContext()==w.rc&&wglGetCurrentDC()==w.dc,"DC and RC restored");
  if(i%4==0)last=sample65(i);
  if(i==4)base=last;
 }
 // Compare post-warm-up counts only. Private bytes include driver caches.
 require(last.handles<=base.handles+2&&last.gdi<=base.gdi&&last.usr<=base.usr,"resource growth");
 puts("PASS repeat65");
 return 0;
}
#endif
