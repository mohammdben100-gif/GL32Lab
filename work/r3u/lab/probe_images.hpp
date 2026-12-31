static void images(){
    ClearBufferfi(GL_DEPTH_STENCIL,0,.5f,79);
    U z=0;glReadPixels(20,20,1,1,GL_DEPTH_STENCIL,GL_UNSIGNED_INT_24_8,&z);ok("depth read");
    printf("depth_stencil=%x\n",z);
    require((z&255)==79&&abs(int(z>>8)-8388608)<=1,"D24S8");
    U f[2],t[5];GenFramebuffers(2,f);glGenTextures(5,t);
    BindFramebuffer(GL_FRAMEBUFFER,f[0]);
    glBindTexture(GL_TEXTURE_3D,t[0]);
    TexImage3D(GL_TEXTURE_3D,0,GL_RGBA8,96,96,4,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    FramebufferTexture3D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_3D,t[0],0,2);
    require(CheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"3D attach");
    U p=program(basicV,frag,geom);
    clear();glDrawArrays(GL_TRIANGLES,0,3);printf("slice_3d_2");pixel(72,48,204,153,51);puts("");
    FramebufferTextureLayer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,t[0],0,1);
    F col[]={0.4f,0.2f,0.8f,1};ClearBufferfv(GL_COLOR,0,col);printf("slice_3d_1");pixel(72,48,102,51,204);puts("");
    FramebufferTextureLayer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,t[0],0,2);
    printf("slice_3d_preserved");pixel(72,48,204,153,51);puts("");frame("slice");
    glBindTexture(GL_TEXTURE_2D_ARRAY,t[1]);TexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGBA8,96,96,3,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    FramebufferTextureLayer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,t[1],0,1);ClearBufferfv(GL_COLOR,0,col);
    BindFramebuffer(GL_FRAMEBUFFER,f[1]);glBindTexture(GL_TEXTURE_2D,t[2]);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,96,96,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    FramebufferTexture(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,t[2],0);clear();
    BindFramebuffer(GL_READ_FRAMEBUFFER,f[0]);BindFramebuffer(GL_DRAW_FRAMEBUFFER,f[1]);
    BlitFramebuffer(0,0,30,30,20,40,50,70,GL_COLOR_BUFFER_BIT,GL_NEAREST);ok("blit");
    BindFramebuffer(GL_FRAMEBUFFER,f[1]);printf("blit");pixel(25,44,102,51,204);pixel(25,22,0,0,0);puts("");
    for(int j=0;j<2;j++){
        glBindTexture(GL_TEXTURE_2D,t[3+j]);
        glTexImage2D(GL_TEXTURE_2D,0,j?GL_RGBA8UI:GL_RGBA8I,96,96,0,GL_RGBA_INTEGER,j?GL_UNSIGNED_BYTE:GL_BYTE,nullptr);
        FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t[3+j],0);
        I sv[]={-70,56,-20,1},back[4]={};U uv[]={199,24,131,255},copy[4]={};
        if(j){
            TexParameterIuiv(GL_TEXTURE_2D,GL_TEXTURE_BORDER_COLOR,uv);
            GetTexParameterIuiv(GL_TEXTURE_2D,GL_TEXTURE_BORDER_COLOR,copy);require(!memcmp(uv,copy,16),"unsigned border");
            ClearBufferuiv(GL_COLOR,0,uv);unsigned char px[4]={};glReadPixels(5,17,1,1,GL_RGBA_INTEGER,GL_UNSIGNED_BYTE,px);
            printf("uint_clear=%u,%u,%u\n",px[0],px[1],px[2]);
            for(int a=0;a<4;a++)require(px[a]==uv[a],"unsigned clear");
        }else{
            TexParameterIiv(GL_TEXTURE_2D,GL_TEXTURE_BORDER_COLOR,sv);
            GetTexParameterIiv(GL_TEXTURE_2D,GL_TEXTURE_BORDER_COLOR,back);require(!memcmp(sv,back,16),"signed border");
            ClearBufferiv(GL_COLOR,0,sv);signed char px[4]={};glReadPixels(5,17,1,1,GL_RGBA_INTEGER,GL_BYTE,px);
            printf("int_clear=%d,%d,%d\n",px[0],px[1],px[2]);
            for(int a=0;a<4;a++)require(px[a]==sv[a],"signed clear");
        }
        ok("integer colors");
    }
    BindFramebuffer(GL_FRAMEBUFFER,0);DeleteFramebuffers(2,f);glDeleteTextures(5,t);
    clear();ColorMaski(0,1,0,1,1);Enablei(GL_BLEND,0);require(IsEnabledi(GL_BLEND,0),"blend enabled");
    GLboolean mask[4]={};GetBooleani_v(GL_COLOR_WRITEMASK,0,mask);
    require(mask[0]&&!mask[1]&&mask[2]&&mask[3],"color mask");
    glDrawArrays(GL_TRIANGLES,0,3);printf("masked");pixel(72,48,204,0,51);puts("");
    Disablei(GL_BLEND,0);require(!IsEnabledi(GL_BLEND,0),"blend disabled");ColorMaski(0,1,1,1,1);
    UseProgram(0);DeleteProgram(p);ok("image tests");
}
