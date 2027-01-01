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
 int checks=0,pixels=0;
 auto check=[&](bool v,const char* key){if(!v)printf("check=%d key=%s\n",checks,key);require(v,key);++checks;};
 auto error=[&](E e){E v=glGetError();if(e!=v)printf("error=%04x expect=%04x\n",v,e);check(v==e&&glGetError()==0,"error");};
 U vao;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);setup();
 auto state=[&](E k,I want){I v[2]={-1,77};glGetIntegerv(k,v);ok("get");if(v[0]!=want)printf("pname=%x got=%d expected=%d\n",k,v[0],want);check(v[0]==want&&v[1]==77,"state");};
 auto val=[&](E k,F want){F v[2]={-1,77};glGetFloatv(k,v);ok("getf");check(v[0]==want&&v[1]==77,"scalar");};
 auto p=[&](bool lit){zero4();draw5();pixel(31,39,0,lit?255:0,0);++pixels;};
 auto both=[&](E want){I v[3]={-7,-7,-7};glGetIntegerv(GL_POLYGON_MODE,v);ok("modes");check(v[0]==I(want)&&v[1]==I(want)&&v[2]==-7,"polygon");};
 U prog=program(v4,"#version 150\nout vec4 col;void main(){col=vec4(0,1,0,1);}");
 if(mode=="cull"){
    glEnable(GL_CULL_FACE);state(GL_CULL_FACE_MODE,GL_BACK);
    for(E front:{GL_CCW,GL_CW})for(E face:{GL_FRONT,GL_BACK,GL_FRONT_AND_BACK}){
        glFrontFace(front);glCullFace(face);state(GL_CULL_FACE_MODE,face);
        p(face!=GL_FRONT_AND_BACK&&((front==GL_CCW)==(face==GL_BACK)));
    }
    glCullFace(GL_FILL);error(GL_INVALID_ENUM);state(GL_CULL_FACE_MODE,GL_FRONT_AND_BACK);
    glDisable(GL_CULL_FACE);p(true);
 }else if(mode=="polygon"){
    both(GL_FILL);for(E fill:{GL_LINE,GL_FILL,GL_LINE,GL_FILL}){
        glPolygonMode(GL_FRONT_AND_BACK,fill);ok("mode");both(fill);p(fill==GL_FILL);
    }
    glPolygonMode(GL_FRONT_AND_BACK,GL_POINTS+0xdead);error(GL_INVALID_ENUM);both(GL_FILL);
 }else if(mode=="offset"){
    glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);glEnable(GL_POLYGON_OFFSET_FILL);
    for(F units:{-32.f,32.f,-64.f,64.f}){
        glClearDepth(.5);glClear(GL_DEPTH_BUFFER_BIT);
        glPolygonOffset(-1.25f,units);val(GL_POLYGON_OFFSET_FACTOR,-1.25f);val(GL_POLYGON_OFFSET_UNITS,units);p(units<0);
    }
    glDisable(GL_POLYGON_OFFSET_FILL);glClearDepth(1.0);glClear(GL_DEPTH_BUFFER_BIT);p(true);
 }else if(mode=="hint"){
    const E k=GL_FRAGMENT_SHADER_DERIVATIVE_HINT;state(k,GL_DONT_CARE);
    for(E hint:{GL_FASTEST,GL_NICEST,GL_DONT_CARE}){
        glHint(k,hint);ok("hint");state(k,hint);glHint(k,GL_ALWAYS);error(GL_INVALID_ENUM);state(k,hint);p(true);
    }
    glHint(GL_TEXTURE_2D,GL_NICEST);error(GL_INVALID_ENUM);
 }else if(mode=="point"){
    auto set=FN(POINTPARAMETERF,PointParameterf);auto setfv=FN(POINTPARAMETERFV,PointParameterfv);auto setiv=FN(POINTPARAMETERIV,PointParameteriv);
    E origin=GL_POINT_SPRITE_COORD_ORIGIN,k=GL_POINT_FADE_THRESHOLD_SIZE;
    drop(prog);prog=program(v4,"#version 150\nout vec4 col;void main(){col=vec4(gl_PointCoord,1.0,1.0);}");
    F data[]={0,0};FN(BUFFERDATA,BufferData)(GL_ARRAY_BUFFER,sizeof data,data,GL_STATIC_DRAW);
    glPointSize(16);state(origin,GL_UPPER_LEFT);val(k,1);
    for(I i:{GL_UPPER_LEFT,GL_LOWER_LEFT,GL_UPPER_LEFT}){
        F f=F(i);set(k,2.25f);val(k,2.25f);setfv(origin,&f);state(origin,i);
        I n=2;setiv(k,&n);val(k,2);setiv(origin,&i);state(origin,i);
        zero4();glDrawArrays(GL_POINTS,0,1);ok("point");pixel(44,42,72,i==GL_UPPER_LEFT?215:40,255);++pixels;
    }
    F neg=-1;setfv(k,&neg);error(GL_INVALID_VALUE);val(k,2);
    set(origin,GL_LEFT);error(GL_INVALID_ENUM);state(origin,GL_UPPER_LEFT);
 }else if(mode=="logic"){
    drop(prog);prog=program(v4,"#version 150\nout vec4 col;void main(){col=vec4(1.0,0.0,1.0,1.0);}");
    state(GL_LOGIC_OP_MODE,GL_COPY);glEnable(GL_COLOR_LOGIC_OP);
    for(E op=GL_CLEAR;op<=GL_SET;op++){
        glLogicOp(op);state(GL_LOGIC_OP_MODE,op);
        glClearColor(1,1,0,1);glClear(GL_COLOR_BUFFER_BIT);draw5();
        U mask=op-GL_CLEAR;pixel(30,31,(mask&1)?255:0,(mask&4)?255:0,(mask&2)?255:0);++pixels;
    }
    glLogicOp(GL_ALWAYS);error(GL_INVALID_ENUM);state(GL_LOGIC_OP_MODE,GL_SET);
 }else if(mode=="clamp"){
    auto set=FN(CLAMPCOLOR,ClampColor);state(GL_CLAMP_READ_COLOR,GL_FIXED_ONLY);
    U tex,f;glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,4,4,0,GL_RGBA,GL_FLOAT,nullptr);
    FN(GENFRAMEBUFFERS,GenFramebuffers)(1,&f);FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,f);
    FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
    check(FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"fbo");
    F color[]={-1,.25f,2,1};FN(CLEARBUFFERFV,ClearBufferfv)(GL_COLOR,0,color);ok("color");
    for(E target:{E(GL_FALSE),E(GL_TRUE),E(GL_FIXED_ONLY),E(GL_TRUE),E(GL_FALSE)}){
        set(GL_CLAMP_READ_COLOR,target);state(GL_CLAMP_READ_COLOR,target);
        F v[5]={0,0,0,0,33};glReadPixels(1,1,1,1,GL_RGBA,GL_FLOAT,v);ok("read");
        check(v[0]==(target==GL_TRUE?0:-1)&&v[1]==.25f&&v[2]==(target==GL_TRUE?1:2)&&v[3]==1&&v[4]==33,"clamp pixel");++pixels;
    }
    set(GL_CLAMP_READ_COLOR,GL_NEVER);error(GL_INVALID_ENUM);state(GL_CLAMP_READ_COLOR,GL_FALSE);
    set(GL_TEXTURE_2D,GL_TRUE);error(GL_INVALID_ENUM);
    FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,0);FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&f);glDeleteTextures(1,&tex);
 }else if(mode=="clearguard"){
    auto fi=FN(CLEARBUFFERFI,ClearBufferfi);auto fv=FN(CLEARBUFFERFV,ClearBufferfv);auto iv=FN(CLEARBUFFERIV,ClearBufferiv);
    F z=.25f;I s=3;fi(GL_COLOR,0,z,s);error(GL_INVALID_ENUM);fi(GL_DEPTH_STENCIL,1,z,s);error(GL_INVALID_VALUE);
    fv(GL_DEPTH,1,&z);error(GL_INVALID_VALUE);iv(GL_STENCIL,-1,&s);error(GL_INVALID_VALUE);
    U f;FN(GENFRAMEBUFFERS,GenFramebuffers)(1,&f);FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,f);
    fi(GL_DEPTH_STENCIL,0,z,s);error(GL_INVALID_FRAMEBUFFER_OPERATION);
    FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,0);FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&f);
 }else if(mode=="stencil"||mode=="faces"){
    auto mask=FN(STENCILMASKSEPARATE,StencilMaskSeparate);auto clear=FN(CLEARBUFFERFI,ClearBufferfi);
    glEnable(GL_STENCIL_TEST);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);
    glStencilMask(255);clear(GL_DEPTH_STENCIL,0,.75f,0xa5);ok("clear");
    mask(GL_BACK,0xf0);mask(GL_FRONT,15);state(GL_STENCIL_WRITEMASK,15);state(GL_STENCIL_BACK_WRITEMASK,0xf0);
    glDepthMask(GL_FALSE);clear(GL_DEPTH_STENCIL,0,.25f,0x3c);ok("mask clear");
    if(mode=="stencil")glStencilMask(255);
    else{glEnable(GL_CULL_FACE);glCullFace(GL_BACK);}
    glStencilFunc(GL_EQUAL,0xac,255);state(GL_STENCIL_FUNC,GL_EQUAL);state(GL_STENCIL_BACK_REF,0xac);p(true);
    glStencilFunc(GL_EQUAL,0x35,255);p(false);
    glStencilFunc(GL_EQUAL,0xc,15);p(true);
    glDepthMask(GL_TRUE);clear(GL_DEPTH_STENCIL,0,.25f,0xcc);p(false);
    if(mode=="faces"){
        // The clear always uses the front write mask. Drawing uses the
        // surviving face, including when winding and cull mode change.
        glStencilMask(255);clear(GL_DEPTH_STENCIL,0,1,0x54);glDisable(GL_DEPTH_TEST);
        mask(GL_BACK,0xf0);mask(GL_FRONT,0x0f);glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE);
        glFrontFace(GL_CW);glCullFace(GL_FRONT);glStencilFunc(GL_ALWAYS,0xaf,255);p(true);
        glStencilOp(GL_KEEP,GL_KEEP,GL_KEEP);glStencilFunc(GL_EQUAL,0xa4,255);p(true);
        glFrontFace(GL_CCW);glCullFace(GL_BACK);glStencilFunc(GL_ALWAYS,0xbe,255);
        glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE);p(true);glStencilOp(GL_KEEP,GL_KEEP,GL_KEEP);
        glStencilFunc(GL_EQUAL,0xae,255);p(true);
    }
    mask(GL_LEFT,255);error(GL_INVALID_ENUM);glStencilFunc(GL_FILL,0,0);error(GL_INVALID_ENUM);
 }else require(false,"mode");
 drop(prog);FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS raster176 %s checks=%d pixels=%d\n",argv[1],checks,pixels);
}
