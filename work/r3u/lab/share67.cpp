#include "window.hpp"
#include <cstring>
#include <cstdint>
using Make=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
static HGLRC WINAPI viaICD(HDC dc,HGLRC parent,const int*){
 auto rc=wglCreateContext(dc);
 if(rc&&parent&&!wglShareLists(parent,rc)){wglDeleteContext(rc);return nullptr;}
 return rc;
}
#define FN(s,n) ((PFNGL##s##PROC)wglGetProcAddress("gl"#n))
static void verify(GLuint t,unsigned char r){
 unsigned char got[4]={};glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,got);
 printf("t=%u rgba=%u,%u,%u,%u\n",t,got[0],got[1],got[2],got[3]);
 require(!glGetError()&&got[0]==r&&got[1]==58&&got[2]==203&&got[3]==255,"GPU texture bytes");
}
static void writePixel(unsigned char r){
 unsigned char v[]={r,58,203,255};glTexSubImage2D(GL_TEXTURE_2D,0,0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,v);glFinish();require(!glGetError(),"subimage");
}
struct Visit {HDC dc; HGLRC rc; GLuint t;HANDLE sent,ack;};
static DWORD WINAPI worker(LPVOID user){
 auto& x=*(Visit*)user;
 if(!wglMakeCurrent(x.dc,x.rc))return 1;
 glBindTexture(GL_TEXTURE_2D,x.t);
 for(int i=0;i<24;i++){
    writePixel(82+i);SetEvent(x.sent);
    if(WaitForSingleObject(x.ack,10000)!=WAIT_OBJECT_0)return 2;
    glBindTexture(GL_TEXTURE_2D,x.t);verify(x.t,117+i);
 }
 return wglMakeCurrent(nullptr,nullptr)?0:3;
}
int main(int argc,char**argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w,z;require(wglMakeCurrent(w.dc,w.rc),"bootstrap");
 require(argc==2||argc==3,"args");const char* mode=argv[1];
 auto create=(Make)wglGetProcAddress("gl32LabCreateTranslatedV2");
 auto pub=(Make)wglGetProcAddress("wglCreateContextAttribsARB");
 if(argc==3){require(!create&&!strcmp(argv[2],"raw"),"unexpected library");create=viaICD;}
 else require(create&&pub,"entry");
 bool dx=wglGetProcAddress("gl32LabD3DInfoV2")!=nullptr;
 int attr[]={0x2091,3,0x2092,2,0x9126,1,0};
 bool explicitShare=!strcmp(mode,"lists");
 if(!strcmp(mode,"invalid")){
    int bad[]={0x2091,3,0x2092,2,0x9126,4,0};
    require(!pub(w.dc,0,bad)&&GetLastError()==0x2096,"invalid profile");
    int flags[]={0x2091,2,0x2092,1,0x2094,2,0};
    require(!pub(w.dc,0,flags)&&GetLastError()==0x2095,"invalid forward version");
    require(!create(z.dc,(HGLRC)(uintptr_t)7,attr)&&GetLastError()==ERROR_INVALID_HANDLE,"invalid share");
    require(wglGetCurrentContext()==w.rc,"preserve context");
 }else if(!strcmp(mode,"switch")){
    auto a=create(w.dc,0,attr);require(a&&wglMakeCurrent(w.dc,a),"producer");
    glViewport(4,3,27,29);glClearColor(1,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
    puts("bind secondary");require(wglMakeCurrent(z.dc,a)&&wglGetCurrentDC()==z.dc,"second drawable");
    puts("secondary bound");
    GLint v[4]={};glGetIntegerv(GL_VIEWPORT,v);require(v[0]==4&&v[1]==3&&v[2]==27&&v[3]==29,"viewport intact");
    glClearColor(0,1,0,1);glClear(GL_COLOR_BUFFER_BIT);
    GLubyte px[4]={};glReadPixels(1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);require(px[1]==255&&px[0]==0,"green");
    puts("restore primary");require(wglMakeCurrent(w.dc,a),"restore");puts("primary restored");
    glReadPixels(1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);require(px[0]==255&&px[1]==0&&!glGetError(),"first drawable intact");
    require(wglMakeCurrent(0,0)&&wglDeleteContext(a),"delete");
 }else if(!strcmp(mode,"lookup")){
    require(wglGetProcAddress("glGetError")&&wglGetProcAddress("glGetIntegerv"),"core lookup");
    require(!wglGetProcAddress("glInvalidProc67"),"unknown name");
 }else{
    auto a=create(w.dc,0,attr);require(a&&wglMakeCurrent(w.dc,a),"producer");
    GLuint t=0,b=0,vao=0;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);
    GLubyte v[4]={19,58,203,255};glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,v);
    FN(GENBUFFERS,GenBuffers)(1,&b);FN(BINDBUFFER,BindBuffer)(GL_ARRAY_BUFFER,b);
    GLuint src[]={0xffffffffu,0x80000001u,17,923},dst[4]={};
    FN(BUFFERDATA,BufferData)(GL_ARRAY_BUFFER,sizeof src,src,GL_DYNAMIC_DRAW);
    if(argc==2){FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);}
    glViewport(1,2,31,32);glFinish();require(!glGetError(),"producer data");
    attr[5]=2;
    auto child=create(z.dc,explicitShare?nullptr:a,attr);require(child!=nullptr,"create shared");
    if(explicitShare)require(wglShareLists(a,child),"share lists");
    require(wglGetCurrentContext()==a,"keep producer");
    require(wglMakeCurrent(z.dc,child),"switch to consumer");
    GLint view[4]={};glGetIntegerv(GL_VIEWPORT,view);
    require(view[2]==96&&view[3]==96&&(argc==3||!FN(ISVERTEXARRAY,IsVertexArray)(vao)),"state local");
    require(glIsTexture(t)&&FN(ISBUFFER,IsBuffer)(b),"shared names");
    glBindTexture(GL_TEXTURE_2D,t);verify(t,19);writePixel(20);
    FN(BINDBUFFER,BindBuffer)(GL_ARRAY_BUFFER,b);
    FN(GETBUFFERSUBDATA,GetBufferSubData)(GL_ARRAY_BUFFER,0,sizeof dst,dst);
    require(!memcmp(src,dst,sizeof dst)&&!glGetError(),"buffer contents");
    GLuint next=0;glGenTextures(1,&next);require(next&&next!=t,"unique name");
    require(wglMakeCurrent(w.dc,a),"producer again");
    glGetIntegerv(GL_VIEWPORT,view);require(view[2]==31&&view[3]==32,"restore viewport");
    glBindTexture(GL_TEXTURE_2D,t);verify(t,20);
    if(!strcmp(mode,"thread")){
        Visit x={z.dc,child,t,CreateEventA(nullptr,FALSE,FALSE,nullptr),CreateEventA(nullptr,FALSE,FALSE,nullptr)};
        HANDLE th=CreateThread(nullptr,0,worker,&x,0,nullptr);require(th&&x.sent&&x.ack,"thread");
        for(int i=0;i<24;i++){
            require(WaitForSingleObject(x.sent,12000)==WAIT_OBJECT_0,"signal");
            glBindTexture(GL_TEXTURE_2D,t);verify(t,82+i);writePixel(117+i);SetEvent(x.ack);
        }
        DWORD code=1;require(WaitForSingleObject(th,12000)==WAIT_OBJECT_0&&GetExitCodeThread(th,&code)&&!code,"join");
        CloseHandle(x.sent);CloseHandle(x.ack);CloseHandle(th);
    }
    if(!strcmp(mode,"lifetime")){
        glDeleteTextures(1,&t);FN(DELETEBUFFERS,DeleteBuffers)(1,&b);require(!glIsTexture(t)&&!FN(ISBUFFER,IsBuffer)(b),"deleted name");
    }
    puts("delete producer");require(wglMakeCurrent(z.dc,child)&&wglDeleteContext(a),"delete producer");puts("producer gone");
    if(!strcmp(mode,"lifetime")){
        require(!glIsTexture(t)&&!FN(ISBUFFER,IsBuffer)(b),"deleted shared name");verify(t,20);
        puts("read deleted buffer");memset(dst,0,sizeof dst);FN(GETBUFFERSUBDATA,GetBufferSubData)(GL_ARRAY_BUFFER,0,sizeof dst,dst);
        require(!memcmp(src,dst,sizeof dst)&&!glGetError(),"bound storage retained");
    }else{require(glIsTexture(t),"survives creator");verify(t,!strcmp(mode,"thread")?140:20);}
    puts("unbind child");glBindTexture(GL_TEXTURE_2D,0);FN(BINDBUFFER,BindBuffer)(GL_ARRAY_BUFFER,0);
    puts("drop child");
    require(!glGetError()&&wglMakeCurrent(nullptr,nullptr)&&wglDeleteContext(child),"teardown");
 }
 printf("backend=%s\nPASS %s\n",dx?"dx":"icd",mode);
}
