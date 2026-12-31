#define main oldProbeEntry
#include "probe3.cpp"
#undef main
static const string v4="#version 150\nin vec2 pos;void main(){gl_Position=vec4(pos,0.0,1.0);}";
static void zero4(){glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);}
static void fixed4(){
    glViewport(0,0,96,96);zero4();
    glEnable(GL_LIGHTING);glEnable(GL_LIGHT0);glNormal3f(0,0,1);
    glRectf(-1,-1,1,1);ok("light");pixel(48,48,214,214,214);
    glNormal3f(0,0,-1);glRectf(-1,-1,1,1);pixel(48,48,10,10,10);glDisable(GL_LIGHTING);glDisable(GL_LIGHT0);puts("lighting=PASS");
    GLdouble eq[4]={1,0,0,0};glClipPlane(GL_CLIP_PLANE0,eq);glEnable(GL_CLIP_PLANE0);
    zero4();glColor3f(1,0,0);glRectf(-1,-1,1,1);ok("clip");pixel(16,48,0,0,0);pixel(76,48,255,0,0);glDisable(GL_CLIP_PLANE0);puts("clip=PASS");
    GLubyte mask[128];memset(mask,0xaa,sizeof mask);glPolygonStipple(mask);glEnable(GL_POLYGON_STIPPLE);
    zero4();glRectf(-1,-1,1,1);ok("stipple");pixel(16,48,255,0,0);pixel(17,48,0,0,0);glDisable(GL_POLYGON_STIPPLE);puts("stipple=PASS");
    zero4();U list=glGenLists(1);glNewList(list,GL_COMPILE);glColor3f(0,1,1);glBegin(GL_TRIANGLES);
    glVertex2f(-1,-1);glVertex2f(3,-1);glVertex2f(-1,3);glEnd();glEndList();ok("list compile");pixel(48,48,0,0,0);
    glCallList(list);pixel(48,48,0,255,255);glDeleteLists(list,1);require(!glIsList(list),"list lifetime");puts("lists=PASS");
    zero4();F xy[]={-1,-1,3,-1,-1,3},color[]={1,0,1,1,0,1,1,0,1};
    glVertexPointer(2,GL_FLOAT,0,xy);glColorPointer(3,GL_FLOAT,0,color);
    glEnableClientState(GL_VERTEX_ARRAY);glEnableClientState(GL_COLOR_ARRAY);glDrawArrays(GL_TRIANGLES,0,3);
    glDisableClientState(GL_VERTEX_ARRAY);glDisableClientState(GL_COLOR_ARRAY);ok("clients");pixel(48,48,255,0,255);puts("client_draw=PASS");
}
static void translate4(){
    auto sh=GL(CREATESHADER)("glCreateShader")(GL_FRAGMENT_SHADER);
    const char* invalid="#version 150\nout vec4 col;void main(){col=missingSymbol;}";
    GL(SHADERSOURCE)("glShaderSource")(sh,1,&invalid,nullptr);GL(COMPILESHADER)("glCompileShader")(sh);
    I status=1,len=0;GL(GETSHADERIV)("glGetShaderiv")(sh,GL_COMPILE_STATUS,&status);
    char log[512]={};GL(GETSHADERINFOLOG)("glGetShaderInfoLog")(sh,sizeof log,&len,log);
    require(status==0&&len>0&&log[0],"invalid symbol rejected at compile");GL(DELETESHADER)("glDeleteShader")(sh);ok("negative");puts("compile_negative=PASS");
    U p=program(v4,"#version 150 compatibility\nvoid main(){gl_FragColor=vec4(0.5,0.25,1.0,1.0);}");
    zero4();glDrawArrays(GL_TRIANGLES,0,3);pixel(48,48,128,64,255);drop(p);puts("compat_fragcolor=PASS");
    string common="#version 150\nlayout(std140) uniform Scene {vec4 tint;};";
    p=program(common+"in vec2 pos;out vec4 shade;void main(){shade=tint;gl_Position=vec4(pos,0.0,1.0);}",
        common+"in vec4 shade;out vec4 col;void main(){col=shade+tint;}");
    U b=0;GL(GENBUFFERS)("glGenBuffers")(1,&b);GL(BINDBUFFER)("glBindBuffer")(GL_UNIFORM_BUFFER,b);
    F data[]={.25f,.5f,.125f,.5f};GL(BUFFERDATA)("glBufferData")(GL_UNIFORM_BUFFER,16,data,GL_STATIC_DRAW);
    GL(BINDBUFFERBASE)("glBindBufferBase")(GL_UNIFORM_BUFFER,0,b);
    zero4();glDrawArrays(GL_TRIANGLES,0,3);ok("shared block");pixel(48,48,128,255,64);
    GL(DELETEBUFFERS)("glDeleteBuffers")(1,&b);drop(p);puts("shared_ubo=PASS");
}
static void mixed4(){
    auto p=program("#version 120\nattribute vec2 pos;varying vec4 color;void main(){color=vec4(1.0,0.25,0.0,1.0);gl_Position=vec4(pos,0.0,1.0);}",
        "#version 120\nvarying vec4 color;void main(){gl_FragColor=color;}");
    zero4();glDrawArrays(GL_TRIANGLES,0,3);pixel(25,25,255,64,0);drop(p);puts("glsl120=PASS");
    string common="#version 150 core\nlayout(std140) uniform Mixed {mat4 mvp;float gain;vec2 offset;vec4 baseColor;};";
    p=program(common+"in vec2 pos;void main(){gl_Position=mvp*vec4(pos+offset,0.0,1.0);}",
              common+"out vec4 col;void main(){col=baseColor*gain;}");
    const char* names[]={"mvp","gain","offset","baseColor"};U indices[4];I offsets[4]{},stride[4]{},bytes=0,count=0;
    GL(GETUNIFORMINDICES)("glGetUniformIndices")(p,4,names,indices);
    auto query=GL(GETACTIVEUNIFORMSIV)("glGetActiveUniformsiv");
    query(p,4,indices,GL_UNIFORM_OFFSET,offsets);query(p,4,indices,GL_UNIFORM_MATRIX_STRIDE,stride);
    auto block=GL(GETACTIVEUNIFORMBLOCKIV)("glGetActiveUniformBlockiv");
    block(p,0,GL_UNIFORM_BLOCK_DATA_SIZE,&bytes);block(p,0,GL_UNIFORM_BLOCK_ACTIVE_UNIFORMS,&count);
    ok("std140 queries");printf("std140 offsets=%d,%d,%d,%d stride=%d size=%d members=%d\n",offsets[0],offsets[1],offsets[2],offsets[3],stride[0],bytes,count);
    require(offsets[0]==0&&offsets[1]==64&&offsets[2]==72&&offsets[3]==80&&stride[0]==16&&!stride[1]&&bytes==96&&count==4,"std140 layout");
    F data[]={1,0,0,0, 0,1,0,0, 0,0,1,0, 1,0,0,1, .5f,0,0,0, 1,0,.5f,1};
    U b=0;GL(GENBUFFERS)("glGenBuffers")(1,&b);GL(BINDBUFFER)("glBindBuffer")(GL_UNIFORM_BUFFER,b);
    GL(BUFFERDATA)("glBufferData")(GL_UNIFORM_BUFFER,sizeof data,data,GL_STATIC_DRAW);
    GL(BINDBUFFERBASE)("glBindBufferBase")(GL_UNIFORM_BUFFER,0,b);
    zero4();glDrawArrays(GL_TRIANGLES,0,3);ok("std140 mixed");pixel(15,20,0,0,0);pixel(70,20,128,0,64);
    drop(p);GL(DELETEBUFFERS)("glDeleteBuffers")(1,&b);puts("std140_mixed=PASS");
    for(E target:{GL_TEXTURE_1D,GL_TEXTURE_2D,GL_TEXTURE_2D_ARRAY,GL_TEXTURE_3D}){
        U t=0;glGenTextures(1,&t);glBindTexture(target,t);GLubyte texels[32]={};
        int num=target==GL_TEXTURE_1D?2:target==GL_TEXTURE_2D?4:8;
        texels[4*num-4]=55;texels[4*num-3]=144;texels[4*num-2]=233;texels[4*num-1]=255;
        glTexParameteri(target,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(target,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        if(target==GL_TEXTURE_1D)glTexImage1D(target,0,GL_RGBA8,2,0,GL_RGBA,GL_UNSIGNED_BYTE,texels);
        else if(target==GL_TEXTURE_2D)glTexImage2D(target,0,GL_RGBA8,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,texels);
        else GL(TEXIMAGE3D)("glTexImage3D")(target,0,GL_RGBA8,2,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,texels);
        ok("upload test image");
        string sampler=num==2?"sampler1D":num==4?"sampler2D":target==GL_TEXTURE_3D?"sampler3D":"sampler2DArray";
        string coord=num==2?"0.75":num==4?"vec2(0.75)":"vec3(0.75)";
        p=program(v4,"#version 150\nuniform "+sampler+" img;out vec4 col;void main(){col=0.5*(texture(img,"+coord+")+texelFetch(img,textureSize(img,0)/2,0));}");
        zero4();glDrawArrays(GL_TRIANGLES,0,3);ok("texture/size/fetch");pixel(37,35,55,144,233);
        drop(p);glDeleteTextures(1,&t);printf("%s=PASS\n",sampler.c_str());
    }
}
static void samples4(bool array){
    U fb=0,t=0;E target=array?GL_TEXTURE_2D_MULTISAMPLE_ARRAY:GL_TEXTURE_2D_MULTISAMPLE;
    glGenTextures(1,&t);glBindTexture(target,t);
    if(array)GL(TEXIMAGE3DMULTISAMPLE)("glTexImage3DMultisample")(target,4,GL_RGBA8,96,96,2,1);
    else GL(TEXIMAGE2DMULTISAMPLE)("glTexImage2DMultisample")(target,4,GL_RGBA8,96,96,1);
    GL(GENFRAMEBUFFERS)("glGenFramebuffers")(1,&fb);
    auto bind=GL(BINDFRAMEBUFFER)("glBindFramebuffer");bind(GL_FRAMEBUFFER,fb);
    if(array)GL(FRAMEBUFFERTEXTURELAYER)("glFramebufferTextureLayer")(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,t,0,1);
    else GL(FRAMEBUFFERTEXTURE2D)("glFramebufferTexture2D")(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,target,t,0);
    require(GL(CHECKFRAMEBUFFERSTATUS)("glCheckFramebufferStatus")(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"samples FBO");
    U p=program(v4,"#version 150\nuniform vec4 tint;out vec4 col;void main(){col=tint;}");
    auto loc=GL(GETUNIFORMLOCATION)("glGetUniformLocation");I tint=loc(p,"tint");require(tint>=0,"tint");
    const int rgb[4][3]={{1,0,0},{0,1,0},{0,0,1},{1,1,1}};
    zero4();glEnable(GL_SAMPLE_MASK);
    for(int i=0;i<4;i++){
        GL(SAMPLEMASKI)("glSampleMaski")(0,1u<<i);GL(UNIFORM4F)("glUniform4f")(tint,rgb[i][0],rgb[i][1],rgb[i][2],1);
        glDrawArrays(GL_TRIANGLES,0,3);ok("write sample");
    }
    glDisable(GL_SAMPLE_MASK);bind(GL_DRAW_FRAMEBUFFER,0);zero4();
    GL(BLITFRAMEBUFFER)("glBlitFramebuffer")(0,0,96,96,0,0,96,96,GL_COLOR_BUFFER_BIT,GL_NEAREST);
    bind(GL_FRAMEBUFFER,0);drop(p);pixel(48,48,128,128,128);puts("resolve_rgbw=PASS");
    string src="#version 150\nuniform sampler2DMS";
    src+=(array?"Array":"");src+=" img;uniform int which;out vec4 col;void main(){";
    src+=array?"ivec3 dims=textureSize(img);":"ivec2 dims=textureSize(img);";
    src+="col=texelFetch(img,dims/2,which);}";
    p=program(v4,src);I which=loc(p,"which");require(which>=0,"which");
    for(int i=0;i<4;i++){
        GL(UNIFORM1I)("glUniform1i")(which,i);zero4();glDrawArrays(GL_TRIANGLES,0,3);ok("fetch sample");
        pixel(48,48,rgb[i][0]*255,rgb[i][1]*255,rgb[i][2]*255);
    }
    drop(p);
    bind(GL_FRAMEBUFFER,fb);
    p=program(v4,"#version 150\nout vec4 col;void main(){col=vec4(fract(gl_FragCoord.xy),0.0,1.0);}");
    zero4();glDrawArrays(GL_TRIANGLES,0,3);ok("center write");bind(GL_FRAMEBUFFER,0);drop(p);
    p=program(v4,src);which=loc(p,"which");
    for(I i=0;i<4;i++){GL(UNIFORM1I)("glUniform1i")(which,i);zero4();glDrawArrays(GL_TRIANGLES,0,3);pixel(45,45,128,128,0);}
    drop(p);puts("fragment_center_xy=PASS");
    glDeleteTextures(1,&t);GL(DELETEFRAMEBUFFERS)("glDeleteFramebuffers")(1,&fb);ok("release");
    puts(array?"fetch_array=PASS":"fetch_2d=PASS");
}
int main(){
    SetErrorMode(3);setbuf(stdout,nullptr);Window w;require(wglMakeCurrent(w.dc,w.rc),"context");
    dx=true;require(addr("gl32LabD3DInfoV2")!=nullptr,"D3D");evidence.open("checks4.csv");evidence<<"command,scenario\n";
    fixed4();setup();translate4();mixed4();if(addr("glSampleMaski")){samples4(false);samples4(true);}
    glFinish();ok("finish");puts("probe4=PASS");return 0;
}
