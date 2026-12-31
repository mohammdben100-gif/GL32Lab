#include "window.hpp"
#include "dxstats.h"
#include <string>
#include <cstdint>
#include <fstream>
#include <algorithm>
#include <cmath>
#include <limits>
#include <cstring>
#include <vector>
#include <type_traits>
#include "abi.inc"
using U=GLuint;using E=GLenum;using F=GLfloat;using I=GLint;using std::string;
static bool dx=false,driver=false;
static std::ofstream evidence;
static void pass(const char* n,const char* test){evidence<<n<<","<<test<<"\n";}
static void ok(const char* s){auto err=glGetError();if(err)printf("error=%04x %s\n",err,s);require(!err,s);}
static PROC addr(const char* n){
    PROC p=wglGetProcAddress(n);if(uintptr_t(p)<4||intptr_t(p)==-1)return nullptr;return p;
}
template<class T>static T proc(const char* s){auto p=addr(s);require(p!=nullptr,s);return (T)p;}
#define GL(x) proc<PFNGL##x##PROC>
struct Entry {const char* n;bool old;};
static const Entry inventory[]={
#include "inventory.inc"
};
static void scan(Window& w){
    auto lib=GetModuleHandleA("opengl32.dll");std::ofstream csv("addresses.csv");
    csv<<"command,export,wgl\n";
    for(auto& item:inventory)csv<<item.n<<","<<(GetProcAddress(lib,item.n)!=nullptr)<<","<<(addr(item.n)!=nullptr)<<"\n";
    printf("arch=%d vendor=%s renderer=%s\nversion=%s glsl=%s\nextensions=%s\n",int(sizeof(void*)*8),glGetString(GL_VENDOR),glGetString(GL_RENDERER),glGetString(GL_VERSION),glGetString(GL_SHADING_LANGUAGE_VERSION),glGetString(GL_EXTENSIONS));
    require((addr("gl32LabD3DInfoV2")!=nullptr)==dx,"backend selection");
    require(dx||!strcmp((const char*)glGetString(GL_VENDOR),"Intel"),"Intel accelerated");
    require((addr("gl32LabInspectV1")!=nullptr)==(!dx&&!driver),"bridge selection");
    require(!addr("glDoesNotExistGL32Lab"),"unknown address");
    for(E n:{GL_MAX_VERTEX_ATTRIBS,GL_MAX_TEXTURE_SIZE,GL_MAX_TEXTURE_IMAGE_UNITS,GL_MAX_DRAW_BUFFERS,GL_MAX_ARRAY_TEXTURE_LAYERS,GL_MAX_UNIFORM_BLOCK_SIZE,GL_MAX_SAMPLES}){
        I v=0;glGetIntegerv(n,&v);printf("limit=0x%x value=%d error=0x%x\n",n,v,glGetError());
    }
    using Attr=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
    auto create=(Attr)addr("wglCreateContextAttribsARB");printf("wgl_attribs_address=%d\n",create!=nullptr);
    if(!driver)require(create!=nullptr,"guarded wgl entry");
    if(create){
        for(int profile:{1,2,3}){
            int req[]={0x2091,3,0x2092,2,0x9126,profile,0};
            SetLastError(0);auto rc=create(w.dc,nullptr,req);auto err=GetLastError();
            printf("request=3.2 profile=%d created=%d lastError=0x%lx\n",profile,rc!=nullptr,err);
            if(!driver)require(!rc&&err==DWORD(profile==3?0x2096:0x2095),"profile guard");
            if(rc)wglDeleteContext(rc);require(wglGetCurrentContext()==w.rc&&wglGetCurrentDC()==w.dc,"current preserved");
        }
        if(!dx&&!driver){
            int req[]={0x2091,2,0x2092,1,0};auto rc=create(w.dc,nullptr,req);
            require(rc&&wglMakeCurrent(w.dc,rc),"native 2.1 via attributes");
            require(!strncmp((const char*)glGetString(GL_VERSION),"2.1",3),"legacy version");
            require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"restore legacy");puts("2.1_attribs=PASS");
        }
    }
    if(dx){
        auto set=proc<BOOL(WINAPI*)(int)>("wglSwapIntervalEXT");
        auto get=proc<int(WINAPI*)()>("wglGetSwapIntervalEXT");
        require(set(1)&&get()==1&&!set(-1)&&get()==1&&set(0),"WGL swap interval");
        DXStats st;require(proc<DXInfo>("gl32LabD3DInfoV2")(&st)&&st.vendor==0x8086&&st.level==0xa000,"Intel GPU device");
        printf("D3D11 vendor=%04x device=%04x FL=%04x MSAA=%u grid=%u\n",st.vendor,st.device,st.level,st.msaa,st.ssaa);
    }
    puts("WGL=PASS");ok("inventory");
}
static void pixel(int x,int y,int r,int g,int b){
    GLubyte v[4]{};glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,v);ok("read pixel");
    printf("xy=%d,%d rgb=%u,%u,%u expected=%d,%d,%d\n",x,y,v[0],v[1],v[2],r,g,b);
    require(abs(v[0]-r)<=1&&abs(v[1]-g)<=1&&abs(v[2]-b)<=1,"pixel comparison");
}
static U shader(E type,const string& s){
    U id=GL(CREATESHADER)("glCreateShader")(type);require(id!=0,"create");
    const char* text=s.c_str();GL(SHADERSOURCE)("glShaderSource")(id,1,&text,nullptr);
    GL(COMPILESHADER)("glCompileShader")(id);I done=0;GL(GETSHADERIV)("glGetShaderiv")(id,GL_COMPILE_STATUS,&done);
    if(!done){char msg[2048]{};GL(GETSHADERINFOLOG)("glGetShaderInfoLog")(id,sizeof msg,nullptr,msg);puts(s.c_str());puts(msg);}
    require(done,"compile");return id;
}
static U program(string v,string f){
    U p=GL(CREATEPROGRAM)("glCreateProgram")();auto vs=shader(GL_VERTEX_SHADER,v),ps=shader(GL_FRAGMENT_SHADER,f);
    for(auto id:{vs,ps})GL(ATTACHSHADER)("glAttachShader")(p,id);
    GL(BINDATTRIBLOCATION)("glBindAttribLocation")(p,0,"pos");GL(LINKPROGRAM)("glLinkProgram")(p);
    I linked=0;GL(GETPROGRAMIV)("glGetProgramiv")(p,GL_LINK_STATUS,&linked);
    if(!linked){char msg[4096]{};GL(GETPROGRAMINFOLOG)("glGetProgramInfoLog")(p,sizeof msg,nullptr,msg);puts(v.c_str());puts(f.c_str());puts(msg);}
    require(linked&&GL(ISPROGRAM)("glIsProgram")(p)&&GL(ISSHADER)("glIsShader")(vs),"linked");
    U list[2]{};I n=0;GL(GETATTACHEDSHADERS)("glGetAttachedShaders")(p,2,&n,list);require(n==2,"attachments");
    for(auto id:{vs,ps}){GL(DELETESHADER)("glDeleteShader")(id);GL(DETACHSHADER)("glDetachShader")(p,id);}
    require(!GL(ISSHADER)("glIsShader")(vs),"release shader");
    GL(USEPROGRAM)("glUseProgram")(p);ok("program");return p;
}
static void drop(U p){
    GL(DELETEPROGRAM)("glDeleteProgram")(p);I status=0;
    GL(GETPROGRAMIV)("glGetProgramiv")(p,GL_DELETE_STATUS,&status);require(status,"deferred delete");
    GL(USEPROGRAM)("glUseProgram")(0);require(!GL(ISPROGRAM)("glIsProgram")(p),"released program");ok("program delete");
}
static void attrTest(const char* n,int w){
    F a[4]{};GLdouble b[4]{};
    GL(GETVERTEXATTRIBFV)("glGetVertexAttribfv")(5,GL_CURRENT_VERTEX_ATTRIB,a);
    GL(GETVERTEXATTRIBDV)("glGetVertexAttribdv")(5,GL_CURRENT_VERTEX_ATTRIB,b);
    ok(n);
    for(int j=0;j<4;j++)if(fabs(a[j]-(j<w||j==3?1:0))>1e-6||fabs(a[j]-b[j])>1e-6){
        printf("difference %s channel=%d float=%.10g double=%.10g\n",n,j,a[j],b[j]);
        pass(n,"DIFFERENCE constant attribute");require(!dx,n);return;
    }
    pass(n,"constant attribute round trip");
}
static void attributes(){
#include "attributes.inc"
    pass("glGetVertexAttribfv","float state");pass("glGetVertexAttribdv","double state");puts("attributes=PASS");
}
static string vsPrefix(){return driver?"#version 120\nattribute vec2 pos; varying vec4 bridge;":"#version 150\nin vec2 pos; out vec4 bridge;";}
static string fsPass(){return driver?"#version 120\nvarying vec4 bridge;void main(){gl_FragColor=bridge;}":"#version 150\nin vec4 bridge;out vec4 finalCol;void main(){finalCol=bridge;}";}
using MatrixFn=void(APIENTRY*)(I,I,GLboolean,const F*);
static void matrixCase(const char* command,string type,I col,I row,MatrixFn fn){
    auto n=std::to_string(col),m=std::to_string(row);
    string product="tr * vec"+n+"(1.0)";
    if(driver&&col!=row){
        product="tr[0]";for(int k=1;k<col;k++)product+="+tr["+std::to_string(k)+"]";
    }
    auto p=program(vsPrefix()+"uniform "+type+" tr;void main(){vec"+m+" actual="+product+";bridge=vec4(actual.xy,0.0,1.0);gl_Position=vec4(pos,0.0,1.0);}",fsPass());
    I loc=GL(GETUNIFORMLOCATION)("glGetUniformLocation")(p,"tr");require(loc>=0,"matrix location");
    F value[16]{},mirror[16]{},reply[16]{};
    value[0]=.25f;value[row]=.25f;value[1]=.125f;value[row+1]=.125f;
    for(int j=0;j<col;j++)for(int k=0;k<row;k++)mirror[k*col+j]=value[j*row+k];
    for(int transpose=0;transpose<2;transpose++){
        fn(loc,1,GLboolean(transpose),transpose?mirror:value);
        GL(GETUNIFORMFV)("glGetUniformfv")(p,loc,reply);ok(command);
        require(!memcmp(value,reply,col*row*4),command);
        glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);glDrawArrays(GL_TRIANGLES,0,3);ok(command);pixel(36,35,128,64,0);
    }
    char buf[64]{};E t=0;I size=0;
    GL(GETACTIVEATTRIB)("glGetActiveAttrib")(p,0,64,nullptr,&size,&t,buf);require(!strcmp(buf,"pos")&&size==1&&t==GL_FLOAT_VEC2,"attribute reflection");
    GL(GETACTIVEUNIFORM)("glGetActiveUniform")(p,0,64,nullptr,&size,&t,buf);require(size==1&&!strcmp(buf,"tr"),"uniform reflection");
    GL(VALIDATEPROGRAM)("glValidateProgram")(p);I valid=0;GL(GETPROGRAMIV)("glGetProgramiv")(p,GL_VALIDATE_STATUS,&valid);require(valid,"validate");
    drop(p);pass(command,"matrix both transpose modes + shader output");printf("%s=PASS\n",command);
}
static void matrices(){
#include "matrix.inc"
    for(auto n:{"glUseProgram","glCreateProgram","glAttachShader","glDetachShader","glDeleteProgram","glDeleteShader","glGetProgramiv","glGetAttachedShaders","glIsProgram","glIsShader","glValidateProgram","glGetActiveAttrib","glGetActiveUniform","glGetUniformfv","glCreateShader","glShaderSource","glCompileShader","glGetShaderiv","glBindAttribLocation","glGetUniformLocation","glLinkProgram","glClear","glClearColor","glDrawArrays","glReadPixels","glGetError"})pass(n,"matrix shader and lifetime suite");
}
static void setup(){
    F verts[]={-1,-1,3,-1,-1,3};
    U b=0;GL(GENBUFFERS)("glGenBuffers")(1,&b);auto is=GL(ISBUFFER)("glIsBuffer");
    require(!is(b),"buffer name");GL(BINDBUFFER)("glBindBuffer")(GL_ARRAY_BUFFER,b);require(is(b),"created buffer");
    GL(BUFFERDATA)("glBufferData")(GL_ARRAY_BUFFER,sizeof verts,verts,GL_STATIC_DRAW);
    auto ptr=GL(MAPBUFFER)("glMapBuffer")(GL_ARRAY_BUFFER,GL_READ_ONLY);void* other=nullptr;
    GL(GETBUFFERPOINTERV)("glGetBufferPointerv")(GL_ARRAY_BUFFER,GL_BUFFER_MAP_POINTER,&other);
    require(ptr&&ptr==other&&!memcmp(ptr,verts,sizeof verts),"map");
    require(GL(UNMAPBUFFER)("glUnmapBuffer")(GL_ARRAY_BUFFER),"unmap");
    GL(VERTEXATTRIBPOINTER)("glVertexAttribPointer")(0,2,GL_FLOAT,0,0,nullptr);GL(ENABLEVERTEXATTRIBARRAY)("glEnableVertexAttribArray")(0);
    other=(void*)1;GL(GETVERTEXATTRIBPOINTERV)("glGetVertexAttribPointerv")(0,GL_VERTEX_ATTRIB_ARRAY_POINTER,&other);
    require(!other,"pointer round trip");glViewport(0,0,96,96);ok("vertex setup");
    for(auto n:{"glGenBuffers","glIsBuffer","glBindBuffer","glBufferData","glMapBuffer","glGetBufferPointerv","glUnmapBuffer","glVertexAttribPointer","glEnableVertexAttribArray","glGetVertexAttribPointerv","glViewport"})pass(n,"mapped vertices + attribute zero");
}
#include "probe3_more.hpp"
#include "probe3_ext.hpp"
#include "probe3_suite.hpp"
#include "probe3_legacy.hpp"
int main(int argc,char** argv){
    SetErrorMode(3);setbuf(stdout,nullptr);require(argc==2,"native | local | gpu | samples");
    string mode=argv[1];driver=mode=="native";dx=mode=="gpu"||mode=="samples";
    Window w;require(wglMakeCurrent(w.dc,w.rc),"make current");
    evidence.open("checks.csv");evidence<<"command,scenario\n";scan(w);
    capabilities();legacyCheck();
    matrixStack();oldTexture();attributes();setup();matrices();textureCheck();pipelineCheck();if(dx){complexCheck();primitiveCheck();}
    typedValues();copies();
    glFinish();ok("end");pass("glFinish","GPU drain");
    require(evidence.good(),"test record");puts("probe3=PASS");return 0;
}
