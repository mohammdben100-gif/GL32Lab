#define GL32_APP_TEST
#include "lab/probe5.cpp"
#undef main
using Creator90=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
struct Cmd90{const char* name;bool core;};
static const Cmd90 names90[]={
#include "roster90.inc"
};
int main(int argc,char**argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;
 require(argc==2&&wglMakeCurrent(w.dc,w.rc),"bootstrap");
 require(strstr((const char*)glGetString(GL_VENDOR),"Intel")!=nullptr,"hardware");
 auto pub=(Creator90)wglGetProcAddress("wglCreateContextAttribsARB");
 auto create=(Creator90)wglGetProcAddress("gl32LabCreateEngineContext");
 int profile=string(argv[1])=="core"?1:2;
 int a[]={0x2091,3,0x2092,2,0x9126,profile,0};
 require(pub&&create&&wglMakeCurrent(nullptr,nullptr),"WGL entry points");
 SetLastError(0);
 auto publicRC=pub(w.dc,nullptr,a);DWORD code=GetLastError();
 printf("public=%d error=%08lx\n",!!publicRC,code);
 if(publicRC)require(wglDeleteContext(publicRC),"release public");
 auto rc=create(w.dc,nullptr,a);
 require(rc&&wglMakeCurrent(w.dc,rc),"independent translated qualification");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx&&counters5().vendor==0x8086,"Intel D3D");
 printf("private=%s glsl=%s\n",glGetString(GL_VERSION),glGetString(GL_SHADING_LANGUAGE_VERSION));
 HMODULE owner=GetModuleHandleW(L"opengl32.dll");unsigned total=0,missing=0,leaks=0,failed=0,checked=0;
 for(auto& cmd:names90){
    auto f=wglGetProcAddress(cmd.name);
    if(!cmd.core&&profile==1){
        if(f){printf("leaked %s\n",cmd.name);++leaks;}
        continue;
    }
    ++total;
    if(!f)f=GetProcAddress(owner,cmd.name);
    HMODULE from=nullptr;
    if(!f||!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
           reinterpret_cast<const char*>(f),&from)||from!=owner){++missing;printf("missing %s\n",cmd.name);}
 }
 printf("required=%u missing=%u legacy_leaks=%u\n",total,missing,leaks);
 require(glGetError()==0,"dispatch error state");
 auto check=[&](E key,I expect,I second=-9999){
    I result[]={-97,-98,-99,-100};glGetIntegerv(key,result);auto err=glGetError();++checked;
    if(err||result[0]!=expect||(second!=-9999?result[1]!=second:result[1]!=-98)||result[2]!=-99){
        printf("state=%04x expected=%d/%d actual=%d/%d err=%04x\n",key,expect,second,result[0],result[1],err);++failed;
    }
 };
 check(GL_CONTEXT_FLAGS,0);
 check(GL_MAX_VIEWPORT_DIMS,4096,4096);
 GLboolean flags[3]={0,0,77};glGetBooleanv(GL_MAX_VIEWPORT_DIMS,flags);
 if(glGetError()!=0||flags[0]!=1||flags[1]!=1||flags[2]!=77){puts("bad viewport boolean dimensions");++failed;}++checked;
 check(GL_MAX_RENDERBUFFER_SIZE,4096);
 check(GL_MAX_CLIP_DISTANCES,8);check(GL_MAX_DRAW_BUFFERS,8);
 check(GL_SAMPLE_BUFFERS,0);check(GL_SAMPLES,0);
 check(GL_DOUBLEBUFFER,GL_TRUE);check(GL_STEREO,GL_FALSE);
 check(GL_POLYGON_MODE,GL_FILL,GL_FILL);check(GL_POLYGON_OFFSET_FILL,0);
 check(GL_RASTERIZER_DISCARD,0);check(GL_PRIMITIVE_RESTART,0);
 check(GL_STENCIL_FUNC,GL_ALWAYS);check(GL_STENCIL_BACK_FUNC,GL_ALWAYS);
 check(GL_STENCIL_FAIL,GL_KEEP);check(GL_STENCIL_PASS_DEPTH_FAIL,GL_KEEP);check(GL_STENCIL_PASS_DEPTH_PASS,GL_KEEP);
 check(GL_STENCIL_BACK_FAIL,GL_KEEP);check(GL_STENCIL_BACK_PASS_DEPTH_FAIL,GL_KEEP);check(GL_STENCIL_BACK_PASS_DEPTH_PASS,GL_KEEP);
 check(GL_STENCIL_BACK_REF,0);check(GL_STENCIL_CLEAR_VALUE,0);
 check(GL_COPY_READ_BUFFER,0);check(GL_COPY_WRITE_BUFFER,0);
 glEnable(GL_RASTERIZER_DISCARD);glEnable(GL_PRIMITIVE_RESTART);glEnable(GL_POLYGON_OFFSET_FILL);
 glClearStencil(53);
 FN(STENCILFUNCSEPARATE,StencilFuncSeparate)(GL_FRONT,GL_LESS,26,0x63);
 FN(STENCILFUNCSEPARATE,StencilFuncSeparate)(GL_BACK,GL_NOTEQUAL,83,0x93);
 FN(STENCILOPSEPARATE,StencilOpSeparate)(GL_FRONT,GL_ZERO,GL_INCR,GL_REPLACE);
 FN(STENCILOPSEPARATE,StencilOpSeparate)(GL_BACK,GL_DECR,GL_INVERT,GL_INCR_WRAP);
 U b[2];FN(GENBUFFERS,GenBuffers)(2,b);
 FN(BINDBUFFER,BindBuffer)(GL_COPY_READ_BUFFER,b[0]);FN(BINDBUFFER,BindBuffer)(GL_COPY_WRITE_BUFFER,b[1]);
 ok("set state");
 check(GL_RASTERIZER_DISCARD,1);check(GL_PRIMITIVE_RESTART,1);check(GL_POLYGON_OFFSET_FILL,1);
 check(GL_STENCIL_FUNC,GL_LESS);check(GL_STENCIL_BACK_FUNC,GL_NOTEQUAL);
 check(GL_STENCIL_FAIL,GL_ZERO);check(GL_STENCIL_PASS_DEPTH_FAIL,GL_INCR);check(GL_STENCIL_PASS_DEPTH_PASS,GL_REPLACE);
 check(GL_STENCIL_BACK_FAIL,GL_DECR);check(GL_STENCIL_BACK_PASS_DEPTH_FAIL,GL_INVERT);check(GL_STENCIL_BACK_PASS_DEPTH_PASS,GL_INCR_WRAP);
 check(GL_STENCIL_REF,26);check(GL_STENCIL_BACK_REF,83);check(GL_STENCIL_CLEAR_VALUE,53);
 check(GL_STENCIL_VALUE_MASK,0x63);check(GL_STENCIL_BACK_VALUE_MASK,0x93);
 check(GL_COPY_READ_BUFFER,b[0]);check(GL_COPY_WRITE_BUFFER,b[1]);
 GLdouble stencil=-1;glGetDoublev(GL_STENCIL_BACK_FUNC,&stencil);
 if(glGetError()||stencil!=GL_NOTEQUAL){puts("bad stencil double");++failed;}++checked;
 GLfloat ref=-1;glGetFloatv(GL_STENCIL_BACK_REF,&ref);
 if(glGetError()||ref!=83){puts("bad stencil float");++failed;}++checked;
 GLint64 mask=-1;FN(GETINTEGER64V,GetInteger64v)(GL_STENCIL_BACK_VALUE_MASK,&mask);
 if(glGetError()||mask!=0x93){puts("bad stencil int64");++failed;}++checked;
 FN(DELETEBUFFERS,DeleteBuffers)(2,b);check(GL_COPY_READ_BUFFER,0);check(GL_COPY_WRITE_BUFFER,0);
 require(wglMakeCurrent(w.dc,w.rc)&&wglMakeCurrent(w.dc,rc),"state switch");
 check(GL_STENCIL_REF,26);check(GL_STENCIL_BACK_REF,83);check(GL_PRIMITIVE_RESTART,1);
 require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("checked=%u state_errors=%u\n",checked,failed);
 require(total==(profile==1?316u:666u)&&!missing&&!leaks&&!failed,"internal profile inputs");
 printf("PASS qualify90 %s\n",argv[1]);
}
