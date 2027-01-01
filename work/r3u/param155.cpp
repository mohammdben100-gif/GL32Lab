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
 auto getI=FN(GETTEXPARAMETERIIV,GetTexParameterIiv);auto getU=FN(GETTEXPARAMETERIUIV,GetTexParameterIuiv);
 auto setI=FN(TEXPARAMETERIIV,TexParameterIiv);auto setU=FN(TEXPARAMETERIUIV,TexParameterIuiv);
 unsigned checks=0,misses=0;
 auto test=[&](bool matched,E target,E pname,const char* route,E error){
    ++checks;
    if(!matched&&++misses<=5)printf("target=%x pname=%x route=%s error=%04x\n",target,pname,route,error);
 };
 auto param=[&](E t,E p,I expected,E wanted){
    I i=-1234,si=-1234;F f=-1234;U ui=U(-1234);
    glGetTexParameteriv(t,p,&i);E e=glGetError();test(e==wanted&&i==expected,t,p,"iv",e);
    glGetTexParameterfv(t,p,&f);e=glGetError();test(e==wanted&&f==F(expected),t,p,"fv",e);
    getI(t,p,&si);e=glGetError();test(e==wanted&&si==expected,t,p,"Iiv",e);
    getU(t,p,&ui);e=glGetError();test(e==wanted&&ui==U(expected),t,p,"Iuiv",e);
 };
 const E proxies[]={GL_PROXY_TEXTURE_1D,GL_PROXY_TEXTURE_2D,GL_PROXY_TEXTURE_3D,GL_PROXY_TEXTURE_CUBE_MAP,
        GL_PROXY_TEXTURE_RECTANGLE,GL_PROXY_TEXTURE_1D_ARRAY,GL_PROXY_TEXTURE_2D_ARRAY,
        GL_PROXY_TEXTURE_2D_MULTISAMPLE,GL_PROXY_TEXTURE_2D_MULTISAMPLE_ARRAY};
 if(mode=="invalid"){
    for(E t:proxies){
        param(t,GL_TEXTURE_MAG_FILTER,-1234,GL_INVALID_ENUM);
        glTexParameteri(t,GL_TEXTURE_MIN_FILTER,GL_NEAREST);E e=glGetError();
        test(e==GL_INVALID_ENUM,t,GL_TEXTURE_MIN_FILTER,"set",e);
    }
    for(E t:{GL_TEXTURE_BUFFER,GL_TEXTURE_2D_MULTISAMPLE,GL_TEXTURE_2D_MULTISAMPLE_ARRAY,GL_TEXTURE_CUBE_MAP_POSITIVE_X})
        param(t,GL_TEXTURE_MIN_FILTER,-1234,GL_INVALID_ENUM);
 }else if(mode=="image"){
    auto stats=counters5();
    for(I row:{0,7}){
        glPixelStorei(GL_PACK_ROW_LENGTH,row);ok("pack");
        auto image=[&](E t){
            std::array<unsigned char,64> pixels;pixels.fill(0x5a);auto keep=pixels;
            glGetTexImage(t,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());E e=glGetError();
            test(e==GL_INVALID_ENUM&&pixels==keep,t,0,"image",e);
        };
        for(E t:proxies)image(t);
        image(GL_TEXTURE_CUBE_MAP);image(GL_TEXTURE_2D_MULTISAMPLE);image(GL_TEXTURE_BUFFER);
    }
    auto end=counters5();require(end.uploads==stats.uploads&&end.copies==stats.copies&&end.reads==stats.reads,"no transfer");
 }else{
    for(E t:{GL_TEXTURE_1D,GL_TEXTURE_2D,GL_TEXTURE_3D,GL_TEXTURE_RECTANGLE,GL_TEXTURE_CUBE_MAP,GL_TEXTURE_1D_ARRAY,GL_TEXTURE_2D_ARRAY}){
        U name=0;glGenTextures(1,&name);glBindTexture(t,name);ok("bind");
        if(mode=="scalar"){
            const E repeat=t==GL_TEXTURE_RECTANGLE?GL_CLAMP_TO_EDGE:GL_REPEAT;
            param(t,GL_TEXTURE_MIN_FILTER,t==GL_TEXTURE_RECTANGLE?GL_LINEAR:GL_NEAREST_MIPMAP_LINEAR,0);
            param(t,GL_TEXTURE_MAG_FILTER,GL_LINEAR,0);
            param(t,GL_TEXTURE_WRAP_S,repeat,0);
            param(t,GL_TEXTURE_COMPARE_MODE,GL_NONE,0);
            param(t,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL,0);
            glTexParameteri(t,GL_TEXTURE_MAG_FILTER,GL_NEAREST);ok("set control");
            param(t,GL_TEXTURE_MAG_FILTER,GL_NEAREST,0);
            I signedValue=GL_LINEAR;setI(t,GL_TEXTURE_MAG_FILTER,&signedValue);E e=glGetError();
            test(!e,t,GL_TEXTURE_MAG_FILTER,"setI",e);param(t,GL_TEXTURE_MAG_FILTER,GL_LINEAR,0);
            U unsignedValue=GL_GREATER;setU(t,GL_TEXTURE_COMPARE_FUNC,&unsignedValue);e=glGetError();
            test(!e,t,GL_TEXTURE_COMPARE_FUNC,"setU",e);param(t,GL_TEXTURE_COMPARE_FUNC,GL_GREATER,0);
        }else if(mode=="error"){
            param(t,GL_TRIANGLES,-1234,GL_INVALID_ENUM);
            F f=-7;glEnable(0xdead);glGetTexParameterfv(t,GL_TEXTURE_MAG_FILTER,&f);E e=glGetError();
            test(e==GL_INVALID_ENUM&&f==GL_LINEAR,t,GL_TEXTURE_MAG_FILTER,"pending-valid",e);
            f=9;glEnable(0xdead);glGetTexParameterfv(t,GL_TRIANGLES,&f);e=glGetError();
            test(e==GL_INVALID_ENUM&&f==9,t,GL_TRIANGLES,"pending-invalid",e);
        }else{
            I a[4]={-1234567,3,-99,0x7fffffff},b[4]={};
            U u[4]={0,0xffffffffu,0x80000000u,13},v[4]={};
            setI(t,GL_TEXTURE_BORDER_COLOR,a);getI(t,GL_TEXTURE_BORDER_COLOR,b);E e=glGetError();
            test(!e&&memcmp(a,b,16)==0,t,GL_TEXTURE_BORDER_COLOR,"signed",e);
            setU(t,GL_TEXTURE_BORDER_COLOR,u);getU(t,GL_TEXTURE_BORDER_COLOR,v);e=glGetError();
            test(!e&&memcmp(u,v,16)==0,t,GL_TEXTURE_BORDER_COLOR,"unsigned",e);
        }
        glDeleteTextures(1,&name);ok("drop");
    }
 }
 require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("param155 %s checks=%u errors=%u\n",argv[1],checks,misses);
 require(checks>0&&!misses,"parameters");printf("PASS param155 %s\n",argv[1]);
}
