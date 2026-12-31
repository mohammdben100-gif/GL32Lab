#define STRESS_ONLY65
#include "lab/repeat65.cpp"
#undef main
using Creator94=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
struct Exchange94 {
 HDC dc;
 HGLRC rc;
 U texture;
 U bits;
 GLsync fence;
};
static DWORD WINAPI consume94(void* ptr){
 auto& job=*static_cast<Exchange94*>(ptr);
 require(!wglGetCurrentContext()&&wglMakeCurrent(job.dc,job.rc),"move to worker");
 require(wglGetCurrentContext()==job.rc&&wglGetCurrentDC()==job.dc,"worker identity");
 require(FN(ISSYNC,IsSync)(job.fence),"shared fence");
 E wait=FN(CLIENTWAITSYNC,ClientWaitSync)(job.fence,GL_SYNC_FLUSH_COMMANDS_BIT,1000000000ULL);
 require(wait==GL_ALREADY_SIGNALED||wait==GL_CONDITION_SATISFIED,"producer finished");
 FN(DELETESYNC,DeleteSync)(job.fence);
 require(glIsTexture(job.texture),"surviving texture");
 glBindTexture(GL_TEXTURE_2D,job.texture);
 U copy=0;glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,&copy);
 require(copy==job.bits,"surviving texel");
 U changed=copy^0x007e3179u;
 glTexSubImage2D(GL_TEXTURE_2D,0,0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,&changed);
 glFinish();ok("worker update");
 require(wglMakeCurrent(nullptr,nullptr)&&!wglGetCurrentContext(),"detach worker");
 return 0;
}
int main(int argc,char**argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;
 require(argc==2&&wglMakeCurrent(w.dc,w.rc),"bootstrap");
 auto create=(Creator94)wglGetProcAddress("gl32LabCreateEngineContext");
 require(create&&strstr((const char*)glGetString(GL_VENDOR),"Intel"),"Intel bootstrap");
 int mask=string(argv[1])=="core"?1:2;
 int a[]={0x2091,3,0x2092,2,0x9126,mask,0};
 auto keeper=create(w.dc,nullptr,a);
 require(keeper&&wglMakeCurrent(w.dc,keeper),"keeper");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;
 require(dx&&counters5().vendor==0x8086&&counters5().level==0xa000,"hardware");
 State65 base{},last{};
 for(int i=1;i<=96;++i){
    a[5]=i%2?mask:3-mask;
    auto transient=create(w.dc,keeper,a);
    require(transient&&wglMakeCurrent(w.dc,transient),"producer");
    Exchange94 job={w.dc,keeper,0,U(i)*0x9e3779b9u,nullptr};
    glGenTextures(1,&job.texture);glBindTexture(GL_TEXTURE_2D,job.texture);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,&job.bits);
    job.fence=FN(FENCESYNC,FenceSync)(GL_SYNC_GPU_COMMANDS_COMPLETE,0);glFlush();ok("publish");
    require(job.fence&&wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(transient),"drop producer");
    HANDLE thread=CreateThread(nullptr,0,consume94,&job,0,nullptr);
    require(thread&&WaitForSingleObject(thread,4500)==WAIT_OBJECT_0,"bounded worker");
    DWORD result=~0u;require(GetExitCodeThread(thread,&result)&&result==0&&CloseHandle(thread),"worker result");
    require(wglGetCurrentContext()==w.rc&&wglGetCurrentDC()==w.dc,"native restored");
    require(wglMakeCurrent(w.dc,keeper),"reacquire");
    U copy=0;glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,&copy);
    require(copy==(job.bits^0x007e3179u),"updated bytes");
    glDeleteTextures(1,&job.texture);require(!glIsTexture(job.texture),"released name");ok("release");
    if(i%8==0)last=sample65(i);
    if(i==16)base=last;
    if(i>16&&i%8==0)require(last.bytes<base.bytes+128*1024*1024,"memory safety bound");
 }
 require(last.handles<=base.handles+2&&last.gdi<=base.gdi&&last.usr<=base.usr,"handle growth");
 require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(keeper),"release keeper");
 printf("PASS stress94 %s transfers=96\n",argv[1]);return 0;
}
