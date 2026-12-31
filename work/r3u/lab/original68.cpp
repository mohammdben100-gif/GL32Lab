#include "window.hpp"
#include <cstdint>
#include <cstring>
#include <string>
static PROC proc(const char* name){
    PROC p=wglGetProcAddress(name);
    return (uintptr_t)p<=3||(uintptr_t)p==~uintptr_t(0)?nullptr:p;
}
#define GET(tag,name) reinterpret_cast<PFNGL##tag##PROC>(proc("gl"#name))
static void pixel(const char* key,int x,int y){
    unsigned char c[4]={};
    glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,c);
    printf("%s=%u,%u,%u err=%04x\n",key,c[0],c[1],c[2],glGetError());
}
static void shader(const char* tag,const char* src){
    auto create=GET(CREATESHADER,CreateShader);
    auto source=GET(SHADERSOURCE,ShaderSource);auto compile=GET(COMPILESHADER,CompileShader);
    auto get=GET(GETSHADERIV,GetShaderiv);auto del=GET(DELETESHADER,DeleteShader);
    if(!create||!source||!compile||!get||!del){printf("%s=unavailable\n",tag);return;}
    GLuint s=create(GL_VERTEX_SHADER);
    source(s,1,&src,nullptr);compile(s);GLint status=-1;get(s,GL_COMPILE_STATUS,&status);
    printf("%s=%d err=%04x\n",tag,status,glGetError());del(s);
}
int main(int argc,char**argv){
    SetErrorMode(3);setbuf(stdout,nullptr);require(argc==2,"expected target");
    char path[MAX_PATH]={};
    HMODULE op=GetModuleHandleA("opengl32.dll");
    require(op&&GetModuleFileNameA(op,path,MAX_PATH),"module path");
    printf("loaded=%s\nbits=%d\n",path,int(8*sizeof(void*)));
    char sys[MAX_PATH]={};
    if(!strcmp(argv[1],"system")){
        if(sizeof(void*)==4)GetSystemWow64DirectoryA(sys,MAX_PATH);else GetSystemDirectoryA(sys,MAX_PATH);
        std::string expected=std::string(sys)+"\\opengl32.dll";
        require(!_stricmp(path,expected.c_str()),"system DLL");
    }else{
        GetFullPathNameA("opengl32.dll",MAX_PATH,sys,nullptr);
        require(!_stricmp(path,sys),"candidate DLL");
    }
    Window w;require(wglMakeCurrent(w.dc,w.rc),"bind context");
    printf("current=%d\n",wglGetCurrentContext()==w.rc&&wglGetCurrentDC()==w.dc);
    printf("vendor=%s\nrenderer=%s\nversion=%s\n",glGetString(GL_VENDOR),glGetString(GL_RENDERER),glGetString(GL_VERSION));
    using GetList=const char*(WINAPI*)(HDC);
    auto ext=(GetList)proc("wglGetExtensionsStringARB");
    const char* list=ext?ext(w.dc):nullptr;
    using CC=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
    auto request=(CC)proc("wglCreateContextAttribsARB");
    printf("WGL_creator=%d\nWGL_profile=%d\n",request!=nullptr,list&&strstr(list,"WGL_ARB_create_context_profile")!=nullptr);
    for(int i=1;i<=2;i++){
        int arg[]={0x2091,3,0x2092,2,0x9126,i,0};
        if(!request){printf("profile%d=no_creator\n",i);continue;}
        SetLastError(0);auto created=request(w.dc,nullptr,arg);DWORD code=GetLastError();
        printf("profile%d=%s err=%08lx preserved=%d\n",i,created?"created":"rejected",created?0:code,wglGetCurrentContext()==w.rc);
        if(created)require(wglDeleteContext(created),"delete profile");
    }
    glViewport(1,2,92,90);
    glViewport(0,0,-3,2);auto error=glGetError();GLint state[4]={};
    glGetIntegerv(GL_VIEWPORT,state);
    printf("bad_viewport=%04x retained=%d,%d,%d,%d\n",error,state[0],state[1],state[2],state[3]);
    glViewport(0,0,96,96);glDisable(GL_DITHER);glClearColor(1,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
    pixel("background",11,19);
    glEnable(GL_SCISSOR_TEST);glScissor(9,14,7,7);
    glClearColor(0,1,0,1);glClear(GL_COLOR_BUFFER_BIT);glDisable(GL_SCISSOR_TEST);
    pixel("scissor_in",11,19);pixel("scissor_out",18,19);
    glBegin(GL_TRIANGLES);glColor3f(0,0,1);glVertex3f(-1,-1,0);glVertex3f(1,-1,0);glVertex3f(0,1,0);glEnd();
    pixel("triangle",48,48);
    GLuint texture=0;glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_2D,texture);
    unsigned char input[]={3,17,129,254},output[4]={};
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,input);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,output);
    printf("texel=%u,%u,%u,%u err=%04x\n",output[0],output[1],output[2],output[3],glGetError());
    glDeleteTextures(1,&texture);
    printf("deleted=%d\n",!glIsTexture(texture));
    shader("vs110","#version 110\nvoid main(){gl_Position=vec4(0.0,0.0,0.0,1.0);}");
    shader("vs150","#version 150 core\nvoid main(){gl_Position=vec4(0.0,0.0,0.0,1.0);}");
    shader("invalid","#version 150 core\nvoid main(){gl_Position=;}");
    require(wglMakeCurrent(nullptr,nullptr),"unbind");
    printf("unbound=%d\n",!wglGetCurrentContext()&&!wglGetCurrentDC());
    puts("observations_complete=1");return 0;
}
