#pragma once
static void colors5(bool sampled){
    U f,tex[4];glGenTextures(4,tex);FN(GENFRAMEBUFFERS,GenFramebuffers)(1,&f);
    auto bind=FN(BINDFRAMEBUFFER,BindFramebuffer);bind(GL_FRAMEBUFFER,f);
    E type=sampled?GL_TEXTURE_2D_MULTISAMPLE:GL_TEXTURE_2D;
    for(int j=0;j<4;j++){
        glBindTexture(type,tex[j]);
        if(sampled)FN(TEXIMAGE2DMULTISAMPLE,TexImage2DMultisample)(type,4,GL_RGBA8,96,96,1);
        else glTexImage2D(type,0,GL_RGBA8,96,96,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
        FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0+j,type,tex[j],0);
        I name=0;
        FN(GETFRAMEBUFFERATTACHMENTPARAMETERIV,GetFramebufferAttachmentParameteriv)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0+j,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,&name);
        require(U(name)==tex[j],"color attachment identity");
    }
    E targets[]={GL_COLOR_ATTACHMENT3,GL_COLOR_ATTACHMENT2,GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};
    auto route=FN(DRAWBUFFERS,DrawBuffers);route(4,targets);ok("MRT route");
    E repeated[]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT0};route(2,repeated);
    require(glGetError()==GL_INVALID_OPERATION,"duplicate targets");
    for(int j=0;j<4;j++){I name=0;glGetIntegerv(GL_DRAW_BUFFER0+j,&name);require(U(name)==targets[j],"route persists");}
    require(FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"MRT status");
    U p=FN(CREATEPROGRAM,CreateProgram)();
    for(U id:{shader(GL_VERTEX_SHADER,v4),shader(GL_FRAGMENT_SHADER,R"(#version 150
out vec4 second;out vec4 first;out vec4 fourth;out vec4 third;
void main(){first=vec4(1.0,0.0,0.0,1.0);second=vec4(0.0,1.0,0.0,1.0);third=vec4(0.0,0.0,1.0,1.0);fourth=vec4(1.0);}
)")}){
        FN(ATTACHSHADER,AttachShader)(p,id);FN(DELETESHADER,DeleteShader)(id);
    }
    const char* outNames[]={"first","second","third","fourth"};
    for(int i=0;i<4;i++)FN(BINDFRAGDATALOCATION,BindFragDataLocation)(p,i,outNames[i]);
    FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");FN(LINKPROGRAM,LinkProgram)(p);
    I linked=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&linked);
    if(!linked){char err[4096]{};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,sizeof err,nullptr,err);puts(err);}
    require(linked,"MRT shader");for(int i=0;i<4;i++)require(FN(GETFRAGDATALOCATION,GetFragDataLocation)(p,outNames[i])==i,"output location");
    FN(USEPROGRAM,UseProgram)(p);zero4();if(sampled){glEnable(GL_SAMPLE_MASK);FN(SAMPLEMASKI,SampleMaski)(0,9);}
    draw5();if(sampled)glDisable(GL_SAMPLE_MASK);
    drop(p);
    int value=sampled?128:255;
    for(int i=0;i<4;i++){
        bind(GL_READ_FRAMEBUFFER,f);glReadBuffer(targets[i]);ok("read target");
        if(sampled){
            bind(GL_DRAW_FRAMEBUFFER,0);zero4();
            FN(BLITFRAMEBUFFER,BlitFramebuffer)(0,0,96,96,0,0,96,96,GL_COLOR_BUFFER_BIT,GL_NEAREST);
            bind(GL_READ_FRAMEBUFFER,0);ok("MRT resolve");
        }
        pixel(41,43,i==0||i==3?value:0,i==1||i==3?value:0,i==2||i==3?value:0);
    }
    bind(GL_FRAMEBUFFER,0);glDeleteTextures(4,tex);FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&f);ok("MRT lifetime");
    puts(sampled?"four_targets_grid=PASS":"four_targets=PASS");
}
static void legacySample5(){
    Target5 t(4);zero4();glEnable(GL_SAMPLE_MASK);FN(SAMPLEMASKI,SampleMaski)(0,7);
    glColor3f(0,1,1);glRectf(-1,-1,1,1);glDisable(GL_SAMPLE_MASK);ok("legacy grid");t.show();pixel(47,29,0,191,191);
    puts("legacy_samples=PASS");
}
