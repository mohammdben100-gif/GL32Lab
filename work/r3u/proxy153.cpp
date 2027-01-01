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
 auto tex2=FN(TEXIMAGE2DMULTISAMPLE,TexImage2DMultisample);
 auto tex3=FN(TEXIMAGE3DMULTISAMPLE,TexImage3DMultisample);
 E proxy2=GL_PROXY_TEXTURE_2D_MULTISAMPLE,proxy3=GL_PROXY_TEXTURE_2D_MULTISAMPLE_ARRAY;
 E real2=GL_TEXTURE_2D_MULTISAMPLE,real3=GL_TEXTURE_2D_MULTISAMPLE_ARRAY;
 unsigned checks=0;
 auto test=[&](bool b,const char* message){require(b,message);++checks;};
 auto query=[&](E target,E key,I want){
    I x=-3;F f=-5;
    glGetTexLevelParameteriv(target,0,key,&x);ok("integer level");
    glGetTexLevelParameterfv(target,0,key,&f);ok("float level");
    if(x!=want||f!=F(want))printf("target=%x key=%x i=%d f=%f want=%d\n",target,key,x,f,want);
    test(x==want&&f==F(want),"query");
 };
 if(mode=="error"){
    U id=0;glGenTextures(1,&id);glBindTexture(real2,id);
    tex2(real2,2,GL_R8UI,9,7,1);ok("seed");
    for(int level:{-1,1,89}){
       F f=-3.25f;glGetTexLevelParameterfv(real2,level,GL_TEXTURE_WIDTH,&f);
       test(glGetError()==GL_INVALID_VALUE&&f==-3.25f,"float sentinel");
       I x=-11;glGetTexLevelParameteriv(real2,level,GL_TEXTURE_WIDTH,&x);
       test(glGetError()==GL_INVALID_VALUE&&x==-11,"integer sentinel");
    }
    F value=7.5f;glGetTexLevelParameterfv(real2,0,GL_TRIANGLES,&value);
    test(glGetError()==GL_INVALID_ENUM&&value==7.5f,"bad pname");
    // A pending unrelated error must survive an otherwise valid query.
    glEnable(0xdead);glGetTexLevelParameterfv(real2,0,GL_TEXTURE_WIDTH,&value);
    test(glGetError()==GL_INVALID_ENUM&&value==9,"pending error");
    glDeleteTextures(1,&id);
 }else if(mode=="limits"){
    auto stats=counters5();
    tex2(proxy2,4,GL_RGBA8,71,37,1);ok("valid proxy");
    tex3(proxy3,2,GL_RGBA32UI,19,5,2,0);ok("second proxy");
    query(proxy2,GL_TEXTURE_WIDTH,71);query(proxy3,GL_TEXTURE_DEPTH,2);
    tex2(proxy2,4,GL_RGBA8,4097,73,0);ok("unsupported width");
    for(E field:{GL_TEXTURE_WIDTH,GL_TEXTURE_HEIGHT,GL_TEXTURE_DEPTH,GL_TEXTURE_RED_SIZE,GL_TEXTURE_RED_TYPE})query(proxy2,field,0);
    query(proxy3,GL_TEXTURE_WIDTH,19);query(proxy3,GL_TEXTURE_DEPTH,2);
    tex3(proxy3,4,GL_R8UI,23,21,513,0);
    test(glGetError()==GL_NO_ERROR,"unsupported layers");
    query(proxy3,GL_TEXTURE_DEPTH,0);
    tex2(proxy2,4,GL_RGBA8,23,5,1);ok("reset");
    glBindTexture(proxy2,0);test(glGetError()==GL_INVALID_ENUM,"proxy binding");
    query(proxy2,GL_TEXTURE_WIDTH,23);
    auto end=counters5();
    test(stats.uploads==end.uploads&&stats.copies==end.copies&&stats.reads==end.reads,"no data transfer");
 }else if(mode=="contexts"){
    tex2(proxy2,2,GL_R16I,7,13,0);ok("producer");
    auto peer=create(w.dc,rc,a);require(peer&&wglMakeCurrent(w.dc,peer),"peer");
    query(proxy2,GL_TEXTURE_WIDTH,0);
    tex2(proxy2,4,GL_RGBA8,17,11,1);ok("peer size");query(proxy2,GL_TEXTURE_WIDTH,17);
    require(wglMakeCurrent(w.dc,rc)&&wglDeleteContext(peer),"restore");
    query(proxy2,GL_TEXTURE_WIDTH,7);query(proxy2,GL_TEXTURE_RED_TYPE,GL_INT);
 }else{
    bool array=mode=="array";E actual=array?real3:real2,proxy=array?proxy3:proxy2;
    U id=0;glGenTextures(1,&id);glBindTexture(actual,id);ok("bind");
    struct Spec{E format;int size,kind,channels;};
    for(Spec s:{Spec{GL_RGBA8,8,GL_UNSIGNED_NORMALIZED,4},Spec{GL_R8I,8,GL_INT,1},
             Spec{GL_RG16UI,16,GL_UNSIGNED_INT,2},Spec{GL_RGBA32F,32,GL_FLOAT,4}}){
        for(int n:{1,2,4,8})for(int fixed:{0,1}){
            auto set=[&](E t){
                if(array)tex3(t,n,s.format,19,13,2,fixed);else tex2(t,n,s.format,19,13,fixed);
                ok("storage");
            };
            set(proxy);set(actual);
            for(E t:{proxy,actual}){
                query(t,GL_TEXTURE_WIDTH,19);query(t,GL_TEXTURE_HEIGHT,13);query(t,GL_TEXTURE_DEPTH,array?2:1);
                query(t,GL_TEXTURE_INTERNAL_FORMAT,s.format);query(t,GL_TEXTURE_SAMPLES,n);
                query(t,GL_TEXTURE_FIXED_SAMPLE_LOCATIONS,fixed);query(t,GL_TEXTURE_COMPRESSED,0);
                query(t,GL_TEXTURE_RED_SIZE,s.size);query(t,GL_TEXTURE_RED_TYPE,s.kind);
                query(t,GL_TEXTURE_ALPHA_TYPE,s.channels==4?s.kind:GL_NONE);
                query(t,GL_TEXTURE_DEPTH_SIZE,0);query(t,GL_TEXTURE_STENCIL_SIZE,0);
            }
        }
    }
    glDeleteTextures(1,&id);
 }
 ok("drop");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS proxy153 %s checks=%u\n",argv[1],checks);
}
