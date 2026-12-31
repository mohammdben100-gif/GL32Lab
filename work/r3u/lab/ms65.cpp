#define GL32_APP_TEST
#include "probe5.cpp"
#include "probe_samples5.hpp"
#undef main
static void fixed65(){
 Target5 target(4);U t=0;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D_MULTISAMPLE,t);
 auto storage=FN(TEXIMAGE2DMULTISAMPLE,TexImage2DMultisample);
 storage(GL_TEXTURE_2D_MULTISAMPLE,4,GL_RGBA8,96,96,0);
 FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT1,GL_TEXTURE_2D_MULTISAMPLE,t,0);
 auto check=FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus);E state=check(GL_FRAMEBUFFER);
 printf("mixed fixed=0x%x\n",state);ok("mixed attachments");require(state==GL_FRAMEBUFFER_INCOMPLETE_MULTISAMPLE,"mismatched fixed sample locations");
 glClear(GL_COLOR_BUFFER_BIT);require(glGetError()==GL_INVALID_FRAMEBUFFER_OPERATION,"reject clear");
 glDrawArrays(GL_TRIANGLES,0,3);require(glGetError()==GL_INVALID_FRAMEBUFFER_OPERATION,"reject draw");
 storage(GL_TEXTURE_2D_MULTISAMPLE,4,GL_RGBA8,96,96,1);
 require(check(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"repaired attachments");glDeleteTextures(1,&t);
}
static void plane65(bool depth){
 Target5 target(4);U rb;FN(GENRENDERBUFFERS,GenRenderbuffers)(1,&rb);
 FN(BINDRENDERBUFFER,BindRenderbuffer)(GL_RENDERBUFFER,rb);
 FN(RENDERBUFFERSTORAGEMULTISAMPLE,RenderbufferStorageMultisample)(GL_RENDERBUFFER,4,depth?GL_DEPTH_COMPONENT24:GL_STENCIL_INDEX8,96,96);
 FN(FRAMEBUFFERRENDERBUFFER,FramebufferRenderbuffer)(GL_FRAMEBUFFER,depth?GL_DEPTH_ATTACHMENT:GL_STENCIL_ATTACHMENT,GL_RENDERBUFFER,rb);
 require(FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"plane complete");
 glClearDepth(1);glClearStencil(0);zero4();glClear(depth?GL_DEPTH_BUFFER_BIT:GL_STENCIL_BUFFER_BIT);
 if(depth){glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);}
 else{glEnable(GL_STENCIL_TEST);glStencilFunc(GL_ALWAYS,3,255);glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE);}
 U p=program(v4,solid5);I t=location5(p,"tint");auto tint=FN(UNIFORM4F,Uniform4f);
 glEnable(GL_SAMPLE_MASK);FN(SAMPLEMASKI,SampleMaski)(0,5);tint(t,1,0,0,1);draw5();
 glDisable(GL_SAMPLE_MASK);if(!depth){glStencilFunc(GL_NOTEQUAL,3,255);glStencilOp(GL_KEEP,GL_KEEP,GL_KEEP);}
 tint(t,0,0,1,1);draw5();glDisable(depth?GL_DEPTH_TEST:GL_STENCIL_TEST);
 target.show();pixel(23,24,128,0,128);drop(p);FN(DELETERENDERBUFFERS,DeleteRenderbuffers)(1,&rb);
}
static void diagnostic(){
 Target5 target(4);
 U rb[3];FN(GENRENDERBUFFERS,GenRenderbuffers)(3,rb);
 auto attach=FN(FRAMEBUFFERRENDERBUFFER,FramebufferRenderbuffer);auto status=FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus);
 for(int i=0;i<3;i++){
    FN(BINDRENDERBUFFER,BindRenderbuffer)(GL_RENDERBUFFER,rb[i]);
    FN(RENDERBUFFERSTORAGEMULTISAMPLE,RenderbufferStorageMultisample)(GL_RENDERBUFFER,4,i==0?GL_DEPTH_COMPONENT24:i==1?GL_STENCIL_INDEX8:GL_DEPTH24_STENCIL8,96,96);ok("allocate");
 }
 for(int pair:{0,1,2,3,4}){
   if(pair<4){attach(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,pair&1?rb[0]:0);attach(GL_FRAMEBUFFER,GL_STENCIL_ATTACHMENT,GL_RENDERBUFFER,pair&2?rb[1]:0);}
   else attach(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,rb[2]);
   auto e=status(GL_FRAMEBUFFER);printf("pair=%d status=%x err=%x\n",pair,e,glGetError());
 }
 FN(DELETERENDERBUFFERS,DeleteRenderbuffers)(3,rb);
}
int main(int argc,char** argv){
 SetErrorMode(3);setbuf(stdout,nullptr);require(argc==2,"args");Window w;require(wglMakeCurrent(w.dc,w.rc),"context");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;setup();string m=argv[1];
 if(m=="inspect"){diagnostic();return 0;}
 if(m=="depth")depth5();else if(m=="fixed")fixed65();else if(m=="z24"||m=="s8")plane65(m=="z24");else require(false,"case");
 ok("end");printf("PASS %s\n",argv[1]);
}
