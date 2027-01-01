#define GL32_APP_TEST
#include "lab/probe5.cpp"
#undef main
#include <algorithm>
#include <array>
using Create96=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
int main(int argc,char**argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;
 require(argc==2&&wglMakeCurrent(w.dc,w.rc),"bootstrap");
 require(strstr((const char*)glGetString(GL_VENDOR),"Intel")!=nullptr,"hardware");
 auto create=(Create96)wglGetProcAddress("gl32LabCreateEngineContext");
 bool core=string(argv[1]).find("core")==0;
 int a[]={0x2091,3,0x2092,2,0x9126,core?1:2,0};
 require(create&&wglMakeCurrent(nullptr,nullptr),"creator");
 auto rc=create(w.dc,nullptr,a);
 require(rc&&wglMakeCurrent(w.dc,rc),"candidate");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx&&counters5().vendor==0x8086,"Intel D3D");
 string mode=string(argv[1]).substr(string(argv[1]).find('-')+1);
 U vao=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 setup();I source=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&source);
 auto peer=create(w.dc,rc,a);require(peer!=nullptr,"shared");
 string ver=core?"#version 150 core\n":"#version 150 compatibility\n";
 U prog=program(v4,ver+"out vec4 c;void main(){c=vec4(gl_DepthRange.near,gl_DepthRange.far,0,1);}");
 auto paint=[&](const char* tag,int r,int g){
    zero4();auto b=counters5();glDrawArrays(GL_TRIANGLES,0,3);ok("render");
    auto e=counters5();pixel(35,31,r,g,0);
    printf("%s uploads=%u binds=%u copies=%u reads=%u layouts=%u compiled=%u\n",tag,e.uploads-b.uploads,e.binds-b.binds,e.copies-b.copies,e.reads-b.reads,e.layouts-b.layouts,e.compiled-b.compiled);
    require(e.reads==b.reads&&e.copies==b.copies,"draw path");
 };
 auto bounce=[&](){
    require(wglMakeCurrent(w.dc,peer),"peer");
    glDepthRange(0.25,0.75);ok("other state");
    require(wglMakeCurrent(w.dc,rc),"consumer");
 };
 paint("cold",0,255);paint("same",0,255);
 for(int i=0;i<3;i++){bounce();paint("handoff",0,255);}
 glDepthRange(1,0);bounce();paint("pending",255,0);bounce();paint("restored",255,0);
 glDepthRange(0,1);paint("change",0,255);
 require(wglDeleteContext(peer),"peer drop");
 FN(USEPROGRAM,UseProgram)(0);FN(DELETEPROGRAM,DeleteProgram)(prog);
 FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);U vb=U(source);FN(DELETEBUFFERS,DeleteBuffers)(1,&vb);
 ok("cleanup");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"drop");
 printf("PASS handoff148 %s frames=8\n",argv[1]);
}
