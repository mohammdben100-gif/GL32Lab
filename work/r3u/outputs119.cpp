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
 U vao=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 setup();I buf=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&buf);glViewport(0,0,16,16);
 const bool depth=mode=="depth",discard=mode=="discard",none=depth||discard;
 const bool si=mode=="int",ui=mode=="uint",integer=si||ui;
 const U slot=mode=="slot"?1:0;
 U fb=0,tex[2]={};
 if(none){
    glClearDepth(0.875);glClear(GL_DEPTH_BUFFER_BIT);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_ALWAYS);
    glClearColor(0,1,0,1);glClear(GL_COLOR_BUFFER_BIT);
 }else{
    FN(GENFRAMEBUFFERS,GenFramebuffers)(1,&fb);FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,fb);
    glGenTextures(2,tex);
    for(U i=0;i<=slot;i++){
       glBindTexture(GL_TEXTURE_2D,tex[i]);
       glTexImage2D(GL_TEXTURE_2D,0,si?GL_RGBA32I:ui?GL_RGBA32UI:GL_RGBA8,16,16,0,integer?GL_RGBA_INTEGER:GL_RGBA,si?GL_INT:ui?GL_UNSIGNED_INT:GL_UNSIGNED_BYTE,nullptr);
       FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0+i,GL_TEXTURE_2D,tex[i],0);
    }
    require(FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"fbo");
    if(slot){
       glClearColor(0,1,0,1);glClear(GL_COLOR_BUFFER_BIT);
       E to[]={GL_NONE,GL_COLOR_ATTACHMENT1};FN(DRAWBUFFERS,DrawBuffers)(2,to);
    }
 }
 ok("target");
 U cases=0,errors=0;
 for(int ctl=0;ctl<(none?4:1);++ctl)for(int width=none||slot?4:1;width<=4;++width){
    if(none){glColorMask(ctl<2,ctl<2,ctl<2,ctl<2);glDrawBuffer((ctl&1)?GL_NONE:GL_BACK);glClear(GL_DEPTH_BUFFER_BIT);printf("ctl=%d\n",ctl);}
    U p=FN(CREATEPROGRAM,CreateProgram)();
    auto stage=[&](E t,const string& src){auto s=shader(t,src);FN(ATTACHSHADER,AttachShader)(p,s);FN(DELETESHADER,DeleteShader)(s);};
    stage(GL_VERTEX_SHADER,"#version 150 core\nin vec2 pos;void main(){gl_Position=vec4(pos,0.0,1.0);}");
    string f="#version 150 core\n";
    if(depth)f+="void main(){gl_FragDepth=0.25;if(gl_FragCoord.x<8.0)return;gl_FragDepth=0.75;}";
    else if(discard)f+="void main(){if(gl_FragCoord.x<8.0)discard;}";
    else{
       string t=width==1?(si?"int":ui?"uint":"float"):string(si?"ivec":ui?"uvec":"vec")+std::to_string(width);
       f+="out "+t+" shade;void main(){shade="+t+"("+(si?"-123456789":ui?"4000000001u":"0.25")+");if(gl_FragCoord.x<8.0)return;shade="+t+"("+(si?"234567891":ui?"3000000001u":"0.75")+");}";
       FN(BINDFRAGDATALOCATION,BindFragDataLocation)(p,slot,"shade");
    }
    if(ctl&2)f.replace(f.find("void main(){"),12,"out vec4 shade;void main(){shade=vec4(1.0);");
    stage(GL_FRAGMENT_SHADER,f);FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");FN(LINKPROGRAM,LinkProgram)(p);
    I linked=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&linked);
    if(!linked){char log[2048]={};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,sizeof log,nullptr,log);puts(log);}
    require(linked,"link");require(FN(GETFRAGDATALOCATION,GetFragDataLocation)(p,"shade")==(none&&!(ctl&2)?-1:I(slot)),"location");
    FN(USEPROGRAM,UseProgram)(p);draw5();
    for(int x:{2,13}){
       bool left=x<8;
       if(none){
          float z=-1;glReadPixels(x,5,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);
          float ref=depth?(left?.25f:.75f):(left?.875f:.5f);
          if(fabs(z-ref)>0.000002)printf("x=%d depth=%g ref=%g\n",x,z,ref);
          if(fabs(z-ref)>0.000002)++errors;
          unsigned char check[4]={};glReadPixels(x,5,1,1,GL_RGBA,GL_UNSIGNED_BYTE,check);
          require(!check[0]&&check[1]==255&&!check[2]&&check[3]==255,"depth-only guard");
       }else if(integer){
          U got[4]={},ref=si?U(left?-123456789:234567891):(left?4000000001u:3000000001u);
          glReadPixels(x,5,1,1,GL_RGBA_INTEGER,si?GL_INT:GL_UNSIGNED_INT,got);
          for(int j=0;j<width;j++)require(got[j]==ref,"integer output bits");
       }else{
          unsigned char v[4]={};
          if(slot){
             glReadBuffer(GL_COLOR_ATTACHMENT0);glReadPixels(x,5,1,1,GL_RGBA,GL_UNSIGNED_BYTE,v);
             require(!v[0]&&v[1]==255&&!v[2]&&v[3]==255,"unchanged target");
             glReadBuffer(GL_COLOR_ATTACHMENT1);
          }
          glReadPixels(x,5,1,1,GL_RGBA,GL_UNSIGNED_BYTE,v);
          for(int j=0;j<width;j++)require(v[j]==(left?64:191),"color output");
       }
       ok("result");++cases;
    }
    FN(USEPROGRAM,UseProgram)(0);FN(DELETEPROGRAM,DeleteProgram)(p);
 }
 if(fb){FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,0);FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&fb);glDeleteTextures(2,tex);}
 FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);U b=U(buf);FN(DELETEBUFFERS,DeleteBuffers)(1,&b);
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 require(!errors,"depth/discard");
 printf("PASS outputs119 %s pixels=%u\n",argv[1],cases);
}
