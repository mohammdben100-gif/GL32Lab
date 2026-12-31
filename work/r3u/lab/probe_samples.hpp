static void supersample(){
    bool extra=stats().ssaa==4;
    require((SampleMaski.fn!=nullptr)==extra,"sample controls opt-in");
    U rb=0,f=0;GenRenderbuffers(1,&rb);BindRenderbuffer(GL_RENDERBUFFER,rb);
    require(IsRenderbuffer(rb),"renderbuffer active");
    GenFramebuffers(1,&f);BindFramebuffer(GL_FRAMEBUFFER,f);require(IsFramebuffer(f),"FBO active");
    RenderbufferStorage(GL_RENDERBUFFER,GL_RGBA8,96,96);
    FramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,rb);
    I value=-1;GetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_WIDTH,&value);require(value==96,"rb width");
    GetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,&value);
    require(U(value)==rb,"attachment name");F rgba[]={.2f,.6f,.8f,1};ClearBufferfv(GL_COLOR,0,rgba);
    printf("renderbuffer");pixel(24,48,51,153,204);puts("");ok("regular RB");
    FramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,0);
    if(extra){
        U tex[2];glGenTextures(2,tex);U programId=program(basicV,pass);
        RenderbufferStorageMultisample(GL_RENDERBUFFER,4,GL_RGBA8,96,96);
        GetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_SAMPLES,&value);require(value==4,"sample count");
        glBindTexture(GL_TEXTURE_2D_MULTISAMPLE,tex[0]);TexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE,4,GL_RGBA8,96,96,1);
        glBindTexture(GL_TEXTURE_2D_MULTISAMPLE_ARRAY,tex[1]);TexImage3DMultisample(GL_TEXTURE_2D_MULTISAMPLE_ARRAY,4,GL_RGBA8,96,96,3,1);
        for(U i=0;i<3;i++){
            BindFramebuffer(GL_FRAMEBUFFER,f);
            if(i==0)FramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,rb);
            if(i==1)FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D_MULTISAMPLE,tex[0],0);
            if(i==2)FramebufferTextureLayer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,tex[1],0,1);
            ok("sample attachment");
            require(CheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"sample target");
            for(U j=0;j<4;j++){
                F xy[2];GetMultisamplefv(GL_SAMPLE_POSITION,j,xy);
                require(xy[0]==.25f+.5f*(j%2)&&xy[1]==.25f+.5f*(j/2),"grid position");
            }
            clear();glEnable(GL_SAMPLE_MASK);SampleMaski(0,i==0?15:i==1?5:1);
            glDrawArrays(GL_TRIANGLES,0,3);glDisable(GL_SAMPLE_MASK);
            BindFramebuffer(GL_DRAW_FRAMEBUFFER,0);clear();
            BlitFramebuffer(0,0,96,96,0,0,96,96,GL_COLOR_BUFFER_BIT,GL_NEAREST);
            ok("SSAA resolve");BindFramebuffer(GL_FRAMEBUFFER,0);
            printf("ssaa_coverage_%u",4u>>i);pixel(24,48,51>>i,153>>i,204>>i);pixel(72,48,0,0,0);puts("");
            if(!i){
                frame("grid4");std::ifstream raw("grid4.rgba",std::ios::binary);
                int mixed=0;unsigned char bytes[4];
                while(raw.read((char*)bytes,4))if(bytes[2]>0&&bytes[2]<204)mixed++;
                printf("ssaa_partial_pixels=%d\n",mixed);require(mixed>10,"subpixel edge coverage");
            }
        }
        require(stats().resolves==3,"three GPU resolves");
        glDeleteTextures(2,tex);UseProgram(0);DeleteProgram(programId);
    }
    BindFramebuffer(GL_FRAMEBUFFER,0);DeleteFramebuffers(1,&f);DeleteRenderbuffers(1,&rb);
    require(!IsRenderbuffer(rb)&&!IsFramebuffer(f),"surface cleanup");ok("target cleanup");
}
