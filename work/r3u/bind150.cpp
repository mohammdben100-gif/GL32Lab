#include "lab/window.hpp"
#include <string>
#include <cstring>
using Creator150=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
int main(int argc,char** argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;
 require(argc==2&&wglMakeCurrent(w.dc,w.rc),"bootstrap");
 auto make=(Creator150)wglGetProcAddress("wglCreateContextAttribsARB");
 auto internal=(Creator150)wglGetProcAddress("gl32LabCreateEngineContext");
 require(make&&internal&&strstr((const char*)glGetString(GL_VENDOR),"Intel"),"Intel entry");
 std::string mode=argv[1];
 bool other=mode.find("other")==0,dx=mode.find("dx")==0;
 bool empty=mode.find("empty")!=std::string::npos,large=mode.find("large")!=std::string::npos;
 int attrs[]={0x2091,3,0x2092,2,0x9126,1,0};
 HGLRC peer=nullptr;
 if(other||dx){
    peer=dx?internal(w.dc,nullptr,attrs):wglCreateContext(w.dc);
    require(peer&&wglMakeCurrent(w.dc,peer)&&wglMakeCurrent(w.dc,w.rc),"initialize peer");
 }
 auto src=dx?peer:w.rc;
 require(wglMakeCurrent(w.dc,src),"source");
 HWND win=CreateWindowExA(0,"STATIC","GL test",WS_POPUP,0,0,191,139,nullptr,nullptr,nullptr,nullptr);
 HDC dc=GetDC(win);require(win&&dc&&!GetPixelFormat(dc),"blank DC");
 if(large){
    PIXELFORMATDESCRIPTOR pf{};
    require(DescribePixelFormat(w.dc,w.fmt,sizeof pf,&pf)&&SetPixelFormat(dc,w.fmt,&pf),"second format");
 }
 // The context-creation API preserves the previous binding on error.
 attrs[5]=3;SetLastError(0);
 auto bad=make(w.dc,nullptr,attrs);DWORD err=GetLastError();
 require(!bad&&err==0x2096&&wglGetCurrentContext()==src&&wglGetCurrentDC()==w.dc,"creation preserves");
 // A failed wglMakeCurrent instead releases the binding on this thread.
 SetLastError(0);BOOL result=wglMakeCurrent((empty||large)?dc:nullptr,other?peer:src);
 DWORD e=GetLastError();auto now=wglGetCurrentContext();auto surface=wglGetCurrentDC();
 printf("result=%d err=0x%08lx retained_rc=%d retained_dc=%d\n",result,e,!!now,!!surface);
 require(!result&&e!=0,"rejected with error");
 require(!now&&!surface,"failed make current must release RC and DC");
 require(wglMakeCurrent(w.dc,w.rc),"recover");
 int v21[]={0x2091,2,0x2092,1,0};
 auto valid=make(w.dc,nullptr,v21);
 require(valid&&wglMakeCurrent(w.dc,valid),"public recovery");
 glClearColor(0,1,0,1);glClear(GL_COLOR_BUFFER_BIT);unsigned char px[4]={};
 glReadPixels(17,23,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);
 require(glGetError()==0&&px[0]==0&&px[1]==255&&px[2]==0&&SwapBuffers(w.dc),"pixel and swap");
 require(wglMakeCurrent(dc,nullptr)&&!wglGetCurrentContext()&&!wglGetCurrentDC(),"detach ignores dc");
 require(wglDeleteContext(valid)&&(!peer||wglDeleteContext(peer)),"delete");
 ReleaseDC(win,dc);DestroyWindow(win);
 printf("PASS bind150 %s create=2096 detached=1 recovery=2.1 rgb=0,255,0 swap=1\n",argv[1]);
}
