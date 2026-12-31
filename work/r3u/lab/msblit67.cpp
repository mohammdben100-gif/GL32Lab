#define GL32_APP_TEST
#include "probe5.cpp"
#include "probe_samples5.hpp"
#undef main
int main(int argc,char** argv){
    SetErrorMode(3);setbuf(stdout,nullptr);require(argc==3,"mode rate");Window w;
    require(wglMakeCurrent(w.dc,w.rc),"context");dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"D3D11");setup();
    string mode=argv[1];int n=atoi(argv[2]),destN=mode=="mismatch"?(n==4?2:4):n;
    Target5 src(n),dst(destN);U rb[2]={},array=0;
    FN(GENRENDERBUFFERS,GenRenderbuffers)(2,rb);
    bool tex=mode=="layers";
    if(tex){
        puts("allocate D24S8 array");
        glGenTextures(1,&array);glBindTexture(GL_TEXTURE_2D_MULTISAMPLE_ARRAY,array);
        FN(TEXIMAGE3DMULTISAMPLE,TexImage3DMultisample)(GL_TEXTURE_2D_MULTISAMPLE_ARRAY,n,GL_DEPTH24_STENCIL8,96,96,3,1);
    }
    for(int i=0;i<2;++i){
        printf("attach and clear %d\n",i);
        (i?dst:src).bind();
        if(tex)FN(FRAMEBUFFERTEXTURELAYER,FramebufferTextureLayer)(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,array,0,i+1);
        else{
            FN(BINDRENDERBUFFER,BindRenderbuffer)(GL_RENDERBUFFER,rb[i]);
            FN(RENDERBUFFERSTORAGEMULTISAMPLE,RenderbufferStorageMultisample)(GL_RENDERBUFFER,i?destN:n,GL_DEPTH24_STENCIL8,96,96);
            FN(FRAMEBUFFERRENDERBUFFER,FramebufferRenderbuffer)(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,rb[i]);
        }
        ok("attach");require(FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"complete");
        glClearDepth(1);glClearStencil(201);zero4();glClear(GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);ok("clear");
    }
    src.bind();
    puts("write per sample");
    U p=program(v4,"#version 150 core\nuniform vec4 tint;out vec4 c;void main(){gl_FragDepth=tint.a;c=tint;}");
    I loc=location5(p,"tint");auto tint=FN(UNIFORM4F,Uniform4f);auto mask=FN(SAMPLEMASKI,SampleMaski);
    glEnable(GL_STENCIL_TEST);glEnable(GL_DEPTH_TEST);glEnable(GL_SAMPLE_MASK);glDepthFunc(GL_ALWAYS);
    glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE);
    for(int i=0;i<n;i++){
        mask(0,1u<<i);glStencilFunc(GL_ALWAYS,17+3*i,255);
        tint(loc,1,0,0,(i+1)/16.f);draw5();
    }
    glDisable(GL_SAMPLE_MASK);glStencilOp(GL_KEEP,GL_KEEP,GL_KEEP);
    glDepthMask(0);glDepthFunc(GL_EQUAL);glStencilMask(0);
    auto fb=FN(BINDFRAMEBUFFER,BindFramebuffer);
    fb(GL_DRAW_FRAMEBUFFER,dst.f);auto blit=FN(BLITFRAMEBUFFER,BlitFramebuffer);
    bool clipped=mode=="clip",none=mode=="empty";
    if(clipped||none){glEnable(GL_SCISSOR_TEST);glScissor(16,32,none?0:48,40);}
    U bits=(mode=="depth"?GL_DEPTH_BUFFER_BIT:mode=="stencil"?GL_STENCIL_BUFFER_BIT:GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
    if(mode=="color")bits|=GL_COLOR_BUFFER_BIT;
    printf("transfer mode=%s samples=%d\n",argv[1],n);
    if(mode!="control")blit(0,0,96,96,0,0,mode=="size"?92:96,96,bits,mode=="linear"?GL_LINEAR:GL_NEAREST);
    bool bad=mode=="linear"||mode=="mismatch"||mode=="size";E error=glGetError();
    printf("%s n=%d blit error=%04x\n",argv[1],n,unsigned(error));require(error==(bad?GL_INVALID_OPERATION:GL_NO_ERROR),"blit result");
    glDisable(GL_SCISSOR_TEST);
    auto& target=mode=="control"?src:dst;target.bind();
    if(mode=="color"){target.show();pixel(23,52,255,0,0);target.bind();zero4();}
    glEnable(GL_SAMPLE_MASK);
    int count=destN;
    puts("compare stencil and depth on GPU");
    for(int i=0;i<count;i++){
        mask(0,1u<<i);
        glStencilFunc(GL_EQUAL,201,255);tint(loc,0,1,0,1);draw5();
        glStencilFunc(GL_EQUAL,mode=="depth"?201:17+3*i,255);
        tint(loc,0,0,1,mode=="stencil"?1.f:(i+1)/16.f);draw5();
    }
    glDisable(GL_SAMPLE_MASK);glDisable(GL_STENCIL_TEST);glDisable(GL_DEPTH_TEST);glDepthMask(1);glStencilMask(255);drop(p);
    fb(GL_FRAMEBUFFER,0);glBindTexture(GL_TEXTURE_2D_MULTISAMPLE,target.t);
    p=program(v4,"#version 150 core\nuniform sampler2DMS img;uniform int k;out vec4 c;void main(){c=texelFetch(img,ivec2(gl_FragCoord.xy),k);}");
    loc=location5(p,"k");
    puts("read each sample");
    for(int i=0;i<count;i++){
        FN(UNIFORM1I,Uniform1i)(loc,i);zero4();draw5();
        bool copied=!bad&&!none;pixel(23,52,0,copied?0:255,copied?255:0);
        if(clipped){pixel(23,22,0,255,0);pixel(14,52,0,255,0);pixel(65,52,0,255,0);pixel(23,72,0,255,0);}
    }
    drop(p);FN(DELETERENDERBUFFERS,DeleteRenderbuffers)(2,rb);if(array)glDeleteTextures(1,&array);
    ok("end");printf("PASS %s n=%d\n",argv[1],n);
}
