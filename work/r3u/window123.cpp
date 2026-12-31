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
 auto create=(Create96)wglGetProcAddress("gl32LabCreateEngineContext");
 bool core=string(argv[1]).find("core")==0;
 int a[]={0x2091,3,0x2092,2,0x9126,core?1:2,0};
 require(create&&wglMakeCurrent(nullptr,nullptr),"creator");
 auto rc=create(w.dc,nullptr,a);
 require(rc&&wglMakeCurrent(w.dc,rc),"candidate");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx&&counters5().vendor==0x8086,"Intel D3D");
 const bool shared=string(argv[1]).find("share")!=string::npos;
 Window other;
 auto bind=[&](HDC dc,HGLRC h){require(wglMakeCurrent(dc,h)&&wglGetCurrentDC()==dc&&wglGetCurrentContext()==h,"WGL window");};
 auto peer=create(w.dc,shared?rc:nullptr,a);require(peer,"second");
 auto clear=[&](double z,int st){
   glClearDepth(z);glClearStencil(st);glClear(GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);ok("clear");
 };
 auto read=[&](int x,int y){
   U v=0;glReadPixels(x,y,1,1,GL_DEPTH_STENCIL,GL_UNSIGNED_INT_24_8,&v);ok("read");return v;
 };
 unsigned bad=0,checks=0;
 auto check=[&](const char* step,int x,int y,U ref){
   U v=read(x,y);++checks;
   if(v!=ref){if(bad++<8)printf("%s %d %d got=%08x ref=%08x\n",step,x,y,v,ref);}
 };
 // Default single-sample drawable only. No array texture or layered target.
 // Disjoint rectangles in the same window test both observer and owner.
 bind(other.dc,peer);clear(.125,53);auto otherZ=read(8,8);
 for(U mask:{U(GL_DEPTH_BUFFER_BIT),U(GL_STENCIL_BUFFER_BIT),U(GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT)}){
   bind(w.dc,peer);clear(.75,173);
   U old=read(8,8);require((old&255)==173&&abs(int(old>>8)-12582911)<=1,"target");
   bind(w.dc,rc);glEnable(GL_SCISSOR_TEST);glScissor(1,1,2,2);clear(.25,75);glDisable(GL_SCISSOR_TEST);
   U src=read(1,1);require((src&255)==75&&abs(int(src>>8)-4194304)<=1,"source");
   U ref=((mask&GL_DEPTH_BUFFER_BIT?src:old)&~255u)|((mask&GL_STENCIL_BUFFER_BIT?src:old)&255u);
   FN(BLITFRAMEBUFFER,BlitFramebuffer)(1,1,3,3,8,8,10,10,mask,GL_NEAREST);glFinish();ok("disjoint blit");
   auto verify=[&](const char* step){
     check(step,8,8,ref);check(step,9,9,ref);check(step,7,8,old);check(step,1,1,src);
   };
   verify("owner");bind(w.dc,peer);verify("peer-current");
   bind(other.dc,rc);check("unrelated",8,8,otherZ);
   bind(w.dc,rc);verify("owner-return");
   bind(other.dc,peer);check("other",8,8,otherZ);
   bind(w.dc,peer);verify("peer-return");
 }
 require(wglDeleteContext(rc),"producer release");ok("cleanup");
 require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(peer),"final");
 printf("window-depth checks=%u bad=%u\n",checks,bad);
 require(!bad&&checks==54,"published window view");printf("PASS window123 %s\n",argv[1]);
}
