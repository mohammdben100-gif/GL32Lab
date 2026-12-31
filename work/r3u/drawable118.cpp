#define GL32_APP_TEST
#include "lab/probe5.cpp"
#undef main
#include <algorithm>
#include <array>
using Create96=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
int main(int argc,char**argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w,other;
 require(argc==2&&wglMakeCurrent(w.dc,w.rc),"bootstrap");
 require(strstr((const char*)glGetString(GL_VENDOR),"Intel")!=nullptr,"hardware");
 auto create=(Create96)wglGetProcAddress("gl32LabCreateEngineContext");
 bool core=string(argv[1]).find("core")==0;
 int a[]={0x2091,3,0x2092,2,0x9126,core?1:2,0};
 require(create&&wglMakeCurrent(nullptr,nullptr),"creator");
 auto rc=create(w.dc,nullptr,a);
 require(rc&&wglMakeCurrent(w.dc,rc),"candidate");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx&&counters5().vendor==0x8086,"Intel D3D");
 bool share=string(argv[1]).find("share")!=string::npos;
 U b=0;FN(GENBUFFERS,GenBuffers)(1,&b);FN(BINDBUFFER,BindBuffer)(GL_ARRAY_BUFFER,b);
 const U payload=0xb5513377;FN(BUFFERDATA,BufferData)(GL_ARRAY_BUFFER,sizeof payload,&payload,GL_STATIC_DRAW);
 auto set=[&](double r,double g,double depth,int s){
    glClearColor(F(r),F(g),0,1);glClearDepth(depth);glClearStencil(s);
    glClear(GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT|GL_COLOR_BUFFER_BIT);ok("clear");
 };
 unsigned checks=0,bad=0;
 auto check=[&](int r,int g,double z,int st){
    unsigned char q[4]={};U ds=0;
    glReadPixels(1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,q);
    glReadPixels(1,1,1,1,GL_DEPTH_STENCIL,GL_UNSIGNED_INT_24_8,&ds);ok("read drawable");
    if(q[0]!=r||q[1]!=g||q[2]||q[3]!=255||int(ds&255)!=st||abs(int(ds>>8)-int(z*16777215.0+0.5))>1){
        ++bad;printf("check=%u actual=%u,%u,%u,%u z24s8=%08x wanted=%d,%d %.2f %d\n",checks,q[0],q[1],q[2],q[3],ds,r,g,z,st);
    }
    ++checks;
 };
 auto current=[&](HDC dc,HGLRC h){
    require(wglMakeCurrent(dc,h)&&wglGetCurrentDC()==dc&&wglGetCurrentContext()==h,"bind");
 };
 set(1,0,.25,37);glReadBuffer(GL_NONE);
 auto peer=create(w.dc,share?rc:nullptr,a);require(peer,"peer");
 current(w.dc,peer);
 require(!!FN(ISBUFFER,IsBuffer)(b)==share,"resource domain");
 if(share){U actual=0;FN(BINDBUFFER,BindBuffer)(GL_ARRAY_BUFFER,b);FN(GETBUFFERSUBDATA,GetBufferSubData)(GL_ARRAY_BUFFER,0,4,&actual);require(actual==payload,"payload");}
 I read=0;glGetIntegerv(GL_READ_BUFFER,&read);require(read==GL_BACK,"initial read state");
 check(255,0,.25,37);set(0,1,.75,157);glFinish();
 current(other.dc,rc);
 glGetIntegerv(GL_READ_BUFFER,&read);if(read!=GL_NONE){++bad;printf("read state lost=%x\n",read);}
 glReadBuffer(GL_BACK);set(1,1,.5,219);check(255,255,.5,219);
 current(w.dc,rc);glReadBuffer(GL_BACK);check(0,255,.75,157);
 current(other.dc,peer);check(255,255,.5,219);
 set(0,0,1,248);current(w.dc,peer);check(0,255,.75,157);
 current(other.dc,rc);check(0,0,1,248);set(1,0,.25,38);glFinish();
 current(w.dc,peer);require(wglDeleteContext(rc),"release original");check(0,255,.75,157);
 current(other.dc,peer);check(255,0,.25,38);
 if(share){require(FN(ISBUFFER,IsBuffer)(b),"survival");FN(DELETEBUFFERS,DeleteBuffers)(1,&b);}
 ok("teardown");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(peer),"cleanup");
 printf("drawables checks=%u bad=%u\n",checks,bad);require(checks==8&&!bad,"drawable continuity");
 printf("PASS drawable118 %s\n",argv[1]);
}
