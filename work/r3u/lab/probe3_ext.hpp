#pragma once
static void compressedCheck(){
    constexpr E format=GL_COMPRESSED_RED_RGTC1;BYTE data[32]{},ret[32]{},block[]={200,0,0,0,0,0,0,0};
    for(E t:{GL_TEXTURE_1D,GL_TEXTURE_2D,GL_TEXTURE_2D_ARRAY}){
        U id;glGenTextures(1,&id);glBindTexture(t,id);memset(ret,0xff,32);
        if(t==GL_TEXTURE_1D){
            GL(COMPRESSEDTEXIMAGE1D)("glCompressedTexImage1D")(t,0,format,8,0,16,data);
            GL(COMPRESSEDTEXSUBIMAGE1D)("glCompressedTexSubImage1D")(t,0,4,4,format,8,block);
        }else if(t==GL_TEXTURE_2D){
            GL(COMPRESSEDTEXIMAGE2D)("glCompressedTexImage2D")(t,0,format,8,4,0,16,data);
            GL(COMPRESSEDTEXSUBIMAGE2D)("glCompressedTexSubImage2D")(t,0,4,0,4,4,format,8,block);
        }else{
            GL(COMPRESSEDTEXIMAGE3D)("glCompressedTexImage3D")(t,0,format,4,4,2,0,16,data);
            GL(COMPRESSEDTEXSUBIMAGE3D)("glCompressedTexSubImage3D")(t,0,0,0,1,4,4,1,format,8,block);
        }
        ok("compressed upload");GL(GETCOMPRESSEDTEXIMAGE)("glGetCompressedTexImage")(t,0,ret);ok("compressed read");
        require(!memcmp(ret,data,8)&&!memcmp(ret+8,block,8)&&ret[16]==255,"block round trip");
        glDeleteTextures(1,&id);
    }
    glHint(GL_FRAGMENT_SHADER_DERIVATIVE_HINT,GL_NICEST);I mode=0;glGetIntegerv(GL_FRAGMENT_SHADER_DERIVATIVE_HINT,&mode);require(mode==GL_NICEST,"hint");
    GL(SAMPLECOVERAGE)("glSampleCoverage")(.5f,1);F value=0;glGetFloatv(GL_SAMPLE_COVERAGE_VALUE,&value);require(value==.5f,"coverage");
    GL(SAMPLECOVERAGE)("glSampleCoverage")(1,0);ok("compressed images");
    for(auto n:{"glCompressedTexImage1D","glCompressedTexImage2D","glCompressedTexImage3D","glCompressedTexSubImage1D","glCompressedTexSubImage2D","glCompressedTexSubImage3D","glGetCompressedTexImage"})pass(n,"RGTC1 payload and partial block replacement");
    pass("glHint","pixel shader compile hint state");pass("glSampleCoverage","state only");puts("BC4=PASS");
}
static void capabilities(){
    if(!dx){
        U sh=GL(CREATESHADER)("glCreateShader")(GL_GEOMETRY_SHADER);auto e=glGetError();
        printf("Intel GS handle=%u err=0x%x\n",sh,e);
        if(sh)GL(DELETESHADER)("glDeleteShader")(sh);
        U b;GL(GENBUFFERS)("glGenBuffers")(1,&b);GL(BINDBUFFER)("glBindBuffer")(GL_UNIFORM_BUFFER,b);
        printf("Intel UBO err=0x%x\n",glGetError());GL(DELETEBUFFERS)("glDeleteBuffers")(1,&b);
        U t;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D_ARRAY,t);
        auto bindErr=glGetError();
        GL(TEXIMAGE3D)("glTexImage3D")(GL_TEXTURE_2D_ARRAY,0,GL_RGBA8,4,4,2,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
        printf("Intel texture array bind err=0x%x upload err=0x%x\n",bindErr,glGetError());glDeleteTextures(1,&t);ok("legacy feature probes");
    }else{
        I limit=0;glGetIntegerv(GL_MAX_VERTEX_ATTRIBS,&limit);require(limit==16,"attribute limit");
        GL(ENABLEVERTEXATTRIBARRAY)("glEnableVertexAttribArray")(limit);
        require(glGetError()==GL_INVALID_VALUE,"attribute bound");
        U t;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D_ARRAY,t);
        BYTE layers[32]{};layers[16]=42;layers[18]=213;layers[19]=255;
        GL(TEXIMAGE3D)("glTexImage3D")(GL_TEXTURE_2D_ARRAY,0,GL_RGBA8,2,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,layers);
        U fb;GL(GENFRAMEBUFFERS)("glGenFramebuffers")(1,&fb);GL(BINDFRAMEBUFFER)("glBindFramebuffer")(GL_FRAMEBUFFER,fb);
        GL(FRAMEBUFFERTEXTURELAYER)("glFramebufferTextureLayer")(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,t,0,1);
        pixel(0,0,42,0,213);
        BYTE color[]={13,101,125,255};
        GL(TEXSUBIMAGE3D)("glTexSubImage3D")(GL_TEXTURE_2D_ARRAY,0,1,1,1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,color);
        pixel(1,1,13,101,125);
        GL(BINDFRAMEBUFFER)("glBindFramebuffer")(GL_FRAMEBUFFER,0);
        GL(DELETEFRAMEBUFFERS)("glDeleteFramebuffers")(1,&fb);glDeleteTextures(1,&t);
        pass("glTexSubImage3D","2D array layer 1 update");pass("glTexImage3D","2D array populated and sampled by FBO read");
        I slots=0,previous=0,selected=0;glGetIntegerv(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS,&slots);glGetIntegerv(GL_ACTIVE_TEXTURE,&previous);
        require(slots==16,"texture units");
        for(int i:{8,15}){
          GL(ACTIVETEXTURE)("glActiveTexture")(GL_TEXTURE0+i);glGetIntegerv(GL_ACTIVE_TEXTURE,&selected);
          require(glGetError()==GL_NO_ERROR&&selected==GL_TEXTURE0+i,"additional texture units");
        }
        GL(ACTIVETEXTURE)("glActiveTexture")(GL_TEXTURE0+slots);require(glGetError()==GL_INVALID_ENUM,"texture unit limit");
        glGetIntegerv(GL_ACTIVE_TEXTURE,&selected);require(selected==GL_TEXTURE0+15,"invalid texture preserves state");
        GL(ACTIVETEXTURE)("glActiveTexture")(previous);
        ok("extended features");puts("extended_B_targets=PASS");compressedCheck();
    }
    if(driver)return;
    GLint64 viewport[4]{};GL(GETINTEGER64V)("glGetInteger64v")(GL_VIEWPORT,viewport);
    require(viewport[2]==96&&viewport[3]==96,"wide viewport");
    U b[2]{};GL(GENBUFFERS)("glGenBuffers")(2,b);auto bind=GL(BINDBUFFER)("glBindBuffer");
    auto allocate=GL(BUFFERDATA)("glBufferData");U data[]={10,20,30,40};
    bind(GL_ARRAY_BUFFER,b[0]);allocate(GL_ARRAY_BUFFER,16,data,GL_STATIC_DRAW);
    GLint64 bytes=0;GL(GETBUFFERPARAMETERI64V)("glGetBufferParameteri64v")(GL_ARRAY_BUFFER,GL_BUFFER_SIZE,&bytes);require(bytes==16,"wide size");
    bind(GL_ELEMENT_ARRAY_BUFFER,b[1]);allocate(GL_ELEMENT_ARRAY_BUFFER,16,data,GL_DYNAMIC_DRAW);
    auto copy=GL(COPYBUFFERSUBDATA)("glCopyBufferSubData");copy(GL_ARRAY_BUFFER,GL_ELEMENT_ARRAY_BUFFER,4,0,8);U copied[4]{};
    GL(GETBUFFERSUBDATA)("glGetBufferSubData")(GL_ELEMENT_ARRAY_BUFFER,0,16,copied);
    require(copied[0]==20&&copied[1]==30&&copied[2]==30&&copied[3]==40,"copy bounds");
    copy(GL_ARRAY_BUFFER,GL_ELEMENT_ARRAY_BUFFER,8,12,8);require(glGetError()==GL_INVALID_VALUE,"oversized copy");
    GL(DELETEBUFFERS)("glDeleteBuffers")(2,b);
    F color[]={.25f,.5f,1,1};glClearColor(.75f,0,0,1);GL(CLEARBUFFERFV)("glClearBufferfv")(GL_COLOR,0,color);
    pixel(12,12,64,128,255);F clear[4]{};glGetFloatv(GL_COLOR_CLEAR_VALUE,clear);require(fabs(clear[0]-.75)<.01,"clear state preserved");
    I stencil=121;GL(CLEARBUFFERIV)("glClearBufferiv")(GL_STENCIL,0,&stencil);
    if(dx){U z=0;glReadPixels(10,10,1,1,GL_DEPTH_STENCIL,GL_UNSIGNED_INT_24_8,&z);require((z&255)==121,"stencil");}
    else{BYTE value=0;glReadPixels(10,10,1,1,GL_STENCIL_INDEX,GL_UNSIGNED_BYTE,&value);require(value==121,"stencil");}
    GL(CLEARBUFFERFI)("glClearBufferfi")(GL_DEPTH_STENCIL,0,.5f,73);
    if(dx){U z=0;glReadPixels(10,10,1,1,GL_DEPTH_STENCIL,GL_UNSIGNED_INT_24_8,&z);require((z&255)==73&&abs(int(z>>8)-8388608)<2,"depth-stencil");}
    else{BYTE value=0;F depth=0;glReadPixels(10,10,1,1,GL_STENCIL_INDEX,GL_UNSIGNED_BYTE,&value);glReadPixels(10,10,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);require(value==73&&fabs(depth-.5)<.001,"depth-stencil");}
    ok("bridge additions");
    for(auto n:{"glGetInteger64v","glGetBufferParameteri64v","glClearBufferfv","glClearBufferiv","glClearBufferfi","glCopyBufferSubData","glGetBufferSubData","glDeleteBuffers"})pass(n,"64-bit results + bounded buffer copy + RGBA8 D24S8 clears");
    puts("bridge_additions=PASS");
}
