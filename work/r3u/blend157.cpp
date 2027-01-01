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
 auto separate=FN(BLENDFUNCSEPARATE,BlendFuncSeparate);
 auto op=FN(BLENDEQUATION,BlendEquation);
 auto eq=FN(BLENDEQUATIONSEPARATE,BlendEquationSeparate);
 auto constant=FN(BLENDCOLOR,BlendColor);
 auto enable=FN(ENABLEI,Enablei);auto disable=FN(DISABLEI,Disablei);auto enabled=FN(ISENABLEDI,IsEnabledi);
 auto mask=FN(COLORMASKI,ColorMaski);
 auto get=FN(GETBOOLEANI_V,GetBooleani_v);auto geti=FN(GETINTEGERI_V,GetIntegeri_v);
 auto get64=FN(GETINTEGER64I_V,GetInteger64i_v);
 unsigned checks=0,missed=0,frames=0;
 auto check=[&](bool good,const char* msg){++checks;if(!good&&++missed<=4)printf("mismatch %s at %u\n",msg,checks);};
 if(mode=="errors"){
    auto same=[&](E error){
        check(glGetError()==error,"expected error");
        I x[4]={};E p[]={GL_BLEND_SRC_RGB,GL_BLEND_DST_RGB,GL_BLEND_SRC_ALPHA,GL_BLEND_DST_ALPHA};
        for(I i=0;i<4;++i)glGetIntegerv(p[i],x+i);
        check(x[0]==GL_DST_COLOR&&x[1]==GL_ONE&&x[2]==GL_SRC_ALPHA&&x[3]==GL_ZERO,"unchanged");
    };
    auto seed=[&](){separate(GL_DST_COLOR,GL_ONE,GL_SRC_ALPHA,GL_ZERO);ok("seed");};
    seed();glBlendFunc(GL_ONE,GL_SRC_ALPHA_SATURATE);same(GL_INVALID_ENUM);
    seed();separate(GL_ONE,GL_ZERO,GL_SRC_ALPHA,GL_SRC_ALPHA_SATURATE);same(GL_INVALID_ENUM);
    seed();separate(GL_ONE,GL_SRC_ALPHA_SATURATE,GL_ONE,GL_ZERO);same(GL_INVALID_ENUM);
    seed();separate(GL_TRIANGLES,GL_ZERO,GL_ONE,GL_ONE);same(GL_INVALID_ENUM);
    glBlendFunc(GL_SRC_ALPHA_SATURATE,GL_ONE);check(!glGetError(),"legal source saturate");
    op(GL_FUNC_SUBTRACT);eq(GL_FUNC_ADD,GL_TRIANGLES);check(glGetError()==GL_INVALID_ENUM,"bad equation");
    I a=0,b=0;glGetIntegerv(GL_BLEND_EQUATION_RGB,&a);glGetIntegerv(GL_BLEND_EQUATION_ALPHA,&b);
    check(a==GL_FUNC_SUBTRACT&&b==GL_FUNC_SUBTRACT,"preserve equation");
 }else if(mode=="indexed"){
    I n=0;glGetIntegerv(GL_MAX_DRAW_BUFFERS,&n);require(n>=4&&n<=8,"limits");
    for(int round=0;round<16;++round){
        glEnable(GL_BLEND);glColorMask(1,1,1,1);
        for(int i=0;i<n;i++){
            U v=(i+round)%16;
            if(!(v&1))disable(GL_BLEND,i);else enable(GL_BLEND,i);
            mask(i,v&1,v&2,v&4,v&8);
        }
        for(int i=n-1;i>=0;--i){
            U v=(i+round)%16;GLboolean k[4]={};I m[4]={};GLint64 q[4]={};
            get(GL_COLOR_WRITEMASK,i,k);geti(GL_COLOR_WRITEMASK,i,m);get64(GL_COLOR_WRITEMASK,i,q);
            for(int j=0;j<4;j++)check(k[j]==((v>>j)&1)&&q[j]==k[j]&&m[j]==k[j],"typed mask");
            get(GL_BLEND,i,k);geti(GL_BLEND,i,m);get64(GL_BLEND,i,q);
            check(enabled(GL_BLEND,i)==(v&1)&&k[0]==(v&1)&&m[0]==k[0]&&q[0]==k[0],"typed enable");
        }
        ok("index state");
    }
    GLboolean sentinel=7;get(GL_BLEND,n,&sentinel);check(glGetError()==GL_INVALID_VALUE&&sentinel==7,"bound");
    enable(GL_DEPTH_TEST,0);check(glGetError()==GL_INVALID_ENUM,"cap");
    mask(n,0,0,0,0);check(glGetError()==GL_INVALID_VALUE,"bad mask");
 }else{
    U vao=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
    setup();I source=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&source);
    U tex=0,fbo=0;glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,64,64,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    FN(GENFRAMEBUFFERS,GenFramebuffers)(1,&fbo);auto bind=FN(BINDFRAMEBUFFER,BindFramebuffer);
    bind(GL_FRAMEBUFFER,fbo);
    FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
    require(FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"FBO");
    glViewport(0,0,64,64);
    string ver=core?"#version 150 core\n":"#version 150 compatibility\n";
    U p=program(v4,ver+"out vec4 color;void main(){color=vec4(0.75,0.5,0.25,0.5);}");
    const F src[]={.75f,.5f,.25f,.5f},dst[]={.25f,.25f,.75f,.25f},factor[]={.25f,.75f,.5f,.25f};
    constant(factor[0],factor[1],factor[2],factor[3]);F val[4]={};glGetFloatv(GL_BLEND_COLOR,val);
    for(int k=0;k<4;k++)check(factor[k]==val[k],"blend constant");
    for(E equation:{GL_FUNC_ADD,GL_FUNC_SUBTRACT,GL_FUNC_REVERSE_SUBTRACT,GL_MIN,GL_MAX})
     for(U bits:{0u,1u,6u,9u,15u}){
        glColorMask(1,1,1,1);glClearColor(dst[0],dst[1],dst[2],dst[3]);glClear(GL_COLOR_BUFFER_BIT);
        mask(0,bits&1,bits&2,bits&4,bits&8);enable(GL_BLEND,0);
        bool alpha=mode=="alpha";
        separate(alpha?GL_CONSTANT_ALPHA:GL_CONSTANT_COLOR,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ZERO);
        eq(equation,GL_FUNC_ADD);draw5();unsigned char got[4]={};
        glReadPixels(35,31,1,1,GL_RGBA,GL_UNSIGNED_BYTE,got);ok("draw");++frames;
        for(int k=0;k<4;k++){
            F s=src[k]*factor[alpha?3:k],d=dst[k]*(1-src[3]);
            F want=equation==GL_MIN?std::min(src[k],dst[k]):equation==GL_MAX?std::max(src[k],dst[k]):
                    equation==GL_FUNC_SUBTRACT?s-d:equation==GL_FUNC_REVERSE_SUBTRACT?d-s:s+d;
            if(k==3)want=src[k];if(!(bits&(1u<<k)))want=dst[k];
            int expected=int(std::clamp(want,0.0f,1.0f)*255+0.5f);
            if(abs(int(got[k])-expected)>1&&missed<3)printf("eq=%x bits=%u k=%d want=%d got=%d\n",equation,bits,k,expected,got[k]);
            check(abs(int(got[k])-expected)<=1,"pixel");
        }
     }
    bind(GL_FRAMEBUFFER,0);FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&fbo);glDeleteTextures(1,&tex);
    FN(USEPROGRAM,UseProgram)(0);FN(DELETEPROGRAM,DeleteProgram)(p);
    FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);U vb=U(source);FN(DELETEBUFFERS,DeleteBuffers)(1,&vb);
 }
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("blend157 %s checks=%u frames=%u missed=%u\n",argv[1],checks,frames,missed);
 require(checks&&!missed,"blend checks");printf("PASS blend157 %s\n",argv[1]);
}
