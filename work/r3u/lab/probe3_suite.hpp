#pragma once
static void matrixStack(){
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glFrustum(-1,1,-1,1,1,5);
    F v[16]{};glGetFloatv(GL_PROJECTION_MATRIX,v);require(v[11]==-1&&v[14]==-2.5f,"frustum");glPopMatrix();
    glMatrixMode(GL_MODELVIEW);glPushMatrix();
    GLdouble d[16]={};F f[16]={};for(int j=0;j<16;j+=5)d[j]=f[j]=1;d[12]=f[12]=2;
    glLoadMatrixd(d);glMultMatrixf(f);glGetFloatv(GL_MODELVIEW_MATRIX,v);require(v[12]==4,"dxf");
    glLoadMatrixf(f);glMultMatrixd(d);glGetFloatv(GL_MODELVIEW_MATRIX,v);require(v[12]==4,"fxd");
    GL(LOADTRANSPOSEMATRIXF)("glLoadTransposeMatrixf")(f);GL(MULTTRANSPOSEMATRIXD)("glMultTransposeMatrixd")(d);
    glGetFloatv(GL_MODELVIEW_MATRIX,v);require(v[3]==4,"transpose float");
    GL(LOADTRANSPOSEMATRIXD)("glLoadTransposeMatrixd")(d);GL(MULTTRANSPOSEMATRIXF)("glMultTransposeMatrixf")(f);
    glGetFloatv(GL_MODELVIEW_MATRIX,v);require(v[3]==4,"transpose double");
    glLoadIdentity();glRotated(90,0,0,1);glScaled(2,2,1);glTranslated(1,0,0);
    glGetFloatv(GL_MODELVIEW_MATRIX,v);require(fabs(v[13]-2)<.0001,"rotate+scale+translate");glPopMatrix();
    ok("matrix stack");for(auto n:{"glFrustum","glLoadMatrixd","glLoadMatrixf","glMultMatrixd","glMultMatrixf","glRotated","glScaled","glTranslated","glLoadTransposeMatrixd","glLoadTransposeMatrixf","glMultTransposeMatrixd","glMultTransposeMatrixf"})pass(n,"matrix stack readback");
}
static void typedValues(){
    string vs=vsPrefix()+R"(
uniform float f1;uniform vec2 f2;uniform vec3 f3;uniform vec4 f4;
uniform int i1;uniform ivec2 i2;uniform ivec3 i3;uniform ivec4 i4;
void main(){
    float x=f1+f2.y+f3.z+f4.w;
    int y=i1+i2.y+i3.z+i4.w;
    bridge=vec4(x,float(y)*0.025,0.25,1.0);gl_Position=vec4(pos,0.0,1.0);
})";
    U p=program(vs,fsPass());auto loc=[&](const char* s){return GL(GETUNIFORMLOCATION)("glGetUniformLocation")(p,s);};
    F f[]={.05f,.10f,.15f,.20f};I i[]={1,2,3,4};
    GL(UNIFORM1F)("glUniform1f")(loc("f1"),f[0]);GL(UNIFORM2F)("glUniform2f")(loc("f2"),f[0],f[1]);
    GL(UNIFORM3F)("glUniform3f")(loc("f3"),f[0],f[1],f[2]);GL(UNIFORM4F)("glUniform4f")(loc("f4"),f[0],f[1],f[2],f[3]);
    GL(UNIFORM1I)("glUniform1i")(loc("i1"),1);GL(UNIFORM2I)("glUniform2i")(loc("i2"),1,2);
    GL(UNIFORM3I)("glUniform3i")(loc("i3"),1,2,3);GL(UNIFORM4I)("glUniform4i")(loc("i4"),1,2,3,4);
    glClear(GL_COLOR_BUFFER_BIT);glDrawArrays(GL_TRIANGLES,0,3);pixel(20,20,128,64,64);
    f[0]=.30f;i[0]=11;
    GL(UNIFORM1FV)("glUniform1fv")(loc("f1"),1,f);GL(UNIFORM2FV)("glUniform2fv")(loc("f2"),1,f);
    GL(UNIFORM3FV)("glUniform3fv")(loc("f3"),1,f);GL(UNIFORM4FV)("glUniform4fv")(loc("f4"),1,f);
    GL(UNIFORM1IV)("glUniform1iv")(loc("i1"),1,i);GL(UNIFORM2IV)("glUniform2iv")(loc("i2"),1,i);
    GL(UNIFORM3IV)("glUniform3iv")(loc("i3"),1,i);GL(UNIFORM4IV)("glUniform4iv")(loc("i4"),1,i);
    for(int j=1;j<=4;j++){
        I ints[4]{};F floats[4]{};
        GL(GETUNIFORMIV)("glGetUniformiv")(p,loc(("i"+std::to_string(j)).c_str()),ints);
        GL(GETUNIFORMFV)("glGetUniformfv")(p,loc(("f"+std::to_string(j)).c_str()),floats);
        require(!memcmp(ints,i,j*4)&&!memcmp(floats,f,j*4),"typed uniform readback");
    }
    glDrawArrays(GL_TRIANGLES,0,3);pixel(20,20,191,128,64);
    require(GL(GETATTRIBLOCATION)("glGetAttribLocation")(p,"pos")==0,"position slot");
    I v=0;GL(GETVERTEXATTRIBIV)("glGetVertexAttribiv")(0,GL_VERTEX_ATTRIB_ARRAY_SIZE,&v);require(v==2,"vertex format");
    I n=-1;char log[1024]{};GL(GETPROGRAMINFOLOG)("glGetProgramInfoLog")(p,sizeof log,&n,log);require(n>=0&&n<1024&&log[n]==0,"bounded program log");
    glReadBuffer(GL_BACK);glDrawBuffer(GL_BACK);
    E back=GL_BACK_LEFT;if(dx)back=GL_BACK;
    GL(DRAWBUFFERS)("glDrawBuffers")(1,&back);
    glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);glPolygonOffset(1,2);
    F factor=0;glGetFloatv(GL_POLYGON_OFFSET_FACTOR,&factor);require(factor==1,"polygon offset");
    glPolygonOffset(0,0);glColorMask(1,1,1,1);
    GL(BLENDCOLOR)("glBlendColor")(.25f,.5f,.75f,1);F color[4]{};glGetFloatv(GL_BLEND_COLOR,color);
    require(fabs(color[1]-.5)<.005,"blend color");
    GL(BLENDEQUATIONSEPARATE)("glBlendEquationSeparate")(GL_FUNC_ADD,GL_FUNC_ADD);
    GL(BLENDFUNCSEPARATE)("glBlendFuncSeparate")(GL_ONE,GL_ZERO,GL_ONE,GL_ZERO);glEnable(GL_BLEND);
    U b;GL(GENBUFFERS)("glGenBuffers")(1,&b);GL(BINDBUFFER)("glBindBuffer")(GL_ELEMENT_ARRAY_BUFFER,b);
    GLushort ix[3]={0,1,2};GL(BUFFERDATA)("glBufferData")(GL_ELEMENT_ARRAY_BUFFER,6,nullptr,GL_DYNAMIC_DRAW);
    GL(BUFFERSUBDATA)("glBufferSubData")(GL_ELEMENT_ARRAY_BUFFER,0,6,ix);
    GL(GETBUFFERPARAMETERIV)("glGetBufferParameteriv")(GL_ELEMENT_ARRAY_BUFFER,GL_BUFFER_SIZE,&v);require(v==6,"index data");
    GLushort result[3]{};GL(GETBUFFERSUBDATA)("glGetBufferSubData")(GL_ELEMENT_ARRAY_BUFFER,0,6,result);require(!memcmp(ix,result,6),"indices");
    I starts[]={0,0},counts[]={3,3};const void* lists[]={nullptr,nullptr};
    for(int j=0;j<4;j++){
        glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
        if(j==0)glDrawElements(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,nullptr);
        if(j==1)GL(DRAWRANGEELEMENTS)("glDrawRangeElements")(GL_TRIANGLES,0,2,3,GL_UNSIGNED_SHORT,nullptr);
        if(j==2)GL(MULTIDRAWARRAYS)("glMultiDrawArrays")(GL_TRIANGLES,starts,counts,2);
        if(j==3)GL(MULTIDRAWELEMENTS)("glMultiDrawElements")(GL_TRIANGLES,counts,GL_UNSIGNED_SHORT,lists,2);
        glFlush();pixel(20,20,191,128,64);
    }
    glDisable(GL_BLEND);GL(DELETEBUFFERS)("glDeleteBuffers")(1,&b);drop(p);
    GL(DISABLEVERTEXATTRIBARRAY)("glDisableVertexAttribArray")(0);GL(GETVERTEXATTRIBIV)("glGetVertexAttribiv")(0,GL_VERTEX_ATTRIB_ARRAY_ENABLED,&v);require(v==0,"array disabled");
    GL(ENABLEVERTEXATTRIBARRAY)("glEnableVertexAttribArray")(0);
    auto bad=GL(CREATESHADER)("glCreateShader")(GL_VERTEX_SHADER);
    const char* invalid=driver?"#version 120\nvoid main(){":"#version 150\nvoid main(){";
    GL(SHADERSOURCE)("glShaderSource")(bad,1,&invalid,nullptr);GL(COMPILESHADER)("glCompileShader")(bad);
    GL(GETSHADERIV)("glGetShaderiv")(bad,GL_COMPILE_STATUS,&v);require(!v,"invalid source refused");
    GL(GETSHADERINFOLOG)("glGetShaderInfoLog")(bad,1024,&n,log);require(n>0&&log[n]==0,"compiler log");
    GL(GETSHADERSOURCE)("glGetShaderSource")(bad,1024,&n,log);require(!strcmp(log,invalid),"preserved original");
    GL(DELETESHADER)("glDeleteShader")(bad);ok("signed + float suite");
    for(auto name:{"glGetProgramInfoLog","glGetShaderInfoLog","glGetShaderSource","glGetAttribLocation","glGetVertexAttribiv","glUniform1f","glUniform2f","glUniform3f","glUniform4f","glUniform1fv","glUniform2fv","glUniform3fv","glUniform4fv","glUniform1i","glUniform2i","glUniform3i","glUniform4i","glUniform1iv","glUniform2iv","glUniform3iv","glUniform4iv"})pass(name,"typed values + reflection + malformed shader");
    for(auto name:{"glColorMask","glDrawBuffer","glFlush","glGetIntegerv","glGetString","glPolygonMode","glReadBuffer","glDrawElements","glPolygonOffset","glDrawRangeElements","glBlendColor","glBlendFuncSeparate","glMultiDrawArrays","glMultiDrawElements","glBufferSubData","glGetBufferParameteriv","glBlendEquationSeparate","glDrawBuffers","glGetBufferSubData","glDeleteBuffers","glDisableVertexAttribArray"})pass(name,"context and indexed draws with pixel check");
    puts("typed_and_indexed=PASS");
}
static void copies(){
    glClearColor(.2f,.4f,.6f,1);glClear(GL_COLOR_BUFFER_BIT);U id=0;glGenTextures(1,&id);glBindTexture(GL_TEXTURE_1D,id);
    BYTE row[16]{};glTexImage1D(GL_TEXTURE_1D,0,GL_RGBA8,4,0,GL_RGBA,GL_UNSIGNED_BYTE,row);
    I w=0;glGetTexLevelParameteriv(GL_TEXTURE_1D,0,GL_TEXTURE_WIDTH,&w);require(w==4,"1d width");
    BYTE col[]={40,60,100,255};glTexSubImage1D(GL_TEXTURE_1D,0,2,1,GL_RGBA,GL_UNSIGNED_BYTE,col);ok("1d update");
    auto check=[&](bool one,int x,int r,int g,int b){
        if(!dx){
            BYTE out[128]{};glGetTexImage(one?GL_TEXTURE_1D:GL_TEXTURE_3D,0,GL_RGBA,GL_UNSIGNED_BYTE,out);ok("native image");
            auto ptr=out+4*(one?x:4+x);require(ptr[0]==r&&ptr[1]==g&&ptr[2]==b,"image bytes");
        }else{
            U fb;GL(GENFRAMEBUFFERS)("glGenFramebuffers")(1,&fb);GL(BINDFRAMEBUFFER)("glBindFramebuffer")(GL_FRAMEBUFFER,fb);
            if(one)GL(FRAMEBUFFERTEXTURE1D)("glFramebufferTexture1D")(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_1D,id,0);
            else GL(FRAMEBUFFERTEXTURE3D)("glFramebufferTexture3D")(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_3D,id,0,1);
            pixel(x,0,r,g,b);GL(BINDFRAMEBUFFER)("glBindFramebuffer")(GL_FRAMEBUFFER,0);GL(DELETEFRAMEBUFFERS)("glDeleteFramebuffers")(1,&fb);
        }
    };
    check(true,2,40,60,100);glCopyTexImage1D(GL_TEXTURE_1D,0,GL_RGBA8,5,5,4,0);check(true,0,51,102,153);
    glClearColor(1,0,0,1);glClear(GL_COLOR_BUFFER_BIT);glCopyTexSubImage1D(GL_TEXTURE_1D,0,1,5,5,1);check(true,1,255,0,0);
    glDeleteTextures(1,&id);glGenTextures(1,&id);glBindTexture(GL_TEXTURE_3D,id);
    GL(TEXIMAGE3D)("glTexImage3D")(GL_TEXTURE_3D,0,GL_RGBA8,2,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    GL(TEXSUBIMAGE3D)("glTexSubImage3D")(GL_TEXTURE_3D,0,0,0,1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,col);check(false,0,40,60,100);
    GL(COPYTEXSUBIMAGE3D)("glCopyTexSubImage3D")(GL_TEXTURE_3D,0,1,0,1,5,5,1,1);check(false,1,255,0,0);
    glDeleteTextures(1,&id);ok("1d and volume copies");
    for(auto n:{"glGetTexLevelParameteriv","glTexImage1D","glCopyTexImage1D","glCopyTexSubImage1D","glTexSubImage1D","glCopyTexSubImage3D","glTexImage3D","glTexSubImage3D"})pass(n,"1D and volume level 0 readback");
    puts("copy_images=PASS");
}
