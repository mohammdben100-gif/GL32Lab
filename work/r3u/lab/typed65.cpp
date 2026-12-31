#define INCLUDE64
#include "feature63.cpp"
#undef main
int main(int argc,char**argv){
 SetErrorMode(3);setbuf(stdout,nullptr);require(argc==2,"args");Window w;require(wglMakeCurrent(w.dc,w.rc),"context");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;string m=argv[1];printf("gl=%s\n",glGetString(GL_VERSION));setup();
 if(m=="uint"||m=="int"||m=="uintarray"||m=="intarray")typed63(m.find("array")!=string::npos,m[0]=='i');
 else if(m=="badblit"){
    U t;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D_MULTISAMPLE,t);
    FN(TEXIMAGE2DMULTISAMPLE,TexImage2DMultisample)(GL_TEXTURE_2D_MULTISAMPLE,4,GL_RGBA8UI,96,96,1);
    U f=fbo63();FN(FRAMEBUFFERTEXTURE,FramebufferTexture)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,t,0);check63();
    U v[]={17,44,187,255};FN(CLEARBUFFERUIV,ClearBufferuiv)(GL_COLOR,0,v);ok("clear");
    FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_DRAW_FRAMEBUFFER,0);
    FN(BLITFRAMEBUFFER,BlitFramebuffer)(0,0,96,96,0,0,96,96,GL_COLOR_BUFFER_BIT,GL_NEAREST);
    auto error=glGetError();printf("mixed blit=0x%x\n",error);require(error==GL_INVALID_OPERATION,"integer to normalized resolve must fail");
    unbind63();glDeleteTextures(1,&t);FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&f);
 }else require(false,"test");
 glFinish();ok("final");printf("PASS %s\n",argv[1]);
}
