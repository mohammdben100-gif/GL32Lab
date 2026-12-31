#include "window.hpp"
#include <cstring>
using Create=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
struct Job {HDC dc; HGLRC c;bool busy;};
static DWORD WINAPI worker(void* arg){
 auto j=*static_cast<Job*>(arg);
 if(wglGetCurrentContext())return 10;
 BOOL yes=wglMakeCurrent(j.dc,j.c);
 if(j.busy)return yes?11:0;
 if(!yes||wglGetCurrentContext()!=j.c)return 12;
 GLint v[4]={};glGetIntegerv(GL_VIEWPORT,v);
 if(v[2]!=47||v[3]!=51||glGetError())return 13;
 return wglMakeCurrent(nullptr,nullptr)?0:14;
}
static void transfer(HDC d,HGLRC c,bool busy){
 Job job{d,c,busy};HANDLE h=CreateThread(nullptr,0,worker,&job,0,nullptr);
 require(h&&WaitForSingleObject(h,15000)==WAIT_OBJECT_0,"handoff timeout");
 DWORD code=0;require(GetExitCodeThread(h,&code),"thread result");CloseHandle(h);
 printf("busy=%d thread=%lu\n",busy,code);require(!code,"thread ownership");
}
int main(){
 setvbuf(stdout,nullptr,_IONBF,0);Window w;require(wglMakeCurrent(w.dc,w.rc),"bootstrap");
 auto make=(Create)wglGetProcAddress("gl32LabCreateTranslatedV2");
 auto pub=(Create)wglGetProcAddress("wglCreateContextAttribsARB");
 require(make&&pub,"private profile creator");
 bool dx=wglGetProcAddress("gl32LabD3DInfoV2")!=nullptr;
 int attr[]={0x2091,3,0x2092,2,0x9126,3,0};
 require(!make(w.dc,nullptr,attr)&&GetLastError()==0x2096,"bad mask");
 require(!make(nullptr,nullptr,attr)&&GetLastError()==ERROR_INVALID_HANDLE,"bad DC");
 attr[5]=1;require(!pub(w.dc,nullptr,attr)&&GetLastError()==0x2095,"public guard");
 HGLRC a=make(w.dc,nullptr,attr);require(a&&wglGetCurrentContext()==w.rc,"create core, retain bootstrap");
 require(wglMakeCurrent(w.dc,a),"bind core");printf("version=%s\n",glGetString(GL_VERSION));
 require(strncmp((const char*)glGetString(GL_VERSION),"3.2",3)!=0,"legacy version retained");
 require(!wglGetProcAddress("glWindowPos2f"),"removed function in Core");
 if(!dx){glDrawArrays(GL_TRIANGLES,0,3);require(glGetError()==GL_INVALID_OPERATION,"require VAO");}
 glViewport(0,0,47,51);
 GLuint t=0;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);
 GLubyte rgba[4]={13,59,244,255};glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
 glFinish();require(!glGetError(),"texture write");
 transfer(w.dc,a,true);require(wglGetCurrentContext()==a,"retain context");
 attr[5]=2;
 auto b=make(w.dc,a,attr);require(b&&wglMakeCurrent(w.dc,b),"activate shared compatibility");
 {
 require(glIsTexture(t),"shared texture");glBindTexture(GL_TEXTURE_2D,t);
 GLubyte copy[4]={};glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,copy);
 require(!memcmp(copy,rgba,4)&&!glGetError(),"shared contents");
 }
 transfer(w.dc,a,false);
 require(wglDeleteContext(a)&&wglGetCurrentContext()==b,"delete producer");
 require(glIsTexture(t),"survive producer");glDeleteTextures(1,&t);
 glViewport(0,0,96,96);glClearColor(.25f,.5f,.75f,1);glClear(GL_COLOR_BUFFER_BIT);
 GLubyte px[4]{};glReadPixels(20,20,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);
 printf("pixel=%u,%u,%u shared=1\n",px[0],px[1],px[2]);
 require(abs(px[0]-64)<=1&&abs(px[1]-128)<=1&&abs(px[2]-191)<=1&&!glGetError(),"render");
 require(wglMakeCurrent(nullptr,nullptr)&&wglDeleteContext(b),"teardown");
 puts("PASS context65");
}
