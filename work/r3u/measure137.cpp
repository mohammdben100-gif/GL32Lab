#define GL32_APP_TEST
#include "lab/probe5.cpp"
#undef main
#include <psapi.h>
#include <algorithm>
#include <array>
using Create96=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
int main(int argc,char**argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;
 require(argc==2&&wglMakeCurrent(w.dc,w.rc),"bootstrap");
 require(strstr((const char*)glGetString(GL_VENDOR),"Intel")!=nullptr,"hardware");
 auto create=(Create96)wglGetProcAddress("gl32LabCreateEngineContext");
 bool core=string(argv[1])=="core";
 int a[]={0x2091,3,0x2092,2,0x9126,core?1:2,0};
 require(create&&wglMakeCurrent(nullptr,nullptr),"creator");
 auto rc=create(w.dc,nullptr,a);
 require(rc&&wglMakeCurrent(w.dc,rc),"candidate");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx&&counters5().vendor==0x8086,"Intel D3D");
 // Private context only, never a claim of GL 3.2 qualification.
 U vao=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);setup();
 using Swap=BOOL(WINAPI*)(HDC);
 auto swap=(Swap)GetProcAddress(GetModuleHandleA("opengl32.dll"),"wglSwapBuffers");require(swap,"swap");
 auto ms=[](){LARGE_INTEGER f,v;QueryPerformanceFrequency(&f);QueryPerformanceCounter(&v);return 1000.*v.QuadPart/f.QuadPart;};
 auto cpu=[](){FILETIME a,b,k,u;require(GetProcessTimes(GetCurrentProcess(),&a,&b,&k,&u),"cpu");return .0001*(k.dwLowDateTime+double(u.dwLowDateTime)+4294967296.*(k.dwHighDateTime+u.dwHighDateTime));};
 using Mem=BOOL(WINAPI*)(HANDLE,PPROCESS_MEMORY_COUNTERS,DWORD);
 auto mem=(Mem)GetProcAddress(GetModuleHandleA("kernel32.dll"),"K32GetProcessMemoryInfo");require(mem,"memory");
 auto ram=[&](){PROCESS_MEMORY_COUNTERS_EX x{};require(mem(GetCurrentProcess(),(PPROCESS_MEMORY_COUNTERS)&x,sizeof x),"ram");return x;};
 auto initial=ram();auto start=counters5();double t=ms(),before=cpu();
 U p=0;
 for(int i=0;i<12;++i){
    if(p)FN(DELETEPROGRAM,DeleteProgram)(p);
    p=program(v4,"#version 150\nout vec4 c;void main(){c=vec4(0.0,1.0,0.0,1.0);}");
 }
 double link=ms()-t;auto loaded=counters5();
 U buf=0;FN(GENBUFFERS,GenBuffers)(1,&buf);FN(BINDBUFFER,BindBuffer)(GL_COPY_WRITE_BUFFER,buf);
 auto data=FN(BUFFERDATA,BufferData);
 t=ms();for(int i=0;i<128;i++)data(GL_COPY_WRITE_BUFFER,65536,nullptr,GL_DYNAMIC_DRAW);
 glFinish();ok("allocate");double alloc=ms()-t;
 auto draw=glDrawArrays;
 auto s=ram();double submit=0,present=0,finish=0;
 for(int frame=0;frame<60;frame++){
    t=ms();zero4();for(int j=0;j<16;++j)draw(GL_TRIANGLES,0,3);submit+=ms()-t;
    t=ms();glFinish();finish+=ms()-t;
    if(!(frame%10))pixel(35,31,0,255,0);
    t=ms();require(swap(w.dc),"present");present+=ms()-t;
 }
 ok("frames");auto end=counters5();double user=cpu()-before;auto after=ram();
 printf("measure137 link12_ms=%.4f compiled=%u alloc128_ms=%.4f submit_ms=%.4f finish_ms=%.4f present_ms=%.4f cpu_ms=%.3f private_initial=%llu private_start=%llu private_end=%llu peak_ws=%llu draws=%u reads=%u\n",link,loaded.compiled-start.compiled,alloc,submit,finish,present,user,(unsigned long long)initial.PrivateUsage,(unsigned long long)s.PrivateUsage,(unsigned long long)after.PrivateUsage,(unsigned long long)after.PeakWorkingSetSize,end.draws-loaded.draws,end.reads-loaded.reads);
 require(end.draws-loaded.draws==960,"GPU draw counters");
 FN(DELETEBUFFERS,DeleteBuffers)(1,&buf);FN(USEPROGRAM,UseProgram)(0);FN(DELETEPROGRAM,DeleteProgram)(p);
 require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");puts("PASS measure137");
}
