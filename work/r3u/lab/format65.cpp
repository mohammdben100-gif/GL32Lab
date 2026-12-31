#include "window.hpp"
#include <cstring>
#include <initializer_list>
#define EXT(n,t) ((PFNGL##t##EXTPROC)wglGetProcAddress("gl" #n "EXT"))
int main(int argc,char** argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;require(wglMakeCurrent(w.dc,w.rc),"bind");require(argc==2,"format");
 printf("driver=%s packed=%d\n",glGetString(GL_VERSION),strstr((const char*)glGetString(GL_EXTENSIONS),"GL_EXT_packed_depth_stencil")!=nullptr);
 GLuint rb=0;EXT(GenRenderbuffers,GENRENDERBUFFERS)(1,&rb);EXT(BindRenderbuffer,BINDRENDERBUFFER)(GL_RENDERBUFFER,rb);
 GLenum f=strtol(argv[1],nullptr,16);
 printf("alloc 0x%x\n",f);EXT(RenderbufferStorage,RENDERBUFFERSTORAGE)(GL_RENDERBUFFER,f,192,96);
 printf("storage error=0x%x\n",glGetError());
 for(auto key:{GL_RENDERBUFFER_WIDTH,GL_RENDERBUFFER_DEPTH_SIZE,GL_RENDERBUFFER_STENCIL_SIZE}){
   GLint v=0;EXT(GetRenderbufferParameteriv,GETRENDERBUFFERPARAMETERIV)(GL_RENDERBUFFER,key,&v);printf("%x=%d e=%x\n",key,v,glGetError());}
 EXT(DeleteRenderbuffers,DELETERENDERBUFFERS)(1,&rb);
}
