#define GL32_APP_TEST
#include "lab/probe5.cpp"
#undef main
#include <algorithm>
#include <array>
using Create96=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
int main(int argc,char**argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;
 require(argc==2&&wglMakeCurrent(w.dc,w.rc),"bootstrap");
 require(strstr((const char*)glGetString(GL_VENDOR),"Intel")!=nullptr,"hardware");
 auto request=wglGetProcAddress("wglCreateContextAttribsARB");
 auto create=(Create96)wglGetProcAddress("gl32LabCreateEngineContext");
 bool core=string(argv[1]).find("core")==0;
 int a[]={0x2091,3,0x2092,2,0x9126,core?1:2,0};
 require(create&&wglMakeCurrent(nullptr,nullptr),"creator");
 auto rc=create(w.dc,nullptr,a);
 require(rc&&wglMakeCurrent(w.dc,rc),"candidate");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx&&counters5().vendor==0x8086,"Intel D3D");
 string mode=string(argv[1]).substr(string(argv[1]).find('-')+1);
 int flags=mode=="forward"||mode=="solo"?2:mode=="both"?3:mode=="debug"?1:0;
 int attr[]={0x2091,3,0x2092,2,0x9126,core?1:2,0x2094,3,0x2094,flags,0};
 int bad[]={0x2091,3,0x2092,2,0x9126,core?1:2,0x2094,4,0};
 SetLastError(0);HGLRC reject=create(w.dc,nullptr,bad);DWORD reason=GetLastError();
 require(!reject&&reason==ERROR_INVALID_PARAMETER&&wglGetCurrentContext()==rc,"flag validation");
 require(request,"public creator");
 SetLastError(0);reject=((Create96)request)(w.dc,nullptr,attr);reason=GetLastError();
 require(!reject&&reason==0x2095&&wglGetCurrentContext()==rc,"public gate protected");
 auto candidate=create(w.dc,mode=="solo"?nullptr:rc,attr);reason=GetLastError();
 if(!candidate)printf("create flags=%x last_error=%08lx\n",flags,reason);
 require(candidate&&candidate!=rc&&wglGetCurrentContext()==rc,"secondary engine context");
 auto select=[&](HGLRC x){require(wglMakeCurrent(w.dc,x)&&wglGetCurrentContext()==x,"switch");};
 unsigned checks=0;
 auto state=[&](bool forward){
    I v=-1;GLint64 wide=-1;GLboolean b=2;F fv=-1;GLdouble d=-1;
    glGetIntegerv(GL_CONTEXT_FLAGS,&v);FN(GETINTEGER64V,GetInteger64v)(GL_CONTEXT_FLAGS,&wide);
    glGetBooleanv(GL_CONTEXT_FLAGS,&b);glGetFloatv(GL_CONTEXT_FLAGS,&fv);glGetDoublev(GL_CONTEXT_FLAGS,&d);
    int expect=forward?1:0;
    printf("forward=%d i=%d i64=%lld bool=%d f=%g d=%g\n",expect,v,(long long)wide,int(b),fv,d);
    require(v==expect&&b==expect&&wide==expect&&fv==expect&&d==expect,"GL 3.2 flags");ok("flags");
    auto version=(const char*)glGetString(GL_VERSION);require(version&&strstr(version,"experimental"),"private version");
    I limit=0x12345678;
    glGetIntegerv(GL_MAX_VARYING_COMPONENTS,&limit);
    require(forward?glGetError()==GL_INVALID_ENUM&&limit==0x12345678:glGetError()==GL_NO_ERROR&&limit>0,"global limit");
    glLineWidth(1);ok("one");
    glLineWidth(2);require(glGetError()==(forward?GL_INVALID_VALUE:0),"wide restriction");
    glGetFloatv(GL_LINE_WIDTH,&fv);require(fv==(forward?1.f:2.f),"width unchanged on error");
    glLineWidth(0);require(glGetError()==GL_INVALID_VALUE,"zero width");
    glLineWidth(1);glEnable(GL_LIGHTING);require(glGetError()==(core?GL_INVALID_ENUM:0),"profile");
    if(!core)glDisable(GL_LIGHTING);
    ok("state");++checks;
 };
 state(false);select(candidate);state((flags&2)!=0);
 glClearColor(.25,.5,1,1);glClear(GL_COLOR_BUFFER_BIT);glFinish();ok("draw");
 select(rc);state(false);
 unsigned char pixel[4]={};
 glReadPixels(1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
 require(pixel[0]==64&&pixel[1]==128&&pixel[2]==255&&pixel[3]==255,"drawable");
 select(candidate);state((flags&2)!=0);
 select(rc);require(wglDeleteContext(candidate),"release");
 require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS flags125 %s flags=%d switches=%u\n",argv[1],flags,checks);
}
