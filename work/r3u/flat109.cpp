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
 bool core=string(argv[1])=="core";
 int a[]={0x2091,3,0x2092,2,0x9126,core?1:2,0};
 require(create&&wglMakeCurrent(nullptr,nullptr),"creator");
 auto rc=create(w.dc,nullptr,a);
 require(rc&&wglMakeCurrent(w.dc,rc),"candidate");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx&&counters5().vendor==0x8086,"Intel D3D");
 U vao=0;
 FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 setup();I buf=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&buf);
 auto p=program("#version 150 core\nin vec2 pos;flat out int tag;flat out uvec3 bits;"
    "void main(){int v=gl_VertexID;tag=v+1;bits=uvec3(uint(v+1),0x80000001u+uint(v),0xffa43210u+uint(v));gl_Position=vec4(pos,0.0,1.0);}",
    "#version 150 core\nflat in int tag;flat in uvec3 bits;out vec4 c;"
    "void main(){uint v=uint(tag-1);c=vec4(float(tag)*0.25,bits.x==v+1u?1.0:0.0,bits.y==0x80000001u+v?1.0:0.0,bits.z==0xffa43210u+v?1.0:0.0);}");
 FN(USEPROGRAM,UseProgram)(p);glViewport(0,0,16,16);glClearColor(0,0,0,0);ok("setup");
 unsigned count=0,failures=0;
 auto test=[&](E mode,int size,const F* vertices,int n,bool first){
    FN(PROVOKINGVERTEX,ProvokingVertex)(first?GL_FIRST_VERTEX_CONVENTION:GL_LAST_VERTEX_CONVENTION);
    FN(BUFFERDATA,BufferData)(GL_ARRAY_BUFFER,n*2*sizeof(F),vertices,GL_DYNAMIC_DRAW);
    glLineWidth(float(size));glPointSize(float(size));glClear(GL_COLOR_BUFFER_BIT);ok("prepare");
    glDrawArrays(mode,0,n);E err=glGetError();
    unsigned char q[]={0,0,0,0};glReadPixels(8,8,1,1,GL_RGBA,GL_UNSIGNED_BYTE,q);ok("pixel");
    I value=first?1:n;
    ++count;if(err||abs(int(q[0])-64*value)>1||q[1]!=255||q[2]!=255||q[3]!=255){
        printf("mode=%x size=%d first=%d err=%04x rgba=%d,%d,%d,%d expected=%d\n",mode,size,first,err,q[0],q[1],q[2],q[3],value);++failures;
    }
 };
 F tri[]={-1,-1,3,-1,-1,3},b[]={-.875f,.0625f,.875f,.0625f},c[]={.0625f,.0625f};
 for(bool first:{true,false}){
    test(GL_TRIANGLES,1,tri,3,first);
    for(int w:{1,4}){
        test(GL_POINTS,w,c,1,first);test(GL_LINES,w,b,2,first);test(GL_LINE_STRIP,w,b,2,first);
    }
    test(GL_TRIANGLE_STRIP,1,tri,3,first);
 }
 FN(USEPROGRAM,UseProgram)(0);FN(DELETEPROGRAM,DeleteProgram)(p);
 FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);U vbo=U(buf);FN(DELETEBUFFERS,DeleteBuffers)(1,&vbo);
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 require(!failures,"provoking vertex and bit-exact integer varyings");
 printf("PASS flat109 %s pixels=%u\n",argv[1],count);
}
