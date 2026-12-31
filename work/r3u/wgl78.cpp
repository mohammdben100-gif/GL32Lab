#include "lab/window.hpp"
using Make78=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
int main(){
    SetErrorMode(3);setbuf(stdout,nullptr);Window w;
    require(wglMakeCurrent(w.dc,w.rc),"bootstrap");
    auto pub=(Make78)wglGetProcAddress("wglCreateContextAttribsARB");
    auto priv=(Make78)wglGetProcAddress("gl32LabCreateTranslatedV2");
    require(pub&&priv,"creators");
    int a[]={0x2091,3,0x2092,2,0x9126,1,0x2094,0,0};
    unsigned errors=0,total=0;
    auto negative=[&](HDC dc,DWORD wanted){
        auto old=wglGetCurrentContext();auto oldDC=wglGetCurrentDC();
        SetLastError(0);auto rc=pub(dc,nullptr,a);auto actual=GetLastError();
        ++total;
        if(rc||actual!=wanted||old!=wglGetCurrentContext()||oldDC!=wglGetCurrentDC()){
            printf("case %u wanted=%lx got=%lx rc=%p\n",total,wanted,actual,rc);++errors;
        }
        if(rc)require(wglDeleteContext(rc),"release unexpected context");
    };
    for(int phase=0;phase<2;phase++){
        if(phase)require(wglMakeCurrent(nullptr,nullptr),"release bootstrap");
        negative(nullptr,ERROR_DC_NOT_FOUND);
        for(int mask=0;mask<=4;mask++){
            a[5]=mask;negative(w.dc,mask==1||mask==2?0x2095:0x2096);
        }
        a[5]=1;a[7]=8;negative(w.dc,ERROR_INVALID_PARAMETER);
        a[6]=0x7fff;negative(w.dc,ERROR_INVALID_PARAMETER);
        a[6]=0x2094;a[7]=2;a[1]=2;a[3]=1;negative(w.dc,0x2095);
        a[7]=0;a[1]=3;a[3]=-1;negative(w.dc,0x2095);a[3]=2;
        for(int k=1;k<=2;k++){
            a[5]=k;auto old=wglGetCurrentContext();auto rc=priv(w.dc,nullptr,a);
            require(rc&&old==wglGetCurrentContext(),"independent private profile");
            require(wglDeleteContext(rc),"destroy private");
        }
    }
    require(wglMakeCurrent(w.dc,w.rc)&&glGetString(GL_VERSION)&&glGetError()==GL_NO_ERROR,"restore");
    printf("checked %u failures %u version %s\n",total,errors,glGetString(GL_VERSION));
    require(!errors,"attribute errors and unchanged current DC/RC");
    puts("PASS wgl78");
}
