static void extras(){
    I n=0;glGetIntegerv(GL_NUM_EXTENSIONS,&n);
    require(n==(stats().ssaa?2:1),"private extension count");
    string listed;for(int i=0;i<n;i++){if(i)listed+=" ";listed+=(const char*)GetStringi(GL_EXTENSIONS,i);}
    require(listed==(const char*)glGetString(GL_EXTENSIONS)&&!GetStringi(GL_EXTENSIONS,n)&&glGetError()==GL_INVALID_VALUE,"indexed extension strings");
    U f,tex[3];GenFramebuffers(1,&f);BindFramebuffer(GL_FRAMEBUFFER,f);glGenTextures(3,tex);
    glBindTexture(GL_TEXTURE_1D,tex[0]);glTexImage1D(GL_TEXTURE_1D,0,GL_RGBA8,96,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    FramebufferTexture1D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_1D,tex[0],0);ok("1d attach");
    F col[]={.6f,.2f,1,1};ClearBufferfv(GL_COLOR,0,col);printf("texture1D");pixel(37,0,153,51,255);puts("");
    glBindTexture(GL_TEXTURE_2D,tex[1]);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,64,64,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[1],0);
    ClearBufferfv(GL_COLOR,0,col);BindFramebuffer(GL_FRAMEBUFFER,0);GenerateMipmap(GL_TEXTURE_2D);
    I width=0;glGetTexLevelParameteriv(GL_TEXTURE_2D,6,GL_TEXTURE_WIDTH,&width);require(width==1,"mip size");
    unsigned char small[4]={};glGetTexImage(GL_TEXTURE_2D,6,GL_RGBA,GL_UNSIGNED_BYTE,small);
    ok("mipmap");printf("mip6=%u,%u,%u\n",small[0],small[1],small[2]);require(small[0]==153&&small[1]==51&&small[2]==255,"mip value");
    BindFramebuffer(GL_FRAMEBUFFER,f);glBindTexture(GL_TEXTURE_2D,tex[2]);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,96,96,0,GL_RGBA,GL_FLOAT,nullptr);
    FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[2],0);
    U wide=program(basicV,"#version 150\nout vec4 resultColor; void main(){resultColor=vec4(-0.5,2.5,0.5,1.0);}");
    F sample[4]={};
    for(int j=0;j<3;j++){
        ClampColor(GL_CLAMP_FRAGMENT_COLOR,j==1?GL_TRUE:GL_FALSE);
        ClampColor(GL_CLAMP_READ_COLOR,j==2?GL_TRUE:GL_FALSE);
        glDrawArrays(GL_TRIANGLES,0,3);glReadPixels(24,48,1,1,GL_RGBA,GL_FLOAT,sample);ok("clamp draw");
        printf("clamp%d=%.1f,%.1f\n",j,sample[0],sample[1]);require(sample[0]==(j?0.f:-.5f)&&sample[1]==(j?1.f:2.5f),"clamp behavior");
    }
    ClampColor(GL_CLAMP_READ_COLOR,GL_FIXED_ONLY);ClampColor(GL_CLAMP_FRAGMENT_COLOR,GL_FALSE);
    BindFramebuffer(GL_FRAMEBUFFER,0);DeleteFramebuffers(1,&f);glDeleteTextures(3,tex);
    UseProgram(0);DeleteProgram(wide);
    U ids[2]={};GenQueries(2,ids);U p=program(basicV,pass);
    for(int i=0;i<2;i++){
        BeginQuery(GL_SAMPLES_PASSED,ids[i]);if(i)glDrawArrays(GL_TRIANGLES,0,3);EndQuery(GL_SAMPLES_PASSED);
        clear();BeginConditionalRender(ids[i],GL_QUERY_WAIT);glDrawArrays(GL_TRIANGLES,0,3);EndConditionalRender();
        ok("conditional");printf("predication%d",i);pixel(24,48,i?51:0,i?153:0,i?204:0);puts("");
    }
    DeleteQueries(2,ids);UseProgram(0);DeleteProgram(p);ok("extra paths");
}
