#pragma once
struct Target5{
    U f=0,t=0;
    Target5(int n,E fmt=GL_RGBA8){
        glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D_MULTISAMPLE,t);
        FN(TEXIMAGE2DMULTISAMPLE,TexImage2DMultisample)(GL_TEXTURE_2D_MULTISAMPLE,n,fmt,96,96,GL_TRUE);
        FN(GENFRAMEBUFFERS,GenFramebuffers)(1,&f);bind();
        FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D_MULTISAMPLE,t,0);
        ok("sample target");require(FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"frame");
    }
    void bind(){FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,f);}
    void show(int src=0,int dst=0,int edge=96){
        auto fb=FN(BINDFRAMEBUFFER,BindFramebuffer);fb(GL_READ_FRAMEBUFFER,f);fb(GL_DRAW_FRAMEBUFFER,0);
        FN(BLITFRAMEBUFFER,BlitFramebuffer)(src,src,src+edge,src+edge,dst,dst,dst+edge,dst+edge,GL_COLOR_BUFFER_BIT,GL_NEAREST);
        fb(GL_FRAMEBUFFER,0);ok("resolve");
    }
    ~Target5(){
        FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,0);
        FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&f);glDeleteTextures(1,&t);
    }
};
static const string solid5="#version 150\nuniform vec4 tint;out vec4 col;void main(){col=tint;}";
static void rate5(int n){
    printf("testing_samples=%d\n",n);
    Target5 target(n);I v=0;
    glGetIntegerv(GL_SAMPLES,&v);require(v==n,"frame samples");glGetIntegerv(GL_SAMPLE_BUFFERS,&v);require(v==1,"one sample buffer");
    glGetTexLevelParameteriv(GL_TEXTURE_2D_MULTISAMPLE,0,GL_TEXTURE_SAMPLES,&v);require(v==n,"texture count");
    glGetTexLevelParameteriv(GL_TEXTURE_2D_MULTISAMPLE,0,GL_TEXTURE_FIXED_SAMPLE_LOCATIONS,&v);require(v==1,"texture locations");ok("sample state");
    auto get=FN(GETMULTISAMPLEFV,GetMultisamplefv);F xy[2]={};get(GL_SAMPLE_POSITION,n,xy);require(glGetError()==GL_INVALID_VALUE,"range error");
    auto mask=FN(SAMPLEMASKI,SampleMaski);auto query=FN(GETINTEGERI_V,GetIntegeri_v);
    U p=program(v4,solid5);I tint=location5(p,"tint");
    glEnable(GL_SAMPLE_MASK);zero4();
    for(int j=0;j<n;++j){
        get(GL_SAMPLE_POSITION,j,xy);int sx=n==8?4:n==1?1:2,sy=n/sx;
        require(xy[0]==(j%sx+.5f)/sx&&xy[1]==(j/sx+.5f)/sy,"locations");
        mask(0,1u<<j);query(GL_SAMPLE_MASK_VALUE,0,&v);require(v==(1<<j),"mask state");
        FN(UNIFORM4F,Uniform4f)(tint,(j+1.f)/n,j==0?1.f:0.f,1,1);draw5();
    }
    glDisable(GL_SAMPLE_MASK);drop(p);target.show();
    pixel(30,28,int(std::round(255.*(n+1)/(2*n))),int(std::round(255./n)),255);
    p=program(v4,"#version 150\nuniform sampler2DMS img;uniform int sampleN;out vec4 col;void main(){ivec2 dim=textureSize(img);col=texelFetch(img,dim/2,sampleN);}");
    for(int j=0;j<n;j++){FN(UNIFORM1I,Uniform1i)(location5(p,"sampleN"),j);draw5();pixel(12,11,int(std::round(255.*(j+1)/n)),j==0?255:0,255);}
    drop(p);
    p=program(v4,"#version 150\nout vec4 col;void main(){col=vec4(gl_FragCoord.xy/96.0,0.0,1.0);}");
    target.bind();zero4();draw5();FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,0);zero4();
    target.show(20,51,21);pixel(50,65,0,0,0);pixel(56,63,68,86,0);drop(p);
    printf("sample_rate_%d=PASS\n",n);
}
static void depth5(){
    puts("depth: allocate colour");
    Target5 target(4);U rb[2];FN(GENRENDERBUFFERS,GenRenderbuffers)(2,rb);
    auto attach=FN(FRAMEBUFFERRENDERBUFFER,FramebufferRenderbuffer);auto status=FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus);
    for(int k=0;k<2;k++){
        printf("depth: storage %d\n",k);FN(BINDRENDERBUFFER,BindRenderbuffer)(GL_RENDERBUFFER,rb[k]);
        FN(RENDERBUFFERSTORAGEMULTISAMPLE,RenderbufferStorageMultisample)(GL_RENDERBUFFER,k==0?2:4,GL_DEPTH24_STENCIL8,96,96);
        ok("depth buffer allocation");puts("depth: attach packed");
        attach(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,rb[k]);
        ok("depth/stencil attachment");
        auto state=status(GL_FRAMEBUFFER);printf("depth: check %x\n",state);
        require(state==(k==0?GL_FRAMEBUFFER_INCOMPLETE_MULTISAMPLE:GL_FRAMEBUFFER_COMPLETE),"sample mismatch");
        if(!k){glClear(GL_COLOR_BUFFER_BIT);require(glGetError()==GL_INVALID_FRAMEBUFFER_OPERATION,"mismatch clear rejected");}
    }
    glClearDepth(1);glClearStencil(0);zero4();glClear(GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
    glEnable(GL_STENCIL_TEST);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);
    glStencilFunc(GL_ALWAYS,3,255);glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE);
    U p=program(v4,solid5);I t=location5(p,"tint");auto tint=FN(UNIFORM4F,Uniform4f);
    auto mask=FN(SAMPLEMASKI,SampleMaski);
    glEnable(GL_SAMPLE_MASK);mask(0,5);tint(t,1,0,0,1);draw5();
    glDisable(GL_SAMPLE_MASK);glStencilOp(GL_KEEP,GL_KEEP,GL_KEEP);tint(t,0,0,1,1);draw5();
    target.show();pixel(20,20,128,0,128);
    target.bind();glDisable(GL_DEPTH_TEST);glStencilFunc(GL_EQUAL,3,255);tint(t,0,1,0,1);draw5();
    glDisable(GL_STENCIL_TEST);target.show();pixel(20,20,0,128,128);
    target.bind();attach(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,0);FN(DELETERENDERBUFFERS,DeleteRenderbuffers)(2,rb);
    drop(p);ok("depth lifetime");puts("depth_stencil_samples=PASS");
}
static void alpha5(){
    Target5 target(8);U p=program(v4,solid5);auto tint=FN(UNIFORM4F,Uniform4f);int t=location5(p,"tint");
    require(glIsEnabled(GL_MULTISAMPLE)&&!glIsEnabled(GL_SAMPLE_ALPHA_TO_COVERAGE),"sample defaults");
    glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);glEnable(GL_SAMPLE_ALPHA_TO_ONE);
    glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);
    tint(t,1,1,0,.375f);draw5();target.show();pixel(31,30,96,96,0);
    GLubyte px[4];glReadPixels(31,30,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);require(abs(int(px[3])-96)<=1,"alpha one");
    glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);glDisable(GL_SAMPLE_ALPHA_TO_ONE);
    target.bind();zero4();glEnable(GL_SAMPLE_COVERAGE);FN(SAMPLECOVERAGE,SampleCoverage)(.25f,GL_TRUE);
    tint(t,0,1,1,1);draw5();glDisable(GL_SAMPLE_COVERAGE);target.show();pixel(31,30,0,191,191);
    Target5 copy(8);zero4();FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_READ_FRAMEBUFFER,target.f);
    FN(BLITFRAMEBUFFER,BlitFramebuffer)(0,0,96,96,0,0,96,96,GL_COLOR_BUFFER_BIT,GL_NEAREST);copy.show();pixel(31,30,0,191,191);
    drop(p);puts("alpha_mask_copy=PASS");
}
static void floating5(){
    Target5 t(2,GL_RGBA32F);U p=program(v4,solid5);
    FN(UNIFORM4F,Uniform4f)(location5(p,"tint"),-.5f,2.f,.25f,1.f);draw5();drop(p);
    FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,0);
    p=program(v4,"#version 150\nuniform sampler2DMS img;out vec4 col;void main(){vec4 raw=texelFetch(img,ivec2(31,49),1);col=vec4(-raw.r,raw.g*0.5,raw.b,1.0);}");
    zero4();draw5();pixel(9,9,128,255,64);drop(p);puts("float_samples=PASS");
}
static void grid5(){
    I max=0;glGetIntegerv(GL_MAX_SAMPLES,&max);require(max==8,"max samples");
    for(int n:{1,2,4,8})rate5(n);
    depth5();alpha5();floating5();
}
static double cpu5(){
    FILETIME created,ended,kernel,user;
    require(GetProcessTimes(GetCurrentProcess(),&created,&ended,&kernel,&user),"cpu time");
    auto ms=[](FILETIME f){ULARGE_INTEGER t;t.LowPart=f.dwLowDateTime;t.HighPart=f.dwHighDateTime;return t.QuadPart/1e4;};
    return ms(kernel)+ms(user);
}
static void bench5(){
    Target5 target(4);U p=program(v4,solid5);
    FN(UNIFORM4F,Uniform4f)(location5(p,"tint"),1,.5f,.25f,1);zero4();
    auto fb=FN(BINDFRAMEBUFFER,BindFramebuffer);auto blit=FN(BLITFRAMEBUFFER,BlitFramebuffer);
    auto frame=[&](){
        fb(GL_DRAW_FRAMEBUFFER,target.f);glDrawArrays(GL_TRIANGLES,0,3);
        fb(GL_DRAW_FRAMEBUFFER,0);blit(0,0,96,96,0,0,96,96,GL_COLOR_BUFFER_BIT,GL_NEAREST);
    };
    for(int i=0;i<12;i++)frame();glFinish();ok("warmup");auto s0=counters5();
    for(int k=0;k<3;k++){
        using clock=std::chrono::steady_clock;
        double cpu=cpu5();auto start=clock::now();
        for(int i=0;i<3000;i++)frame();glFinish();
        double elapsed=std::chrono::duration<double,std::milli>(clock::now()-start).count();
        printf("SAMPLE_BENCH %d 3000 %.4f %.4f\n",k,elapsed,cpu5()-cpu);ok("sample bench");
    }
    auto s1=counters5();
    printf("steady draws=%u resolves=%u compiles=%u reads=%u uploads=%u\n",s1.draws-s0.draws,s1.resolves-s0.resolves,s1.compiled-s0.compiled,s1.reads-s0.reads,s1.uploads-s0.uploads);
    require(s1.resolves-s0.resolves==9000&&s1.draws-s0.draws==9000&&s1.compiled==s0.compiled&&s1.reads==s0.reads&&s1.uploads==s0.uploads,"steady frame");
    fb(GL_FRAMEBUFFER,0);pixel(19,19,255,128,64);drop(p);puts("bench5=PASS");
}
