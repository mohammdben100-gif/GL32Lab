#pragma once
static void mip62(){
    U t=0;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);
    GLubyte red[]={255,0,0,255,255,0,0,255,255,0,0,255,255,0,0,255};
    GLubyte blue[]={0,0,255,255};
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,red);
    glTexImage2D(GL_TEXTURE_2D,1,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,blue);ok("level 1");
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST_MIPMAP_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    GLint size=0;glGetTexLevelParameteriv(GL_TEXTURE_2D,1,GL_TEXTURE_WIDTH,&size);require(size==1,"mipmap width");
    auto p=program(R"(#version 150
in vec2 pos;
uniform sampler2D atlas;
out vec4 tone;
void main(){
    tone=0.25*textureLod(atlas,vec2(0.25),0.0)+0.75*textureProjLod(atlas,vec3(0.5,0.5,2.0),1.0);
    gl_Position=vec4(pos,0.0,1.0);
})","#version 150\nin vec4 tone;out vec4 result;void main(){result=tone;}");
    FN(UNIFORM1I,Uniform1i)(location5(p,"atlas"),0);zero4();draw5();pixel(55,33,64,0,191);
    GLubyte green[]={0,255,0,255};
    glTexSubImage2D(GL_TEXTURE_2D,1,0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,green);ok("replace mip");
    draw5();pixel(55,33,64,191,0);
    glTexImage2D(GL_TEXTURE_2D,-1,GL_RGBA8,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,red);
    require(glGetError()==GL_INVALID_VALUE,"negative mip level");drop(p);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    p=program(v4,"#version 150 core\nuniform sampler2D atlas;out vec4 result;void main(){result=textureLod(atlas,vec2(0.25),0.25);}");
    FN(UNIFORM1I,Uniform1i)(location5(p,"atlas"),0);zero4();draw5();pixel(55,33,191,64,0);drop(p);
    glTexSubImage2D(GL_TEXTURE_2D,0,1,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,blue);
    p=program(v4,"#version 150\nuniform sampler2D atlas;out vec4 result;void main(){result=textureProjLod(atlas,vec3(-0.5,0.5,2.0),0.0);}");
    FN(UNIFORM1I,Uniform1i)(location5(p,"atlas"),0);zero4();draw5();pixel(55,33,0,0,255);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);draw5();pixel(55,33,255,0,0);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_MIRRORED_REPEAT);draw5();pixel(55,33,255,0,0);
    drop(p);glDeleteTextures(1,&t);
}
static void fragW(){
    auto p=program("#version 150\nin vec2 pos;void main(){gl_Position=vec4(pos*4.0,0.0,4.0);}",
        "#version 150\nout vec4 result;void main(){result=vec4(gl_FragCoord.w*0.125,gl_FragCoord.w,gl_FragCoord.z,1.0);}");
    zero4();draw5();pixel(30,31,8,64,128);drop(p);
}
static void outputs62(bool sampled){
    GLint limit=0;glGetIntegerv(GL_MAX_DRAW_BUFFERS,&limit);
    printf("max_draws=%d\n",limit);require(limit>=8,"eight draw slots");
    glGetIntegerv(GL_MAX_COLOR_ATTACHMENTS,&limit);require(limit>=8,"eight attachments");
    auto bind=FN(BINDFRAMEBUFFER,BindFramebuffer);U fb=0,t[8]={};E attachments[8]={};
    FN(GENFRAMEBUFFERS,GenFramebuffers)(1,&fb);bind(GL_FRAMEBUFFER,fb);glGenTextures(8,t);
    E target=sampled?GL_TEXTURE_2D_MULTISAMPLE:GL_TEXTURE_2D;
    string frag="#version 150\n";
    for(int i=0;i<8;++i){
        glBindTexture(target,t[i]);
        if(sampled)FN(TEXIMAGE2DMULTISAMPLE,TexImage2DMultisample)(target,4,GL_RGBA8,96,96,GL_TRUE);
        else glTexImage2D(target,0,GL_RGBA8,96,96,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
        attachments[i]=GL_COLOR_ATTACHMENT0+i;
        FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,attachments[i],target,t[i],0);
        frag+="out vec4 mark"+std::to_string(i)+";\n";
    }
    FN(DRAWBUFFERS,DrawBuffers)(8,attachments);
    ok("allocate eight");require(FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"eight attachments complete");
    frag+="void main(){";
    for(int i=0;i<8;i++)frag+="mark"+std::to_string(i)+"=vec4("+std::to_string(i+1)+".0/8.0,1.0,0.75,0.5);";
    frag+="}";
    auto p=FN(CREATEPROGRAM,CreateProgram)();
    for(auto id:{shader(GL_VERTEX_SHADER,v4),shader(GL_FRAGMENT_SHADER,frag)}){
        FN(ATTACHSHADER,AttachShader)(p,id);FN(DELETESHADER,DeleteShader)(id);
    }
    for(int i=0;i<8;++i)FN(BINDFRAGDATALOCATION,BindFragDataLocation)(p,7-i,("mark"+std::to_string(i)).c_str());
    FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");FN(LINKPROGRAM,LinkProgram)(p);
    I good=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&good);
    if(!good){char msg[2048]={};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,sizeof msg,nullptr,msg);puts(msg);}
    require(good,"eight outputs link");FN(USEPROGRAM,UseProgram)(p);
    zero4();glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    for(int i=0;i<8;i++){
        if(i&1)FN(ENABLEI,Enablei)(GL_BLEND,i);
        FN(COLORMASKI,ColorMaski)(i,1,i<4,1,1);
        I b[4]={};FN(GETINTEGERI_V,GetIntegeri_v)(GL_COLOR_WRITEMASK,i,b);
        require(b[0]&&b[1]==(i<4)&&b[2]&&b[3]&&int(FN(ISENABLEDI,IsEnabledi)(GL_BLEND,i))==(i&1),"indexed state");
        glGetIntegerv(GL_DRAW_BUFFER0+i,b);require(b[0]==I(attachments[i]),"routes");
    }
    ok("index states");draw5();glDisable(GL_BLEND);glColorMask(1,1,1,1);
    for(int i=0;i<8;++i){
        bind(GL_READ_FRAMEBUFFER,fb);glReadBuffer(attachments[i]);
        if(sampled){
            bind(GL_DRAW_FRAMEBUFFER,0);zero4();
            FN(BLITFRAMEBUFFER,BlitFramebuffer)(0,0,96,96,0,0,96,96,GL_COLOR_BUFFER_BIT,GL_NEAREST);
            bind(GL_READ_FRAMEBUFFER,0);
        }
        ok("read attachment");double k=(i&1)?.5:1.;
        pixel(27,39,int(round(k*255.*(8-i)/8.)),i<4?int(round(k*255.)):0,int(round(k*255.*.75)));
        require(!FN(ISENABLEDI,IsEnabledi)(GL_BLEND,i),"global disable");
    }
    FN(COLORMASKI,ColorMaski)(8,1,0,0,1);require(glGetError()==GL_INVALID_VALUE,"mask index");
    FN(ENABLEI,Enablei)(GL_BLEND,8);require(glGetError()==GL_INVALID_VALUE,"blend index");
    bind(GL_FRAMEBUFFER,0);glDeleteTextures(8,t);FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&fb);drop(p);ok("eight lifetime");
}
