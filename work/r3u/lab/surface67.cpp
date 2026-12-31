#include "window.hpp"
int main(){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w,z;
 require(wglMakeCurrent(w.dc,w.rc),"first");
 puts("first bound");require(wglShareLists(w.rc,z.rc),"share");
 glViewport(4,3,27,29);glClearColor(1,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
 glFinish();require(!glGetError(),"original");
 auto transfer=[](HGLRC src,HGLRC dst){
    BOOL x=wglCopyContext(src,dst,GL_ALL_ATTRIB_BITS);
    printf("copy=%d err=%lu\n",x,GetLastError());
    if(!x){x=wglCopyContext(src,dst,GL_VIEWPORT_BIT);printf("copy viewport=%d err=%lu\n",x,GetLastError());}
 };
 puts("release after draw");require(wglMakeCurrent(nullptr,nullptr),"release");
 puts("transfer");transfer(w.rc,z.rc);require(wglMakeCurrent(z.dc,z.rc),"second");
 GLint v[4]={};glGetIntegerv(GL_VIEWPORT,v);printf("view=%d,%d,%d,%d\n",v[0],v[1],v[2],v[3]);
 GLfloat color[4];glGetFloatv(GL_COLOR_CLEAR_VALUE,color);printf("red=%.2f\n",color[0]);
 glClearColor(0,1,0,1);glClear(GL_COLOR_BUFFER_BIT);glFinish();
 require(wglMakeCurrent(nullptr,nullptr),"release again");transfer(z.rc,w.rc);require(wglMakeCurrent(w.dc,w.rc),"back");GLubyte px[4]={};glReadPixels(1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);
 printf("first pixel=%d,%d\n",px[0],px[1]);
 require(px[0]==255&&!px[1]&&v[0]==4&&v[1]==3&&v[2]==27&&v[3]==29&&color[0]==1&&!glGetError(),"copy GL state");
 puts("PASS surface");
}
