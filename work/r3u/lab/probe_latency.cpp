#include "window.hpp"
#include <chrono>
#include <cstring>
#include <cstdint>
#include <algorithm>
using Clock=std::chrono::steady_clock;
template<class Fn> static double measure(Fn run){
    auto a=Clock::now();run();return std::chrono::duration<double,std::milli>(Clock::now()-a).count();
}
template<class T> T fn(const char* n){auto x=wglGetProcAddress(n);require(x!=nullptr,n);return (T)x;}
int main(){
    setbuf(stdout,nullptr);
    SetErrorMode(3);Window w;require(wglMakeCurrent(w.dc,w.rc),"context");
    auto create=fn<PFNGLCREATESHADERPROC>("glCreateShader");
    auto set=fn<PFNGLSHADERSOURCEPROC>("glShaderSource");
    auto compile=fn<PFNGLCOMPILESHADERPROC>("glCompileShader");
    auto get=fn<PFNGLGETSHADERIVPROC>("glGetShaderiv");
    auto source=fn<PFNGLGETSHADERSOURCEPROC>("glGetShaderSource");
    auto release=fn<PFNGLDELETESHADERPROC>("glDeleteShader");
    auto names={"glCreateProgram","glUseProgram","glEnableVertexAttribArray","glVertexAttribPointer","glBindBuffer","glBufferSubData","glGetShaderiv","glUniform4fv","glUniformMatrix4fv","glGetProgramiv","glDisableVertexAttribArray","glGetUniformLocation"};
    const char* v="#version 150 core\nin vec3 vertexPosition;in vec2 vertexUV;out vec2 fragUV;uniform mat4 mvp;void main(){fragUV=vertexUV;gl_Position=mvp*vec4(vertexPosition,1.0);}";
    const char* f="#version 150 core\nin vec2 fragUV;uniform sampler2D tex;uniform vec4 tint;out vec4 result;void main(){result=texture(tex,fragUV)*tint;}";
    auto test=[&](GLenum type,const char* text,bool positive){
        auto id=create(type);require(id,"create");set(id,1,&text,nullptr);compile(id);
        GLint ready=0;get(id,GL_COMPILE_STATUS,&ready);require((ready!=0)==positive,"compile status");
        char read[768]={};source(id,sizeof read,nullptr,read);require(!strcmp(text,read),"original shader text");
        release(id);
    };
    test(GL_VERTEX_SHADER,v,true);test(GL_FRAGMENT_SHADER,f,true);
    test(GL_FRAGMENT_SHADER,"#version 150\nout vec4 col;void main(){col=;}",false);
    test(GL_VERTEX_SHADER,v,true);
    PROC list[12]={};int k=0;for(auto n:names)list[k++]=fn<PROC>(n);
    require(!wglGetProcAddress("glNotARealFunction632"),"unknown");
    for(int iter=0;iter<5;++iter){
        int invalid=0;
        double procs=measure([&]{for(int j=0;j<2000;j++){int i=0;for(auto n:names)invalid+=wglGetProcAddress(n)!=list[i++];}});
        double shaders=measure([&]{for(int j=0;j<80;j++){test(GL_VERTEX_SHADER,v,true);test(GL_FRAGMENT_SHADER,f,true);}});
        require(!invalid&&!glGetError(),"API consistency");
        printf("run=%d lookups=24000 lookup_ms=%.6f shaders=160 shader_ms=%.6f\n",iter,procs,shaders);
    }
    require(wglMakeCurrent(nullptr,nullptr)&&!wglGetProcAddress("glCreateShader"),"no context");
    require(wglMakeCurrent(w.dc,w.rc),"rebind");test(GL_FRAGMENT_SHADER,f,true);
    // Recompiling an object with changed text must invalidate the earlier successful result.
    const char* invalid="#version 150\nout vec4 col;void main(){col=;}";
    GLuint id=create(GL_FRAGMENT_SHADER);
    for(auto text:{f,invalid,f}){
        set(id,1,&text,nullptr);compile(id);GLint status;get(id,GL_COMPILE_STATUS,&status);
        require((status!=0)==(text==f),"stale shader");
    }
    release(id);require(!glGetError(),"final error");puts("latency=PASS");
}
