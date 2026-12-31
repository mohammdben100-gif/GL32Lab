#pragma once
// Called with a complete FBO and a conventional shader/VBO bound.
static void extensionTests(API& gl,GLuint fbo,GLuint tex){
#define FN(T,n,ext) PFNGL##T##PROC n=nullptr;gl.load(n,#n,ext)
    FN(ISFRAMEBUFFER,IsFramebuffer,"EXT");
    FN(GETFRAMEBUFFERATTACHMENTPARAMETERIV,GetFramebufferAttachmentParameteriv,"EXT");
    FN(GENERATEMIPMAP,GenerateMipmap,"EXT");
    FN(FRAMEBUFFERTEXTURE1D,FramebufferTexture1D,"EXT");
    PFNGLFRAMEBUFFERTEXTURE3DPROC FramebufferTexture3D=nullptr;
    gl.load(FramebufferTexture3D,"FramebufferTexture3DEXT");
    if(inspector)require(!wglGetProcAddress("glFramebufferTexture3D"),"3D alias suppressed");
    FN(TEXIMAGE3D,TexImage3D,"");
    FN(GENRENDERBUFFERS,GenRenderbuffers,"EXT");
    FN(BINDRENDERBUFFER,BindRenderbuffer,"EXT");
    FN(RENDERBUFFERSTORAGE,RenderbufferStorage,"EXT");
    FN(ISRENDERBUFFER,IsRenderbuffer,"EXT");
    FN(GETRENDERBUFFERPARAMETERIV,GetRenderbufferParameteriv,"EXT");
    FN(FRAMEBUFFERRENDERBUFFER,FramebufferRenderbuffer,"EXT");
    FN(DELETERENDERBUFFERS,DeleteRenderbuffers,"EXT");
    FN(CLAMPCOLOR,ClampColor,"ARB");
    FN(GENQUERIES,GenQueries,"");FN(DELETEQUERIES,DeleteQueries,"");
    FN(BEGINQUERY,BeginQuery,"");FN(ENDQUERY,EndQuery,"");
    FN(BEGINCONDITIONALRENDER,BeginConditionalRender,"NV");
    FN(ENDCONDITIONALRENDER,EndConditionalRender,"NV");
#undef FN
    require(IsFramebuffer(fbo),"FBO exists");GLint value=0;
    GetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,&value);
    require(GLuint(value)==tex,"FBO attachment name");
    GLuint rb=0;GenRenderbuffers(1,&rb);BindRenderbuffer(GL_RENDERBUFFER,rb);
    RenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT16,64,64);
    GetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_WIDTH,&value);
    require(value==64&&IsRenderbuffer(rb),"renderbuffer");
    FramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,rb);
    require(gl.CheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"FBO depth");
    simple("FBO_depth16");
    FramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,0);
    BindRenderbuffer(GL_RENDERBUFFER,0);DeleteRenderbuffers(1,&rb);
    require(!IsRenderbuffer(rb),"renderbuffer deleted");ok("renderbuffer test");
    gl.BindFramebuffer(GL_FRAMEBUFFER,0);glBindTexture(GL_TEXTURE_2D,tex);GenerateMipmap(GL_TEXTURE_2D);
    glGetTexLevelParameteriv(GL_TEXTURE_2D,1,GL_TEXTURE_WIDTH,&value);require(value==32,"mipmap width");ok("mipmap");
    if(inspector){
        string v="#version 150\nin vec2 aPos;void main(){gl_Position=vec4(aPos,0.,1.);}";
        string f="#version 150\n// texture() is not code\nuniform sampler2D imageTex;out vec4 outColor;\nvoid main(){outColor=texture(imageTex,vec2(0.5));}";
        GLint prev=0;glGetIntegerv(GL_CURRENT_PROGRAM,&prev);
        GLuint p=gl.program(v,f);
        simple("sampler2D");
        gl.UseProgram(prev);gl.DeleteProgram(p);
    }
    glBindTexture(GL_TEXTURE_2D,0);gl.BindFramebuffer(GL_FRAMEBUFFER,fbo);
    for(GLenum target:{GL_TEXTURE_1D,GL_TEXTURE_3D}){
        GLuint layer=0;glGenTextures(1,&layer);glBindTexture(target,layer);
        glTexParameteri(target,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(target,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        if(target==GL_TEXTURE_1D){
            glTexImage1D(target,0,GL_RGBA8,64,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
            FramebufferTexture1D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,target,layer,0);
        }else{
            TexImage3D(target,0,GL_RGBA8,64,64,4,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
            FramebufferTexture3D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,target,layer,0,2);
        }
        ok("attach 1D/3D");
        GLenum status=gl.CheckFramebufferStatus(GL_FRAMEBUFFER);
        if(target==GL_TEXTURE_3D)printf("FBO_3D_EXT_status=0x%X\n",status);
        if(status==GL_FRAMEBUFFER_COMPLETE){
            glClearColor(0.2f,0.6f,0.8f,1);glClear(GL_COLOR_BUFFER_BIT);
            printf("FBO_%s",target==GL_TEXTURE_1D?"1D":"3D");checkPixel(32,0,51,153,204);puts("");
        }else require(target==GL_TEXTURE_3D,"1D framebuffer complete");
        glClearColor(0,0,0,1);
        gl.FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
        glBindTexture(target,0);glDeleteTextures(1,&layer);ok("restore 2D");
    }
    ClampColor(GL_CLAMP_READ_COLOR,GL_FIXED_ONLY);ok("clamp read");
    GLuint query=0;GenQueries(1,&query);
    for(int pass=0;pass<2;++pass){
        BeginQuery(GL_SAMPLES_PASSED,query);if(pass)glDrawArrays(GL_TRIANGLES,0,3);EndQuery(GL_SAMPLES_PASSED);
        glClear(GL_COLOR_BUFFER_BIT);
        BeginConditionalRender(query,GL_QUERY_WAIT);glDrawArrays(GL_TRIANGLES,0,3);EndConditionalRender();ok("conditional draw");
        printf("conditional%d",pass);checkPixel(32,32,pass?51:0,pass?153:0,pass?204:0);puts("");ok("conditional samples");
    }
    DeleteQueries(1,&query);
}
