#define STRESS_ONLY65
#include "repeat65.cpp"
#undef main
int main(int argc,char** argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;
 require(argc==2&&wglMakeCurrent(w.dc,w.rc),"context");dx=addr("gl32LabD3DInfoV2")!=nullptr;setup();
 const string mode=argv[1];State65 baseline{},last{};
 for(int i=1;i<=128;++i){
    MSG msg{};
    while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
        TranslateMessage(&msg);DispatchMessageW(&msg);
    }
    if(mode=="depth")depth5();
    else if(mode=="storage"||mode=="attached"){
      Target5 target(4);
      U rb[2];FN(GENRENDERBUFFERS,GenRenderbuffers)(2,rb);
      for(int j=0;j<2;++j){
        FN(BINDRENDERBUFFER,BindRenderbuffer)(GL_RENDERBUFFER,rb[j]);
        FN(RENDERBUFFERSTORAGEMULTISAMPLE,RenderbufferStorageMultisample)(GL_RENDERBUFFER,j?4:2,GL_DEPTH24_STENCIL8,96,96);
        if(mode=="attached"){
          FN(FRAMEBUFFERRENDERBUFFER,FramebufferRenderbuffer)(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,rb[j]);
          E status=FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER);
          require(status==E(j?GL_FRAMEBUFFER_COMPLETE:GL_FRAMEBUFFER_INCOMPLETE_MULTISAMPLE),"status");
        }
      }
      if(mode=="attached")FN(FRAMEBUFFERRENDERBUFFER,FramebufferRenderbuffer)(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,0);
      FN(DELETERENDERBUFFERS,DeleteRenderbuffers)(2,rb);
    }
    else if(mode=="program"){U p=program(v4,solid5);drop(p);}
    else if(mode=="color"){Target5 t(4);zero4();t.show();pixel(20,20,0,0,0);}
    else require(false,"argument");
    glFinish();ok("loop");
    require(wglGetCurrentContext()==w.rc&&wglGetCurrentDC()==w.dc,"restore");
    if(i%8==0)last=sample65(i);
    if(i==8)baseline=last;
    if(i%8==0)require(last.bytes<baseline.bytes+128*1024*1024,"memory safety bound");
 }
 require(last.handles<=baseline.handles+2&&last.gdi<=baseline.gdi&&last.usr<=baseline.usr,"resource growth");
 require(wglMakeCurrent(nullptr,nullptr)&&wglMakeCurrent(w.dc,w.rc),"detach");
 sample65(129);
 printf("PASS %s\n",argv[1]);return 0;
}
