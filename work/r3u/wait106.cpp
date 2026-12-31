#define GL32_APP_TEST
#include "lab/probe5.cpp"
#undef main
using Make106=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
static void signal106(HANDLE event){require(SetEvent(event),"signal");}
static void await106(HANDLE event){require(WaitForSingleObject(event,3500)==WAIT_OBJECT_0,"event deadline");}
struct Job106 {
 HDC dc;HGLRC rc;bool remove;
 HANDLE ready=CreateEvent(nullptr,FALSE,FALSE,nullptr),go=CreateEvent(nullptr,FALSE,FALSE,nullptr);
 GLsync fence=nullptr;ULONGLONG blocked=0;
};
static DWORD WINAPI publish106(void* arg){
 auto& j=*static_cast<Job106*>(arg);
 require(wglMakeCurrent(j.dc,j.rc),"bind shared context");
 auto del=FN(DELETESYNC,DeleteSync);auto is=FN(ISSYNC,IsSync);
 signal106(j.ready);
 await106(j.go);
 Sleep(20);
 auto begin=GetTickCount64();
 require(is(j.fence),"fence ownership");
 if(j.remove){del(j.fence);require(!is(j.fence),"delete during wait");}
 glFlush();ok("peer flush");
 j.blocked=GetTickCount64()-begin;
 require(wglGetCurrentContext()==j.rc&&wglMakeCurrent(nullptr,nullptr),"peer release");
 return 0;
}
int main(int argc,char** argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w,z;
 require(argc==2&&wglMakeCurrent(w.dc,w.rc),"bootstrap");
 auto create=(Make106)wglGetProcAddress("gl32LabCreateEngineContext");
 require(create&&strstr((const char*)glGetString(GL_VENDOR),"Intel"),"hardware");
 string mode=argv[1];int a[]={0x2091,3,0x2092,2,0x9126,mode.find("core")==0?1:2,0};
 auto first=create(w.dc,nullptr,a);
 require(first&&wglMakeCurrent(w.dc,first),"first");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;
 require(dx&&counters5().vendor==0x8086,"hardware");
 auto second=create(z.dc,first,a);require(second!=nullptr,"second");
 auto wait=FN(CLIENTWAITSYNC,ClientWaitSync);auto fence=FN(FENCESYNC,FenceSync);
 auto del=FN(DELETESYNC,DeleteSync);auto is=FN(ISSYNC,IsSync);
 bool remove=mode.find("delete")!=string::npos;
 unsigned failed=0,delayed=0;
 for(int i=0;i<4;i++){
    Job106 job{z.dc,second,remove};
    HANDLE thread=CreateThread(nullptr,0,publish106,&job,0,nullptr);require(thread!=nullptr,"create worker");
    await106(job.ready);
    glClearColor(.25f,.5f,1,1);glClear(GL_COLOR_BUFFER_BIT);
    job.fence=fence(GL_SYNC_GPU_COMMANDS_COMPLETE,0);require(job.fence&&is(job.fence),"fence");
    E status=wait(job.fence,0,0);require(status==GL_TIMEOUT_EXPIRED||status==GL_ALREADY_SIGNALED,"poll");
    auto begin=GetTickCount64();signal106(job.go);
    auto result=wait(job.fence,0,500000000ULL);auto elapsed=GetTickCount64()-begin;
    await106(thread);DWORD exitCode=1;
    require(GetExitCodeThread(thread,&exitCode)&&exitCode==0,"thread exit");
    CloseHandle(thread);CloseHandle(job.ready);CloseHandle(job.go);
    printf("case=%d poll=%x result=%x elapsed_ms=%llu peer_ms=%llu\n",i,status,result,elapsed,job.blocked);
    delayed+=status==GL_TIMEOUT_EXPIRED;
    if(result!=GL_ALREADY_SIGNALED&&result!=GL_CONDITION_SATISFIED)++failed;
    require(bool(is(job.fence))==!remove,"postwait lifetime");if(!remove)del(job.fence);
    ok("postwait");
    require(wglGetCurrentContext()==first&&wglGetCurrentDC()==w.dc,"thread identity");
    unsigned char got[4]={};glReadPixels(28,37,1,1,GL_RGBA,GL_UNSIGNED_BYTE,got);
    require(got[0]==64&&got[1]==128&&got[2]==255&&got[3]==255,"preserved framebuffer");
 }
 require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(second)&&wglDeleteContext(first),"cleanup");
 printf("unsignaled=%u failures=%u\n",delayed,failed);
 require(!failed,"client blocked peer flush");
 printf("PASS wait106 %s\n",mode.c_str());
}
