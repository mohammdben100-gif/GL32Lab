#include "window.hpp"
#include <algorithm>
#include <vector>
#include <cmath>
int main(){
    SetErrorMode(3);
    Window w;require(wglMakeCurrent(w.dc,w.rc),"context");
    auto fence=(PFNGLFENCESYNCPROC)wglGetProcAddress("glFenceSync");
    auto wait=(PFNGLCLIENTWAITSYNCPROC)wglGetProcAddress("glClientWaitSync");
    auto drop=(PFNGLDELETESYNCPROC)wglGetProcAddress("glDeleteSync");
    require(fence&&wait&&drop,"sync handles");
    LARGE_INTEGER freq;QueryPerformanceFrequency(&freq);
    std::vector<double> elapsed[3];
    for(int k=0;k<10;++k)for(int j=0;j<3;++j){
        int mode=(k+j)%3;glFinish();LARGE_INTEGER a,b;QueryPerformanceCounter(&a);
        for(int i=0;i<80;++i){
            glClearColor(float(i)/80,.5f,.1f,1);glClear(GL_COLOR_BUFFER_BIT);
            if(mode==1)glFinish();
            if(mode==2){
                auto f=fence(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
                require(f&&wait(f,0,0)==GL_ALREADY_SIGNALED,"real fence");drop(f);
            }
        }
        glFinish();QueryPerformanceCounter(&b);
        if(k)elapsed[mode].push_back(double(b.QuadPart-a.QuadPart)*1e6/(80*freq.QuadPart));
        GLubyte rgb[4]={};glReadPixels(1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,rgb);
        require(abs(rgb[0]-252)<=1&&abs(rgb[1]-128)<=1&&abs(rgb[2]-26)<=1&&!glGetError(),"benchmark pixels");
    }
    for(int i=0;i<3;++i){
        std::sort(elapsed[i].begin(),elapsed[i].end());
        printf("mode=%d us_per_clear=%.3f\n",i,elapsed[i][4]);
    }
}
