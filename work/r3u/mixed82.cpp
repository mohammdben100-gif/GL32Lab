#define GL32_APP_TEST
#include "lab/probe5.cpp"
#undef main
using Creator82=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
int main(int argc,char**argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;require(argc==2&&wglMakeCurrent(w.dc,w.rc),"bootstrap");
 require(GetFileAttributesW(L"GL32-D3D11.enable")==INVALID_FILE_ATTRIBUTES,"marker-free process");
 string mode=argv[1],vendor=(const char*)glGetString(GL_VENDOR),version=(const char*)glGetString(GL_VERSION);
 require(vendor.find("Intel")!=string::npos&&!wglGetProcAddress("gl32LabD3DInfoV2"),"hardware bootstrap");
 auto real=(Creator82)wglGetProcAddress("wglCreateContextAttribsARB");
 auto engine=(Creator82)wglGetProcAddress("gl32LabCreateEngineContext");
 require(real&&engine,"translation policy entry");
 int mask=mode.find("core")!=string::npos?1:2,a[]={0x2091,3,0x2092,2,0x9126,mask,0};
 bool detached=mode.find("detach")!=string::npos;
 glViewport(2,3,47,51);glClearColor(0,1,0,1);glClear(GL_COLOR_BUFFER_BIT);glFinish();ok("native");
 if(detached)require(wglMakeCurrent(nullptr,nullptr),"detach");
 auto prior=wglGetCurrentContext();
 HGLRC rc=engine(w.dc,nullptr,a);
 require(rc&&rc!=w.rc&&wglGetCurrentContext()==prior,"translated allocation");
 require(!engine(w.dc,w.rc,a)&&GetLastError()==ERROR_INVALID_OPERATION&&wglGetCurrentContext()==prior,"reject cross-device sharing");
 require(wglMakeCurrent(w.dc,rc)&&wglGetCurrentContext()==rc&&wglGetCurrentDC()==w.dc,"engine bind");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"engine dispatch");
 auto advertised=(const char*)glGetString(GL_VERSION);require(advertised&&strstr(advertised,"experimental"),"truthful experimental renderer");
 printf("boot=%s engine=%s\n",version.c_str(),advertised);
 require(!real(w.dc,nullptr,a)&&GetLastError()==0x2095&&wglGetCurrentContext()==rc,"public gate and current");
 U vao=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 setup();auto p=program(v4,"#version 150\nout vec4 c;void main(){c=vec4(0.25,0.5,0.75,1.0);}");
 FN(USEPROGRAM,UseProgram)(p);zero4();draw5();pixel(36,34,64,128,191);
 U tex=0;glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
 GLubyte data[]={245,14,70,255};glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,data);glFinish();ok("write");
 a[5]=3-mask;auto shared=engine(w.dc,rc,a);require(shared&&wglGetCurrentContext()==rc,"translated share");
 for(int k=0;k<5;k++){
    require(wglMakeCurrent(w.dc,w.rc)&&wglGetCurrentContext()==w.rc&&wglGetCurrentDC()==w.dc,"back to native");
    require(version==(const char*)glGetString(GL_VERSION)&&!wglGetProcAddress("gl32LabD3DInfoV2"),"native dispatch");
    GLint view[4]={};glGetIntegerv(GL_VIEWPORT,view);require(view[0]==2&&view[1]==3&&view[2]==47&&view[3]==51,"native state");
    glClearColor(0,1,0,1);glClear(GL_COLOR_BUFFER_BIT);pixel(12,14,0,255,0);ok("native pixel");
    require(wglMakeCurrent(w.dc,rc)&&wglGetCurrentContext()==rc,"resume engine");
    zero4();draw5();pixel(36,34,64,128,191);
 }
 drop(p);
 require(wglMakeCurrent(w.dc,shared)&&glIsTexture(tex),"shared context");
 glBindTexture(GL_TEXTURE_2D,tex);require(wglDeleteContext(rc)&&wglGetCurrentContext()==shared,"inactive engine delete");
 GLubyte copy[4]={};glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,copy);
 require(!memcmp(copy,data,4),"texture after owner deletion");glDeleteTextures(1,&tex);ok("shared cleanup");
 require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(shared),"delete translated while native");
 require(wglGetCurrentContext()==w.rc&&version==(const char*)glGetString(GL_VERSION),"restore");
 printf("PASS mixed82 %s rendered=6 switches=5\n",mode.c_str());
}
