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
 auto create=(Create84)glfwGetProcAddress("gl32LabCreateEngineContext");
 require(create&&swap,"cached private creator");
 printf("GLFW=%s native=%s\n",glfwGetVersionString(),glGetString(GL_VERSION));
 std::string mode=argv[1];int profile=mode.find("core")==0?1:2;
 int a[]={0x2091,3,0x2092,2,0x9126,profile,0};
 glfwMakeContextCurrent(nullptr);require(!wglGetCurrentContext(),"detach");
 auto engine=create(dc,nullptr,a);require(engine&&wglMakeCurrent(dc,engine),"private profile on GLFW drawable");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"hardware context");
 auto start=counters5();printf("private=%s vendor=%x level=%x\n",glGetString(GL_VERSION),start.vendor,start.level);
 require(strstr((const char*)glGetString(GL_VERSION),"experimental"),"no version substitution");
 U array=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&array);FN(BINDVERTEXARRAY,BindVertexArray)(array);setup();
 auto p=program(v4,"#version 150\nuniform vec4 tint;out vec4 c;void main(){c=tint;}");
 FN(USEPROGRAM,UseProgram)(p);auto loc=location5(p,"tint");
 using Info=BOOL(WINAPI*)(UINT*);
 auto info=(Info)addr("gl32LabDrawableInfo");UINT prev[4]={},after[4]={};
 int width=0,height=0;glfwGetFramebufferSize(w,&width,&height);
 RECT client={};require(GetClientRect(WindowFromDC(dc),&client),"client");
 BOOL got=info&&info(prev);
 printf("frameinfo=%d glfw=%dx%d client=%ldx%ld engine=%ux%u\n",got,width,height,client.right,client.bottom,prev[0],prev[1]);
 require(got&&width==client.right&&height==client.bottom&&prev[0]==UINT(width)&&prev[1]==UINT(height),"dimensions");
 auto gdi=mode.find("-gdi")!=std::string::npos;
 // Bootstrap is not the rendering context. Verify the counter only on
 // the actual private translated context for the very same HWND/HDC.
 unsigned frames=0;
 for(int i=0;i<12;i++){
    int r=i*21,g=255-i*13,b=i*7;
    FN(UNIFORM4F,Uniform4f)(loc,r/255.f,g/255.f,b/255.f,1);
    zero4();draw5();pixel(23,49,r,g,b);pixel(76,12,r,g,b);
    require(info(prev),"counter");
    SetLastError(0);BOOL okSwap=TRUE;
    if(!i)okSwap=swap(dc);
    else if(gdi)okSwap=SwapBuffers(dc);
    else glfwSwapBuffers(w);
    DWORD e=GetLastError();int error=glfwGetError(nullptr);
    require(info(after)&&wglGetCurrentContext()==engine&&wglGetCurrentDC()==dc,"context");
    printf("route=%s ok=%d e=%lx glfw=%x presents=%u->%u\n",!i?"direct":gdi?"gdi":"glfw",okSwap,e,error,prev[3],after[3]);
    require(okSwap&&error==0&&after[3]==prev[3]+1,"translated present");
    ++frames;
 }
 auto end=counters5();require(end.draws-start.draws==frames,"draw counters");
 drop(p);FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&array);ok("cleanup");
 require(wglMakeCurrent(nullptr,nullptr)&&wglDeleteContext(engine),"release engine");
 glfwMakeContextCurrent(w);require(wglGetCurrentContext()==base,"resume native");glfwMakeContextCurrent(nullptr);
 glfwDestroyWindow(w);glfwTerminate();printf("PASS present151 %s translated_frames=%u\n",mode.c_str(),frames);
}
