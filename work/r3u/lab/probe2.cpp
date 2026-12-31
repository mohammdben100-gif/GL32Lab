#include "window.hpp"
#include "dxstats.h"
#include <string>
#include <fstream>
#include <map>
#include <algorithm>
#include <vector>
#include <cstring>
#include <cstdint>
#include <cmath>
using std::string;
using U=GLuint;using I=GLint;using F=GLfloat;using E=GLenum;
static DXInfo inspect;
static DXStats stats(){DXStats s;require(inspect&&inspect(&s),"DXStats");return s;}
static void ok(const char* tag){
    E err=glGetError();auto s=stats();
    if(err||s.lastHR<0){printf("GL=0x%x HRESULT=0x%lx\n",err,s.lastHR);require(false,tag);}
}
static std::map<string,unsigned> calls;
template<class T>struct FN{
    T fn=nullptr;unsigned* hits=nullptr;
    void init(const char* name){fn=(T)wglGetProcAddress(name);hits=&calls[name];}
    template<class... Args>auto operator()(Args... a){require(fn!=nullptr,"missing entry point");++*hits;return fn(a...);}
};
#define GET(n,type) static FN<type> n;
#include "get.inc"
#undef GET
static void load(){
    inspect=(DXInfo)wglGetProcAddress("gl32LabD3DInfoV2");
    auto s=stats();
    printf("arch=%d vendor=%04x device=%04x level=%04x msaa=%u\nrenderer=%s\n",int(8*sizeof(void*)),s.vendor,s.device,s.level,s.msaa,glGetString(GL_RENDERER));
    require(s.vendor==0x8086&&s.level==0xa000,"Intel hardware D3D11");
#define GET(n,type) n.init("gl" #n);
#include "get.inc"
#undef GET
    ok("resolve");
}
static U makeShader(E stage,const char* text){
    U id=CreateShader(stage);ShaderSource(id,1,&text,nullptr);CompileShader(id);
    I compiled=0;GetShaderiv(id,GL_COMPILE_STATUS,&compiled);
    if(!compiled){char log[2048]={};GetShaderInfoLog(id,sizeof log,nullptr,log);puts(log);require(false,"compile");}
    return id;
}
static U program(const char* vs,const char* fs,const char* gs=nullptr,const char* stream=nullptr,const char* output="resultColor"){
    U p=CreateProgram();U v=makeShader(GL_VERTEX_SHADER,vs),f=makeShader(GL_FRAGMENT_SHADER,fs);
    AttachShader(p,v);AttachShader(p,f);DeleteShader(v);DeleteShader(f);
    if(gs){U g=makeShader(GL_GEOMETRY_SHADER,gs);AttachShader(p,g);DeleteShader(g);}
    BindAttribLocation(p,0,"pos");BindAttribLocation(p,1,"codes");BindFragDataLocation(p,0,output);
    if(stream)TransformFeedbackVaryings(p,1,&stream,GL_INTERLEAVED_ATTRIBS);
    LinkProgram(p);I linked=0;GetProgramiv(p,GL_LINK_STATUS,&linked);
    if(!linked){char log[3072]={};GetProgramInfoLog(p,sizeof log,nullptr,log);puts(log);ok("link HR");require(false,"link");}
    require(GetFragDataLocation(p,output)==0&&GetFragDataLocation(p,"none")==-1,"fragment binding");
    UseProgram(p);ok("build program");return p;
}
static U buffer(E target,I size,const void* data){
    U id;GenBuffers(1,&id);BindBuffer(target,id);BufferData(target,size,data,GL_STATIC_DRAW);ok("buffer");return id;
}
static void pixel(I x,I y,int r,int g,int b,int tolerance=1){
    unsigned char color[4]={};glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,color);ok("ReadPixels");
    printf(" (%d,%d)=%u,%u,%u",x,y,color[0],color[1],color[2]);
    require(abs(color[0]-r)<=tolerance&&abs(color[1]-g)<=tolerance&&abs(color[2]-b)<=tolerance,"pixel");
}
static void clear(){glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);ok("clear");}
static void frame(const char* name){
    std::vector<unsigned char> bytes(96*96*4);glReadPixels(0,0,96,96,GL_RGBA,GL_UNSIGNED_BYTE,bytes.data());ok("frame");
    std::ofstream f(string(name)+".rgba",std::ios::binary);f.write((char*)bytes.data(),bytes.size());require(f.good(),"raw frame");
}
static const char* basicV=R"(#version 150
in vec2 pos;
out vec4 vColor;
void main(){gl_Position=vec4(pos,0.0,1.0);vColor=vec4(0.2,0.6,0.8,1.0);})";
static const char* geom=R"(#version 150
layout(triangles) in;
layout(triangle_strip, max_vertices=3) out;
in vec4 vColor[];
out vec4 gColor;
void main(){
    for(int j=0;j<3;j++){
        gl_Position=gl_in[j].gl_Position+vec4(1.0,0.0,0.0,0.0);
        gColor=vColor[j].bgra;
        EmitVertex();
    }
    EndPrimitive();
})";
static const char* frag=R"(#version 150
in vec4 gColor;
out vec4 resultColor;
void main(){resultColor=gColor;})";
static const char* pass=R"(#version 150
in vec4 vColor;
out vec4 resultColor;
void main(){resultColor=vColor;})";
static void setup(){
    glViewport(0,0,96,96);
    F pos[]={-0.875f,-0.6f,-0.125f,-0.6f,-0.5f,0.6f};
    U vao;GenVertexArrays(1,&vao);BindVertexArray(vao);
    buffer(GL_ARRAY_BUFFER,sizeof pos,pos);
    VertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,nullptr);EnableVertexAttribArray(0);
}
static void geometry(){
    U basic=program(basicV,pass);
    clear();glDrawArrays(GL_TRIANGLES,0,3);ok("plain");
    printf("unmodified");pixel(24,48,51,153,204);pixel(72,48,0,0,0);puts("");frame("before");
    U p=program(basicV,frag,geom,"gColor");
    clear();glDrawArrays(GL_TRIANGLES,0,3);ok("geometry");
    printf("geometry");pixel(24,48,0,0,0);pixel(72,48,204,153,51);puts("");frame("geometry");
    require(stats().geometry==1,"GS executed");
    char name[32]={};I size=0,n=0;E type;
    GetTransformFeedbackVarying(p,0,32,&n,&size,&type,name);
    require(string(name)=="gColor"&&type==GL_FLOAT_VEC4&&size==1&&n==6,"TF reflection");
    U out=buffer(GL_TRANSFORM_FEEDBACK_BUFFER,64,nullptr);
    BindBufferRange(GL_TRANSFORM_FEEDBACK_BUFFER,0,out,16,48);
    GLint64 v=0;GetInteger64i_v(GL_TRANSFORM_FEEDBACK_BUFFER_START,0,&v);require(v==16,"SO start");
    glEnable(GL_RASTERIZER_DISCARD);BeginTransformFeedback(GL_TRIANGLES);glDrawArrays(GL_TRIANGLES,0,3);EndTransformFeedback();glDisable(GL_RASTERIZER_DISCARD);
    ok("stream");
    F data[12]={};GetBufferSubData(GL_TRANSFORM_FEEDBACK_BUFFER,16,48,data);ok("stream read");
    printf("stream=%.3f %.3f %.3f %.3f\n",data[0],data[1],data[2],data[3]);
    F expected[]={.8f,.6f,.2f,1};for(int i=0;i<12;i++)require(fabs(data[i]-expected[i%4])<.0001,"stream output values");
    DeleteBuffers(1,&out);UseProgram(0);DeleteProgram(basic);DeleteProgram(p);
}
#include "probe_more.hpp"
int main(int argc,char** argv){
    SetErrorMode(3);setbuf(stdout,nullptr);Window w;
    require(wglMakeCurrent(w.dc,w.rc),"WGL bind D3D");
    load();setup();geometry();
    more(w,argc>1&&string(argv[1])=="bench");
    ok("end");
    std::ofstream f("dispatch.csv");f<<"command,exposed,calls\n";
    const char* names[]={
#include "gap.inc"
    };
    U num=0,hit=0;
    for(auto name:names){bool offered=wglGetProcAddress(name)!=nullptr;num+=offered;hit+=calls[name]>0;f<<name<<","<<offered<<","<<calls[name]<<"\n";}
    printf("dispatch=%u called=%u\n",num,hit);require(num==hit,"untested function");
    puts("result=PASS");return 0;
}
