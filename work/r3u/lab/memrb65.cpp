#include "window.hpp"
#include <psapi.h>
#include <cstdlib>
int main(int argc,char** argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;require(argc==3&&wglMakeCurrent(w.dc,w.rc),"bind");
 auto gen=(PFNGLGENRENDERBUFFERSEXTPROC)wglGetProcAddress("glGenRenderbuffersEXT");
 auto bind=(PFNGLBINDRENDERBUFFEREXTPROC)wglGetProcAddress("glBindRenderbufferEXT");
 auto storage=(PFNGLRENDERBUFFERSTORAGEEXTPROC)wglGetProcAddress("glRenderbufferStorageEXT");
 auto del=(PFNGLDELETERENDERBUFFERSEXTPROC)wglGetProcAddress("glDeleteRenderbuffersEXT");
 auto exists=(PFNGLISRENDERBUFFEREXTPROC)wglGetProcAddress("glIsRenderbufferEXT");
 GLenum fmt=atoi(argv[1])?GL_DEPTH_COMPONENT24:GL_STENCIL_INDEX8;
 int mode=atoi(argv[2]);GLuint ids[2]{};
 for(int i=0;i<128;++i){
    if(!i||mode!=3)gen(2,ids);
    for(int j=0;j<2;++j){
        bind(GL_RENDERBUFFER,ids[j]);
        storage(GL_RENDERBUFFER,fmt,192,j?192:96);
        if(mode==1)storage(GL_RENDERBUFFER,fmt,1,1);
        if(mode==2)bind(GL_RENDERBUFFER,0);
    }
    if(mode!=3||i==127){
        del(2,ids);
        require(!exists(ids[0])&&!exists(ids[1]),"deleted");
    }
    glFinish();require(glGetError()==0,"GL error");
    if(i==7||i==127){
        PROCESS_MEMORY_COUNTERS_EX m{};
        require(GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&m,sizeof m),"counters");
        printf("fmt=%x mode=%d i=%d private=%llu\n",fmt,mode,i+1,(unsigned long long)m.PrivateUsage);
    }
 }
 return 0;
}
