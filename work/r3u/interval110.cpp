#define GL32_APP_TEST
#include "lab/probe5.cpp"
#undef main
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <string>
using Create84=HGLRC (WINAPI*)(HDC,HGLRC,const int*);
int main(int argc,char**argv){
 SetErrorMode(3);setbuf(stdout,nullptr);
 require(argc==2&&glfwInit(),"glfw init");
 glfwWindowHint(GLFW_CONTEXT_CREATION_API,GLFW_NATIVE_CONTEXT_API);
 glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
 glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,2);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,1);
 auto w=glfwCreateWindow(96,96,"hidden WGL integration",nullptr,nullptr);
 require(w,"GLFW 2.1");glfwMakeContextCurrent(w);
 auto base=wglGetCurrentContext();auto dc=wglGetCurrentDC();
 require(base&&dc&&glfwGetCurrentContext()==w,"bootstrap");
 require(glfwExtensionSupported("WGL_ARB_create_context")&&glfwExtensionSupported("WGL_ARB_create_context_profile"),"discovery");
 using Swap=BOOL(WINAPI*)(HDC);
 auto swap=(Swap)GetProcAddress(GetModuleHandleW(L"opengl32.dll"),"wglSwapBuffers");
 using Set=BOOL(WINAPI*)(int);using Get=int(WINAPI*)();using Names=const char*(WINAPI*)(HDC);
 auto set=(Set)glfwGetProcAddress("wglSwapIntervalEXT");
 auto get=(Get)glfwGetProcAddress("wglGetSwapIntervalEXT");
 auto names=(Names)glfwGetProcAddress("wglGetExtensionsStringARB");
 HMODULE local=GetModuleHandleW(L"opengl32.dll");
 auto owned=[&](auto fn){HMODULE m=nullptr;return fn&&GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(const char*)fn,&m)&&local==m;};
 printf("cached owners set=%d get=%d names=%d\n",int(owned(set)),int(owned(get)),int(owned(names)));
 require(set&&get&&names,"WGL control lookup");
 auto create=(Create84)glfwGetProcAddress("gl32LabCreateEngineContext");
 require(create&&swap,"cached private creator");
 printf("GLFW=%s native=%s\n",glfwGetVersionString(),glGetString(GL_VERSION));
 std::string mode=argv[1];int profile=mode=="core"?1:2;
 int a[]={0x2091,3,0x2092,2,0x9126,profile,0};
 Window other;require(GetPixelFormat(other.dc)==GetPixelFormat(dc),"matching format");
 glfwMakeContextCurrent(nullptr);require(!wglGetCurrentContext(),"detach");
 auto engine=create(dc,nullptr,a);require(engine&&wglMakeCurrent(dc,engine),"private profile on GLFW drawable");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"hardware context");
 auto start=counters5();printf("private=%s vendor=%x level=%x\n",glGetString(GL_VERSION),start.vendor,start.level);
 require(strstr((const char*)glGetString(GL_VERSION),"experimental"),"no version substitution");
 auto freshSet=(Set)wglGetProcAddress("wglSwapIntervalEXT");
 auto freshGet=(Get)wglGetProcAddress("wglGetSwapIntervalEXT");
 require(freshSet&&freshGet,"engine swap control");
 int initial=freshGet();SetLastError(0);BOOL neg=freshSet(-1);DWORD code=GetLastError();
 BOOL hi=freshSet(99);int clamped=freshGet();
 require(freshSet(2)&&freshGet()==2,"set drawable A");
 require(wglMakeCurrent(other.dc,engine),"drawable B");int second=freshGet();
 require(freshSet(0)&&freshGet()==0&&wglMakeCurrent(dc,engine),"return A");int again=freshGet();
 printf("initial=%d neg=%d code=%lu high=%d clamp=%d second=%d again=%d\n",initial,neg,code,hi,clamped,second,again);
 require(initial==1&&!neg&&code==ERROR_INVALID_DATA&&hi&&clamped==4&&second==1&&again==2,"per-window interval");
 require(owned(set)&&owned(get)&&owned(names),"cached ownership");
 require(names(dc)&&strstr(names(dc),"WGL_EXT_swap_control")&&get()==2&&set(0)&&!freshGet(),"cached translated control");
 require(wglMakeCurrent(nullptr,nullptr),"detach");
 SetLastError(0);BOOL okSet=set(1);DWORD noRC=GetLastError();
 require(!okSet&&noRC==ERROR_DC_NOT_FOUND,"no context");
 require(wglMakeCurrent(dc,engine)&&get()==0,"rebind interval");
 U array=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&array);FN(BINDVERTEXARRAY,BindVertexArray)(array);setup();
 auto p=program(v4,"#version 150\nuniform vec4 tint;out vec4 c;void main(){c=tint;}");
 FN(USEPROGRAM,UseProgram)(p);auto loc=location5(p,"tint");
 unsigned frames=0;
 for(int i=0;i<12;i++){
    if(i==6){
        require(wglMakeCurrent(nullptr,nullptr),"leave");
        glfwMakeContextCurrent(w);require(wglGetCurrentContext()==base,"resume GLFW");require(names(dc)&&set(0)&&get()==0,"cached native control");
        glViewport(0,0,96,96);glClearColor(0,1,0,1);glClear(GL_COLOR_BUFFER_BIT);pixel(12,34,0,255,0);
        glfwSwapBuffers(w);glfwMakeContextCurrent(nullptr);
        require(wglMakeCurrent(dc,engine),"resume translated");
    }
    int r=i*21,g=255-i*13,b=i*7;
    FN(UNIFORM4F,Uniform4f)(loc,r/255.f,g/255.f,b/255.f,1);
    zero4();draw5();pixel(23,49,r,g,b);pixel(76,12,r,g,b);require(swap(dc),"present translated");++frames;
 }
 auto end=counters5();require(end.draws-start.draws==frames,"draw counters");
 drop(p);FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&array);ok("cleanup");
 require(wglMakeCurrent(nullptr,nullptr)&&wglDeleteContext(engine),"release engine");
 glfwMakeContextCurrent(w);require(wglGetCurrentContext()==base,"resume native");glfwMakeContextCurrent(nullptr);
 glfwDestroyWindow(w);glfwTerminate();printf("PASS interval110 %s translated_frames=%u\n",mode.c_str(),frames);
}
