#define GL32_APP_TEST
#include "lab/probe5.cpp"
#include "lab/probe_samples5.hpp"
#undef main
// A fresh path: never submit a transfer unless both DSVs really have
// distinct 2D single-slice resources and the array-to-staging path is off.
int main(int argc,char**argv){
    SetErrorMode(3);setbuf(stdout,nullptr);Window w;
    require(argc==3&&wglMakeCurrent(w.dc,w.rc),"context");dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"D3D11");setup();
    auto split=(U(WINAPI*)(U))addr("gl32LabPhysicalDepthPlanes75");
    require(split!=nullptr,"no independent depth planes, stop before allocation");
    string mode=argv[1];int n=atoi(argv[2]);bool clip=mode=="clip",depth=mode!="stencil",stencil=mode!="depth";
    Target5 src(n),dst(n),untouched(n);
    U id;glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D_MULTISAMPLE_ARRAY,id);
    FN(TEXIMAGE3DMULTISAMPLE,TexImage3DMultisample)(GL_TEXTURE_2D_MULTISAMPLE_ARRAY,n,GL_DEPTH24_STENCIL8,96,96,4,GL_TRUE);ok("storage");
    require(split(id)==4,"unsafe storage, no blit");
    auto attach=FN(FRAMEBUFFERTEXTURELAYER,FramebufferTextureLayer);
    auto fb=FN(BINDFRAMEBUFFER,BindFramebuffer);
    auto init=[&](Target5& f,int layer,double z,int s){
        f.bind();attach(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,id,0,layer);
        require(FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"complete");
        zero4();glClearDepth(z);glClearStencil(s);glClear(GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);ok("plane clear");
    };
    init(untouched,0,0.5,174);init(dst,3,1.0,213);init(src,1,0.0,0);
    U p=program(v4,"#version 150 core\nuniform vec4 v;out vec4 c;void main(){gl_FragDepth=v.a;c=v;}");
    I loc=location5(p,"v");auto set=FN(UNIFORM4F,Uniform4f);auto mask=FN(SAMPLEMASKI,SampleMaski);
    glEnable(GL_DEPTH_TEST);glDepthFunc(GL_ALWAYS);glEnable(GL_STENCIL_TEST);glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE);
    glEnable(GL_SAMPLE_MASK);
    for(int i=0;i<n;i++){
        mask(0,1u<<i);glStencilFunc(GL_ALWAYS,19+13*i,255);set(loc,1,0,0,(i+1)/16.f);draw5();
    }
    glDisable(GL_SAMPLE_MASK);glStencilOp(GL_KEEP,GL_KEEP,GL_KEEP);glDepthFunc(GL_EQUAL);glDepthMask(0);glStencilMask(0);
    fb(GL_DRAW_FRAMEBUFFER,dst.f);
    if(clip){glScissor(24,28,32,36);glEnable(GL_SCISSOR_TEST);}
    require(split(id)==4,"storage changed before blit");
    printf("single-plane transfer %s n=%d\n",mode.c_str(),n);
    FN(BLITFRAMEBUFFER,BlitFramebuffer)(0,0,96,96,0,0,96,96,(depth?GL_DEPTH_BUFFER_BIT:0)|(stencil?GL_STENCIL_BUFFER_BIT:0),GL_NEAREST);
    ok("single-plane transfer");require(split(id)==4,"storage changed after blit");glDisable(GL_SCISSOR_TEST);
    puts("test preserved bits with hardware depth and stencil comparisons");
    for(int j=0;j<3;j++){
        (j==0?dst:j==1?src:untouched).bind();zero4();glEnable(GL_SAMPLE_MASK);
        for(int i=0;i<n;i++){
            mask(0,1u<<i);
            if(j==0&&clip){glStencilFunc(GL_EQUAL,213,255);set(loc,1,0,0,1);draw5();}
            glStencilFunc(GL_EQUAL,j==2?174:j==1||stencil?19+13*i:213,255);
            set(loc,0,1,0,j==2?0.5f:j==1||depth?(i+1)/16.f:1.f);draw5();
        }
        glDisable(GL_SAMPLE_MASK);
    }
    glDepthMask(1);glStencilMask(255);glDisable(GL_STENCIL_TEST);glDisable(GL_DEPTH_TEST);drop(p);fb(GL_FRAMEBUFFER,0);
    p=program(v4,"#version 150 core\nuniform sampler2DMS m;uniform int k;out vec4 c;void main(){c=texelFetch(m,ivec2(gl_FragCoord.xy),k);}");
    I k=location5(p,"k");
    for(auto f:{&dst,&src,&untouched}){
        glBindTexture(GL_TEXTURE_2D_MULTISAMPLE,f->t);
        for(int i=0;i<n;i++){
            FN(UNIFORM1I,Uniform1i)(k,i);zero4();draw5();pixel(31,33,0,255,0);
            bool outside=clip&&f==&dst;pixel(73,75,outside?255:0,outside?0:255,0);
        }
    }
    drop(p);
    if(mode=="sample"){
        puts("read back via sampler2DMSArray");
        p=program(v4,"#version 150 core\nuniform sampler2DMSArray d;uniform int k;out vec4 c;void main(){float z=texelFetch(d,ivec3(31,33,3),k).r;c=vec4(z,0.0,0.0,1.0);}");
        k=location5(p,"k");
        for(int i=0;i<n;i++){FN(UNIFORM1I,Uniform1i)(k,i);zero4();draw5();pixel(31,33,(i+1)*16,0,0);}
        dst.bind();glClearDepth(1);glClear(GL_DEPTH_BUFFER_BIT);fb(GL_FRAMEBUFFER,0);
        zero4();draw5();pixel(31,33,255,0,0);drop(p);
    }
    glDeleteTextures(1,&id);ok("cleanup");printf("PASS independent depth %s %d\n",mode.c_str(),n);
}
