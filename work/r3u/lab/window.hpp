#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <cstdio>
#include <cstdlib>
static void require(bool valid,const char* message){
    if(!valid){fprintf(stderr,"FAIL %s, winerror=%lu\n",message,GetLastError());exit(2);}
}
struct Window {
    HWND w=CreateWindowExA(0,"STATIC","GPU check",WS_POPUP,0,0,96,96,nullptr,nullptr,nullptr,nullptr);
    HDC dc=GetDC(w);
    HGLRC rc=nullptr;
    int fmt;
    Window(){
        require(w&&dc,"window");
        PIXELFORMATDESCRIPTOR p={};
        p.nSize=sizeof p;p.nVersion=1;p.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;
        p.iPixelType=PFD_TYPE_RGBA;p.cColorBits=24;p.cDepthBits=24;p.cStencilBits=8;
        fmt=ChoosePixelFormat(dc,&p);
        require(fmt>0 && DescribePixelFormat(dc,fmt,sizeof p,&p) && SetPixelFormat(dc,fmt,&p),"pixel format");
        printf("format=%d flags=%lx\n",fmt,p.dwFlags);
        rc=wglCreateContext(dc);require(rc!=nullptr,"wglCreateContext");
    }
    ~Window(){
        if(wglGetCurrentContext()==rc)wglMakeCurrent(nullptr,nullptr);
        wglDeleteContext(rc);ReleaseDC(w,dc);DestroyWindow(w);
    }
};
