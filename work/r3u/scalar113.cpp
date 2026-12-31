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
 bool core=string(argv[1])=="core";
 int a[]={0x2091,3,0x2092,2,0x9126,core?1:2,0};
 require(create&&wglMakeCurrent(nullptr,nullptr),"creator");
 auto rc=create(w.dc,nullptr,a);
 require(rc&&wglMakeCurrent(w.dc,rc),"candidate");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx&&counters5().vendor==0x8086,"Intel D3D");
 U fb=0,rb=0,tex=0;
 auto bind=FN(BINDFRAMEBUFFER,BindFramebuffer);
 auto attach=FN(FRAMEBUFFERRENDERBUFFER,FramebufferRenderbuffer);
 unsigned count=0,errors=0;
 auto verify=[&](bool ok,E fmt,E type,int line){
    ++count;if(!ok&&errors++<8)printf("line=%d fmt=%x type=%x\n",line,fmt,type);
 };
 for(int target=0;target<2;target++){
    if(target){
        FN(GENFRAMEBUFFERS,GenFramebuffers)(1,&fb);bind(GL_FRAMEBUFFER,fb);
        glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,8,8,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
        FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
        FN(GENRENDERBUFFERS,GenRenderbuffers)(1,&rb);FN(BINDRENDERBUFFER,BindRenderbuffer)(GL_RENDERBUFFER,rb);
        FN(RENDERBUFFERSTORAGE,RenderbufferStorage)(GL_RENDERBUFFER,GL_DEPTH24_STENCIL8,8,8);
        attach(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,rb);
        require(FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"frame");
    }
    glEnable(GL_SCISSOR_TEST);
    for(int i=0;i<6;i++){
        glScissor(2+i%3,3+i/3,1,1);glClearDepth(double(i)/5.0);glClearStencil(i*51);
        glClear(GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
    }
    glDisable(GL_SCISSOR_TEST);glReadBuffer(GL_NONE);ok("clear");
    U ref[6]={};glPixelStorei(GL_PACK_ALIGNMENT,4);
    glReadPixels(2,3,3,2,GL_DEPTH_STENCIL,GL_UNSIGNED_INT_24_8,ref);ok("packed control");
    for(int i=0;i<6;i++)require((ref[i]&255)==U(i*51)&&abs(int(ref[i]>>8)-i*3355443)<=1,"depth stencil control");
    for(E fmt:{GL_DEPTH_COMPONENT,GL_STENCIL_INDEX})for(E type:{GL_UNSIGNED_BYTE,GL_UNSIGNED_SHORT,GL_UNSIGNED_INT,GL_FLOAT})
    for(int align:{1,2,4,8}){
        glPixelStorei(GL_PACK_ALIGNMENT,align);unsigned char block[48];memset(block,0xcd,sizeof(block));
        glReadPixels(2,3,3,2,fmt,type,block+8);E err=glGetError();verify(!err,fmt,type,__LINE__);if(err)continue;
        int size=type==GL_UNSIGNED_BYTE?1:type==GL_UNSIGNED_SHORT?2:4,pitch=(size*3+align-1)&~(align-1);
        for(int i=0;i<6;i++){
            auto ptr=block+8+pitch*(i/3)+size*(i%3);
            double value=fmt==GL_STENCIL_INDEX?double(ref[i]&255):double(ref[i]>>8)/16777215.0;
            if(type==GL_FLOAT){float f;memcpy(&f,ptr,4);verify(std::abs(double(f)-value)<1e-6,fmt,type,__LINE__);}
            else{U n=0;memcpy(&n,ptr,size);double top=fmt==GL_STENCIL_INDEX?1.0:size==1?255.0:size==2?65535.0:4294967295.0;
                verify(n==U(value*top+0.5),fmt,type,__LINE__);}
        }
        bool intact=true;
        for(int k=0;k<48;k++)if(k<8||(k>=8+3*size&&k<8+pitch)||k>=8+pitch+3*size)intact&=block[k]==0xcd;
        verify(intact,fmt,type,__LINE__);
    }
    glReadBuffer(target?GL_COLOR_ATTACHMENT0:GL_BACK);
 }
 attach(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,0);
 for(E fmt:{GL_DEPTH_COMPONENT,GL_STENCIL_INDEX}){
    U data=0xace11223;glReadPixels(0,0,1,1,fmt,GL_UNSIGNED_INT,&data);
    verify(glGetError()==GL_INVALID_OPERATION&&data==0xace11223,fmt,GL_UNSIGNED_INT,__LINE__);
 }
 bind(GL_FRAMEBUFFER,0);FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&fb);
 FN(DELETERENDERBUFFERS,DeleteRenderbuffers)(1,&rb);glDeleteTextures(1,&tex);ok("release");
 require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("checks=%u errors=%u\n",count,errors);require(!errors,"scalar DS reads");
 printf("PASS scalar113 %s\n",argv[1]);
}
