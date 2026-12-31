#pragma once
#include "window.hpp"
#include "labapi.h"
#include <string>
#include <vector>
#include <algorithm>
#include <fstream>
#include <iterator>
#include <cstring>
#include <cmath>
#include <cstdint>
using std::string;
static Inspect inspector;
static LabStats stats(){
    LabStats st={};st.size=sizeof st;
    if(inspector)require(inspector(&st),"diagnostic call");
    return st;
}
static string file(const char* path){
    std::ifstream f(path,std::ios::binary);require(f.good(),path);return {std::istreambuf_iterator<char>(f),{}};
}
static void ok(const char* step){
    GLenum e=glGetError();if(e){printf("gl_error=0x%X\n",e);require(false,step);}
}
struct API{
#define FIELD(t,n) PFNGL##t##PROC n=nullptr
    FIELD(CREATESHADER,CreateShader); FIELD(SHADERSOURCE,ShaderSource);FIELD(COMPILESHADER,CompileShader);
    FIELD(GETSHADERIV,GetShaderiv);FIELD(GETSHADERINFOLOG,GetShaderInfoLog);FIELD(GETSHADERSOURCE,GetShaderSource);
    FIELD(DELETESHADER,DeleteShader);FIELD(CREATEPROGRAM,CreateProgram);FIELD(ATTACHSHADER,AttachShader);
    FIELD(BINDATTRIBLOCATION,BindAttribLocation);FIELD(LINKPROGRAM,LinkProgram);
    FIELD(GETPROGRAMIV,GetProgramiv);FIELD(GETPROGRAMINFOLOG,GetProgramInfoLog);FIELD(USEPROGRAM,UseProgram);
    FIELD(DELETEPROGRAM,DeleteProgram);FIELD(GENBUFFERS,GenBuffers);FIELD(BINDBUFFER,BindBuffer);
    FIELD(BUFFERDATA,BufferData);FIELD(DELETEBUFFERS,DeleteBuffers);
    FIELD(ENABLEVERTEXATTRIBARRAY,EnableVertexAttribArray);FIELD(DISABLEVERTEXATTRIBARRAY,DisableVertexAttribArray);
    FIELD(VERTEXATTRIBPOINTER,VertexAttribPointer);FIELD(GETVERTEXATTRIBIV,GetVertexAttribiv);
    FIELD(GENFRAMEBUFFERS,GenFramebuffers);FIELD(BINDFRAMEBUFFER,BindFramebuffer);
    FIELD(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus);FIELD(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D);
    FIELD(DELETEFRAMEBUFFERS,DeleteFramebuffers);FIELD(DRAWARRAYSINSTANCED,DrawArraysInstanced);
    FIELD(DRAWELEMENTSINSTANCED,DrawElementsInstanced);
    FIELD(GENVERTEXARRAYS,GenVertexArrays);FIELD(BINDVERTEXARRAY,BindVertexArray);
    FIELD(DELETEVERTEXARRAYS,DeleteVertexArrays);FIELD(ISVERTEXARRAY,IsVertexArray);
#undef FIELD
    template<class T> void load(T& fn,const char* name,const char* ext=""){
        string key=string("gl")+name+(inspector?"":ext);
        fn=(T)wglGetProcAddress(key.c_str());require(fn!=nullptr,key.c_str());
    }
    API(){
#define G(n) load(n,#n)
        G(CreateShader);G(ShaderSource);G(CompileShader);G(GetShaderiv);G(GetShaderInfoLog);G(GetShaderSource);G(DeleteShader);
        G(CreateProgram);G(AttachShader);G(BindAttribLocation);G(LinkProgram);G(GetProgramiv);G(GetProgramInfoLog);
        G(UseProgram);G(DeleteProgram);G(GenBuffers);G(BindBuffer);G(BufferData);G(DeleteBuffers);
        G(EnableVertexAttribArray);G(DisableVertexAttribArray);G(VertexAttribPointer);G(GetVertexAttribiv);
        if(inspector){G(GenVertexArrays);G(BindVertexArray);G(DeleteVertexArrays);G(IsVertexArray);}
#undef G
#define X(n,suffix) load(n,#n,#suffix)
        X(GenFramebuffers,EXT);X(BindFramebuffer,EXT);X(CheckFramebufferStatus,EXT);
        X(FramebufferTexture2D,EXT);X(DeleteFramebuffers,EXT);
        X(DrawArraysInstanced,ARB);X(DrawElementsInstanced,ARB);
#undef X
    }
    GLuint shader(GLenum type,const string& src,bool positive=true){
        GLuint s=CreateShader(type);require(s!=0,"shader handle");
        // Split the version token across two buffers, with explicit length on the first.
        string head=src.substr(0,5)+"IGNORE_THIS",tail=src.substr(5);
        const char* lines[]={head.c_str(),tail.c_str()};GLint lengths[]={5,-1};
        ShaderSource(s,2,lines,lengths);
        if(inspector){
            GLint size=0;GetShaderiv(s,GL_SHADER_SOURCE_LENGTH,&size);
            require(size==(int)src.size()+1,"source length");
            std::vector<char> original(size);GLsizei n=0;GetShaderSource(s,size,&n,original.data());
            require(n==size-1&&src==original.data(),"source round trip");
        }
        CompileShader(s);GLint good=0;GetShaderiv(s,GL_COMPILE_STATUS,&good);
        if(!good){
            char log[2048]={};GetShaderInfoLog(s,sizeof log,nullptr,log);
            printf("compiler=%s\n",log);
            require(!positive&&strstr(log,"GL32Lab"),"unexpected compile failure");
            DeleteShader(s);return 0;
        }
        require(positive,"unsupported shader accepted");
        return s;
    }
    GLuint program(const string& vs,const string& fs){
        GLuint v=shader(GL_VERTEX_SHADER,vs),f=shader(GL_FRAGMENT_SHADER,fs),p=CreateProgram();
        AttachShader(p,v);AttachShader(p,f);BindAttribLocation(p,0,"aPos");LinkProgram(p);
        GLint good=0;GetProgramiv(p,GL_LINK_STATUS,&good);
        if(!good){char log[1024]={};GetProgramInfoLog(p,sizeof log,nullptr,log);printf("link=%s\n",log);}
        require(good,"link");
        DeleteShader(v);DeleteShader(f);UseProgram(p);return p;
    }
    GLuint buffer(GLenum target,const void* data,int bytes){
        GLuint b;GenBuffers(1,&b);BindBuffer(target,b);BufferData(target,bytes,data,GL_STATIC_DRAW);return b;
    }
    void vertex(GLuint buf){
        BindBuffer(GL_ARRAY_BUFFER,buf);VertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,nullptr);EnableVertexAttribArray(0);
    }
};
