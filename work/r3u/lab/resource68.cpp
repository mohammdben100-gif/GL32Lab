#include "window.hpp"
#include <cstring>
int main(){
 SetErrorMode(3);setbuf(stdout,nullptr);Window a,b;
 require(wglMakeCurrent(a.dc,a.rc),"activate");
 auto put=[](float red,double depth,int stencil){
    glClearColor(red,0.25f,1-red,1);glClearDepth(depth);glClearStencil(stencil);
    glClear(GL_COLOR_BUFFER_BIT|GL_STENCIL_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    require(!glGetError(),"fill");
 };
 auto check=[](int red,float depth,int stencil){
    GLubyte c[4]={};float z=-1;GLint s=0;GLint view[4]={};
    glReadPixels(11,12,1,1,GL_RGBA,GL_UNSIGNED_BYTE,c);
    glReadPixels(11,12,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);
    glReadPixels(11,12,1,1,GL_STENCIL_INDEX,GL_INT,&s);
    glGetIntegerv(GL_VIEWPORT,view);GLenum e=glGetError();
    printf("r=%u g=%u z=%.8f s=%d v=%d error=%x\n",c[0],c[1],z,s,view[2],e);
    require(!e&&c[0]==red&&c[1]==64&&s==stencil&&z-depth<0.000001f&&depth-z<0.000001f&&view[2]==23,"restored");
 };
 glViewport(5,6,23,21);put(1,0.375,215);
 require(wglMakeCurrent(b.dc,a.rc)&&wglGetCurrentDC()==b.dc,"secondary");
 put(0,0.75,67);
 for(int i=0;i<4;i++){
    glEnable(GL_SCISSOR_TEST);glScissor(2,3,1,2);glDepthMask(0);glStencilMask(0);glColorMask(0,0,0,0);
    require(wglMakeCurrent(a.dc,a.rc)&&wglGetCurrentDC()==a.dc,"primary");
    check(255,0.375f,215);
    GLboolean mask[4]={1,1,1,1};glGetBooleanv(GL_COLOR_WRITEMASK,mask);
    require(glIsEnabled(GL_SCISSOR_TEST)&&!mask[0]&&!mask[1]&&!mask[2]&&!mask[3],"preserve masks");
    require(wglMakeCurrent(b.dc,a.rc),"again");check(0,0.75f,67);
 }
 auto swap=(BOOL(WINAPI*)(HDC))GetProcAddress(GetModuleHandleA("opengl32.dll"),"wglSwapBuffers");
 require(swap&&swap(b.dc)&&wglGetCurrentContext()==a.rc&&wglGetCurrentDC()==b.dc,"present");
 require(wglMakeCurrent(a.dc,a.rc),"return");check(255,0.375f,215);
 require(wglMakeCurrent(nullptr,nullptr),"release");puts("PASS resource68");
}
