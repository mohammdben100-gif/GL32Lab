#include "window.hpp"
int main(int argc,char**){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;require(wglMakeCurrent(w.dc,w.rc),"bind");
 using Ext=const char*(WINAPI*)(HDC);
 auto get=(Ext)wglGetProcAddress("wglGetExtensionsStringARB");
 if(get)printf("WGL %s\n",get(w.dc));
 using Alloc=HANDLE(WINAPI*)(HDC,int,int,int,const int*);
 using DC=HDC(WINAPI*)(HANDLE);
 using Release=int(WINAPI*)(HANDLE,HDC);
 using Destroy=BOOL(WINAPI*)(HANDLE);
 auto make=(Alloc)wglGetProcAddress("wglCreatePbufferARB");
 auto dc=(DC)wglGetProcAddress("wglGetPbufferDCARB");
 auto release=(Release)wglGetProcAddress("wglReleasePbufferDCARB");
 auto destroy=(Destroy)wglGetProcAddress("wglDestroyPbufferARB");
 for(int i=1;i<=8;++i){int attributes[]={0};puts("allocate");
 HANDLE pb=make&&(argc%2==1)?make(w.dc,w.fmt,192,192,attributes):nullptr;
 printf("created=%d\n",!!pb);
 HWND h=nullptr;HDC image=nullptr;
 if(pb)image=dc(pb);
 else{
    h=CreateWindowExA(0,"STATIC","",WS_POPUP,0,0,192,192,nullptr,nullptr,nullptr,nullptr);image=GetDC(h);
    PIXELFORMATDESCRIPTOR p={};require(DescribePixelFormat(w.dc,w.fmt,sizeof p,&p)&&SetPixelFormat(image,w.fmt,&p),"copy pixel format");
 }
 HGLRC other=argc>2?wglCreateContext(image):w.rc;
 require(other&&wglMakeCurrent(nullptr,nullptr),"detach");
 if(other!=w.rc)require(wglShareLists(w.rc,other),"share");
 puts("bind target");require(wglMakeCurrent(image,other),"offscreen");puts("bound");
 GLint z=0,s=0,a=0;glGetIntegerv(GL_DEPTH_BITS,&z);glGetIntegerv(GL_STENCIL_BITS,&s);glGetIntegerv(GL_ALPHA_BITS,&a);
 printf("pbuffer=%d depth=%d stencil=%d alpha=%d\n",!!pb,z,s,a);
 glClearColor(.25,.5,.75,.5);glClearDepth(.375);glClearStencil(23);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
 glFlush();require(wglMakeCurrent(nullptr,nullptr)&&wglMakeCurrent(w.dc,w.rc),"restore real dc");
 glClearDepth(.875);glClearStencil(71);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
 glFlush();require(wglMakeCurrent(nullptr,nullptr)&&wglMakeCurrent(image,other),"offscreen again");
 unsigned char st=0,rgba[4]={};float d=0;
 glReadPixels(170,151,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&d);
 glReadPixels(170,151,1,1,GL_STENCIL_INDEX,GL_UNSIGNED_BYTE,&st);
 glReadPixels(170,151,1,1,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
 printf("depth=%f stencil=%u rgba=%u %u %u %u error=%x\n",d,st,rgba[0],rgba[1],rgba[2],rgba[3],glGetError());
 require(wglMakeCurrent(nullptr,nullptr)&&wglMakeCurrent(w.dc,w.rc),"restore");
 if(other!=w.rc)require(wglDeleteContext(other),"drop");
 if(pb){int rel=release(pb,image);int del=destroy(pb);printf("released=%d destroyed=%d\n",rel,del);require(rel==1&&del,"pbuffer release");}else{ReleaseDC(h,image);DestroyWindow(h);}
 require(d>.374&&d<.376&&st==23&&abs(64-rgba[0])<=1&&abs(128-rgba[3])<=1,"offscreen values");
 DWORD handles=0;GetProcessHandleCount(GetCurrentProcess(),&handles);
 printf("iteration=%d handles=%lu gdi=%lu user=%lu\n",i,handles,GetGuiResources(GetCurrentProcess(),0),GetGuiResources(GetCurrentProcess(),1));
 }
 puts("PASS offscreen65");
}
