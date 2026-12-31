#include "lab/window.hpp"
#include <cstring>
#include <initializer_list>
#include "lab/labapi.h"
#include "lab/dxstats.h"
#undef CreateWindow
int main(){
    SetErrorMode(3);setbuf(stdout,nullptr);
    HMODULE s=LoadLibraryW(L"SDL2.dll");require(s,"SDL2 load");
#define FETCH(f,r,...) auto f=reinterpret_cast<r(__cdecl*)(__VA_ARGS__)>(GetProcAddress(s,"SDL_"#f));require(f,#f)
    FETCH(Init,int,unsigned);FETCH(Quit,void,void);FETCH(GetError,const char*,void);
    FETCH(CreateWindow,void*,const char*,int,int,int,int,unsigned);FETCH(DestroyWindow,void,void*);
    FETCH(GL_SetAttribute,int,int,int);FETCH(GL_CreateContext,void*,void*);FETCH(GL_DeleteContext,void,void*);
    FETCH(GL_ResetAttributes,void,void);FETCH(GL_GetProcAddress,void*,const char*);FETCH(GL_SwapWindow,void,void*);
    require(Init(0x20)==0,"SDL init");
    for(int profile:{0}){
        GL_ResetAttributes();
        require(!GL_SetAttribute(17,profile?3:2)&&!GL_SetAttribute(18,profile?2:1)&&!GL_SetAttribute(21,profile),"attributes");
        void* w=CreateWindow("OpenGL validation",0,0,48,48,0x2|0x8);
        void* c=w?GL_CreateContext(w):nullptr;
        printf("bits=%d profile=%s ",int(sizeof(void*)*8),profile==1?"core32":profile==2?"compat32":"legacyRequest");
        if(!c){
            printf("blocked=%s\n",GetError());
            require(profile!=0,"legacy context");
        }else{
            auto get=(decltype(&::glGetString))GL_GetProcAddress("glGetString");
            auto clear=(decltype(&::glClear))GL_GetProcAddress("glClear");
            auto color=(decltype(&::glClearColor))GL_GetProcAddress("glClearColor");
            auto read=(decltype(&::glReadPixels))GL_GetProcAddress("glReadPixels");
            auto error=(decltype(&::glGetError))GL_GetProcAddress("glGetError");
            auto info=(Inspect)GL_GetProcAddress("gl32LabInspectV1");
            auto dx=(DXInfo)GL_GetProcAddress("gl32LabD3DInfoV2");
            printf("get=%d clear=%d color=%d read=%d error=%d inspect=%d dx=%d ",!!get,!!clear,!!color,!!read,!!error,!!info,!!dx);
            require(get&&color&&clear&&read&&error,"GL entry points");
            require(!info&&dx,"D3D bridge");
            DXStats st{};require(dx(&st)&&st.vendor==0x8086,"Intel");
            auto version=(const char*)get(GL_VERSION);
            printf("vendor=%04x actual=%s ",st.vendor,version?version:"null");
            require(version&&!strncmp(version,"0.6",3),"unexpected version");
            GLubyte data[4]={};
            color(.25f,.75f,.5f,1);clear(GL_COLOR_BUFFER_BIT);read(12,12,1,1,GL_RGBA,GL_UNSIGNED_BYTE,data);
            printf("rgb=%d,%d,%d\n",data[0],data[1],data[2]);
            require(abs(data[0]-64)<=1&&abs(data[1]-191)<=1&&abs(data[2]-128)<=1&&!error(),"SDL2 drawing");
            GL_SwapWindow(w);require(!error(),"post-swap GL error");GL_DeleteContext(c);
        }
        if(w)DestroyWindow(w);
    }
    Quit();FreeLibrary(s);puts("sdl=PASS");return 0;
}
