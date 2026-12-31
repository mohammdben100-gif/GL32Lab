#pragma once
static void legacyColor(const char* n){
    F v[4]{};glGetFloatv(GL_CURRENT_COLOR,v);ok(n);
    for(F a:v)require(fabs(a-1.f)<1e-6,n);
    pass(n,"legacy current color normalized maxima");
}
static void legacyPixel(const char* n){
    BYTE v[4]{};glReadPixels(48,48,1,1,GL_RGBA,GL_UNSIGNED_BYTE,v);ok(n);
    require(v[0]==255&&v[1]==255&&v[2]==255,n);pass(n,"legacy primitive center pixel");
}
static void legacyCheck(){
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(-1,1,-1,1,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    glPushMatrix();glTranslatef(.5f,0,0);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
    glBegin(GL_TRIANGLES);glColor4ub(21,132,212,255);
    glVertex2f(-.4f,-.5f);glVertex2f(.4f,-.5f);glVertex2f(0,.5f);glEnd();glPopMatrix();ok("fixed pipeline");
    pixel(72,48,21,132,212);pixel(24,48,0,0,0);
    for(auto n:{"glMatrixMode","glLoadIdentity","glOrtho","glPushMatrix","glTranslatef","glBegin","glColor4ub","glVertex2f","glEnd","glPopMatrix"})pass(n,"translated legacy triangle");
    glColor4f(1,1,1,1);
#include "legacytests.inc"
    glPushMatrix();glLoadIdentity();glScalef(2,3,1);glRotatef(90,0,0,1);glTranslatef(1,0,0);
    F matrix[16]{};glGetFloatv(GL_MODELVIEW_MATRIX,matrix);require(fabs(matrix[13]-3)<.0001,"matrix composition");
    glPopMatrix();glPopMatrix();require(glGetError()==GL_STACK_UNDERFLOW,"stack underflow");
    pass("glScalef","matrix composition");pass("glRotatef","matrix composition");puts("legacy=PASS");
}
static void textureCheck(){
    auto active=GL(ACTIVETEXTURE)("glActiveTexture");active(GL_TEXTURE1);
    U id=0;glGenTextures(1,&id);require(!glIsTexture(id),"texture reserved");glBindTexture(GL_TEXTURE_2D,id);require(glIsTexture(id),"texture bound");
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);glPixelStoref(GL_PACK_ALIGNMENT,1);
    I nearest=GL_NEAREST;F clamp=GL_CLAMP_TO_EDGE;
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,nearest);glTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,&nearest);
    glTexParameterfv(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,&clamp);glTexParameterf(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,clamp);
    I mag=0;F wrap=0;glGetTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,&mag);glGetTexParameterfv(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,&wrap);
    require(mag==nearest&&wrap==clamp,"sample parameters");
    BYTE data[]={200,30,10,255,60,70,80,255,0,0,0,255,1,1,1,255};
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,data);
    data[8]=20;data[9]=110;data[10]=240;glTexSubImage2D(GL_TEXTURE_2D,0,0,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,data+8);
    BYTE ret[16]{};glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,ret);ok("texture readback");
    require(!memcmp(data,ret,16),"row orientation");
    F width=0;glGetTexLevelParameterfv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&width);require(width==2,"texture width");
    active(GL_TEXTURE0);
    string vs=vsPrefix()+"void main(){bridge=vec4(pos*0.5+0.5,0.0,1.0);gl_Position=vec4(pos,0.0,1.0);}";
    string fs=driver?"#version 120\nvarying vec4 bridge;uniform sampler2D atlas;void main(){gl_FragColor=texture2D(atlas,bridge.xy);}":
    "#version 150\nin vec4 bridge;out vec4 finalCol;uniform sampler2D atlas;void main(){finalCol=texture(atlas,bridge.xy);}";
    U p=program(vs,fs);I slot=GL(GETUNIFORMLOCATION)("glGetUniformLocation")(p,"atlas");require(slot>=0,"sampler");
    GL(UNIFORM1I)("glUniform1i")(slot,1);I actual=0;GL(GETUNIFORMIV)("glGetUniformiv")(p,slot,&actual);require(actual==1,"sampler binding");
    glClear(GL_COLOR_BUFFER_BIT);glDrawArrays(GL_TRIANGLES,0,3);ok("sample");pixel(20,20,200,30,10);pixel(20,75,20,110,240);pixel(75,20,60,70,80);
    std::vector<BYTE> frame(96*96*4);glReadPixels(0,0,96,96,GL_RGBA,GL_UNSIGNED_BYTE,frame.data());
    std::ofstream("texture.rgba",std::ios::binary).write((const char*)frame.data(),frame.size());
    drop(p);glDeleteTextures(1,&id);require(!glIsTexture(id),"deleted texture");
    glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);
    glCopyTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,20,20,2,2,0);
    glCopyTexSubImage2D(GL_TEXTURE_2D,0,1,0,20,75,1,1);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,ret);
    require(ret[0]==200&&ret[4]==20&&ret[6]==240,"copy frame to texture");
    glDeleteTextures(1,&id);glPixelStorei(GL_UNPACK_ALIGNMENT,4);glPixelStorei(GL_PACK_ALIGNMENT,4);ok("texture copy");
    for(auto n:{"glCopyTexImage2D","glCopyTexSubImage2D","glActiveTexture","glGetTexImage","glIsTexture","glGenTextures","glBindTexture","glDeleteTextures","glUniform1i","glGetUniformiv","glPixelStorei","glPixelStoref","glTexParameteri","glTexParameteriv","glTexParameterf","glTexParameterfv","glGetTexParameteriv","glGetTexParameterfv","glTexSubImage2D","glTexImage2D","glGetTexLevelParameterfv"})pass(n,"2x2 RGBA8 nearest + subimage + GPU copy");
    puts("texture=PASS");
}
static void pipelineCheck(){
    U p=program(vsPrefix()+"void main(){gl_Position=vec4(pos,0.0,1.0);bridge=vec4(1.0,0.0,0.0,0.5);}",fsPass());
    glClearColor(0,0,1,1);glClearDepth(1);glClearStencil(0);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
    glDepthRange(.1,.9);glDepthFunc(GL_LESS);glDepthMask(1);glEnable(GL_DEPTH_TEST);glFrontFace(GL_CCW);glCullFace(GL_BACK);glEnable(GL_CULL_FACE);
    glStencilMask(255);glStencilFunc(GL_ALWAYS,3,255);glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE);glEnable(GL_STENCIL_TEST);
    glScissor(0,0,48,96);glEnable(GL_SCISSOR_TEST);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    GL(BLENDEQUATION)("glBlendEquation")(GL_FUNC_ADD);
    require(glIsEnabled(GL_BLEND),"blend enabled");
    GLboolean depth=0;glGetBooleanv(GL_DEPTH_WRITEMASK,&depth);require(depth,"depth enabled");
    GLdouble z[2];glGetDoublev(GL_DEPTH_RANGE,z);require(fabs(z[0]-.1)<1e-6&&fabs(z[1]-.9)<1e-6,"depth range");
    F box[4];glGetFloatv(GL_SCISSOR_BOX,box);require(box[2]==48&&box[3]==96,"scissor state");
    U q;GL(GENQUERIES)("glGenQueries")(1,&q);GL(BEGINQUERY)("glBeginQuery")(GL_SAMPLES_PASSED,q);
    I current=0;GL(GETQUERYIV)("glGetQueryiv")(GL_SAMPLES_PASSED,GL_CURRENT_QUERY,&current);require(U(current)==q,"active query");
    glDrawArrays(GL_TRIANGLES,0,3);GL(ENDQUERY)("glEndQuery")(GL_SAMPLES_PASSED);ok("depth stencil");
    require(GL(ISQUERY)("glIsQuery")(q),"query lifecycle");
    U seen=0;GL(GETQUERYOBJECTUIV)("glGetQueryObjectuiv")(q,GL_QUERY_RESULT,&seen);
    I ready=0;GL(GETQUERYOBJECTIV)("glGetQueryObjectiv")(q,GL_QUERY_RESULT_AVAILABLE,&ready);
    printf("samples=%u ready=%d\n",seen,ready);require(seen==48*96&&ready,"visible samples");
    GL(DELETEQUERIES)("glDeleteQueries")(1,&q);require(!GL(ISQUERY)("glIsQuery")(q),"query released");
    pixel(20,40,128,0,128);pixel(75,42,0,0,255);
    glDisable(GL_SCISSOR_TEST);glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);
    GL(STENCILFUNCSEPARATE)("glStencilFuncSeparate")(GL_FRONT_AND_BACK,GL_EQUAL,3,255);
    GL(STENCILOPSEPARATE)("glStencilOpSeparate")(GL_FRONT_AND_BACK,GL_KEEP,GL_KEEP,GL_KEEP);
    GL(STENCILMASKSEPARATE)("glStencilMaskSeparate")(GL_FRONT_AND_BACK,255);
    glDrawArrays(GL_TRIANGLES,0,3);pixel(20,40,255,0,0);pixel(75,42,0,0,255);
    glDisable(GL_CULL_FACE);glDisable(GL_STENCIL_TEST);glDepthRange(0,1);drop(p);
    for(auto n:{"glClearDepth","glClearStencil","glDepthRange","glDepthFunc","glDepthMask","glEnable","glDisable","glFrontFace","glCullFace","glStencilMask","glStencilFunc","glStencilOp","glScissor","glBlendFunc","glBlendEquation","glIsEnabled","glGetBooleanv","glGetDoublev","glGetFloatv","glGenQueries","glBeginQuery","glGetQueryiv","glEndQuery","glIsQuery","glGetQueryObjectuiv","glGetQueryObjectiv","glDeleteQueries","glStencilFuncSeparate","glStencilOpSeparate","glStencilMaskSeparate"})pass(n,"depth + stencil + blend + 4608 visible samples");
    glScissor(0,0,-1,5);require(glGetError()==GL_INVALID_VALUE,"negative scissor");
    ok("pipeline");puts("pipeline=PASS");
}
static void complexCheck(){
    const char* vs=R"(#version 150 core
#define SCALE 0.25
in vec2 pos;
out vec2 uv;
out vec3 shade;
uniform vec3 base;
uniform mat4 world;
uniform mat4 viewTransform;
vec3 lighten(vec3 v) {return v + vec3(SCALE,SCALE,SCALE);}
void main(){
   uv=pos*0.5+0.5;
   shade=lighten(base);
   gl_Position=viewTransform * world * vec4(pos,0.0,1.0);
})";
    const char* fs=R"(#version 150
in vec3 shade;
in vec2 uv;
out vec4 color;
uniform float fade;
void main(){
   if (uv.x > 0.5) discard;
   gl_FragDepth = 0.75;
   color=vec4(shade.r*fade,shade.g,gl_FragCoord.y/96.0,1.0);
})";
    U p=program(vs,fs);F m[]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    auto loc=[&](const char* n){return GL(GETUNIFORMLOCATION)("glGetUniformLocation")(p,n);};
    for(auto n:{"world","viewTransform"})GL(UNIFORMMATRIX4FV)("glUniformMatrix4fv")(loc(n),1,0,m);
    GL(UNIFORM3F)("glUniform3f")(loc("base"),.75,.25,0);GL(UNIFORM1F)("glUniform1f")(loc("fade"),.25);
    GL(UNIFORM2F)("glUniform2f")(loc("base"),1,1);require(glGetError()==GL_INVALID_OPERATION,"incorrect uniform type");
    glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);glDrawArrays(GL_TRIANGLES,0,3);ok("complex shader");
    pixel(15,23,64,128,62);pixel(75,23,0,0,0);
    auto info=proc<DXInfo>("gl32LabD3DInfoV2");DXStats a,b;require(info(&a),"start stats");
    for(int k=0;k<32;k++)glDrawArrays(GL_TRIANGLES,0,3);require(info(&b),"end stats");
    require(b.draws-a.draws==32&&b.uploads==a.uploads&&b.compiled==a.compiled&&b.binds==a.binds&&b.reads==a.reads,"steady draws");
    drop(p);p=program(vs,fs);DXStats reuse;require(info(&reuse)&&reuse.compiled==b.compiled,"compiler cache");drop(p);
    pass("glUniform1f","complex GLSL 150 shader");pass("glUniform3f","complex GLSL 150 shader");pass("glUniform2f","invalid size rejected only");
    puts("complex_GLSL=PASS cache=PASS warm_draws=32 recompiles=0 uploads=0 reads=0 binds=0");
}
static void primitiveCheck(){
    glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
    glLineWidth(8);glColor4f(0,1,0,1);glBegin(GL_LINES);glVertex2f(-.75f,0);glVertex2f(.75f,0);glEnd();
    ok("expanded line");pixel(48,50,0,255,0);pixel(48,56,0,0,0);
    glLineWidth(0);require(glGetError()==GL_INVALID_VALUE,"width bound");glLineWidth(1);
    pass("glLineWidth","GPU expanded 8px line + outside + error");
    U p=program("#version 150\nin vec2 pos;void main(){gl_Position=vec4(pos,0.0,1.0);}",
        "#version 150\nout vec4 result;void main(){result=vec4(gl_PointCoord.x,gl_PointCoord.y,0.0,1.0);}");
    GL(DISABLEVERTEXATTRIBARRAY)("glDisableVertexAttribArray")(0);
    GL(VERTEXATTRIB2F)("glVertexAttrib2f")(0,0,0);
    glPointSize(16);
    auto draw=[&](bool upper){
        glClear(GL_COLOR_BUFFER_BIT);glDrawArrays(GL_POINTS,0,1);
        if(glGetError()){char log[2048]{};GL(GETPROGRAMINFOLOG)("glGetProgramInfoLog")(p,sizeof log,nullptr,log);puts(log);require(false,"point GS");}
        pixel(44,44,72,upper?183:72,0);pixel(38,38,0,0,0);
    };
    I lower=GL_LOWER_LEFT;F upper=GL_UPPER_LEFT;
    GL(POINTPARAMETERF)("glPointParameterf")(GL_POINT_SPRITE_COORD_ORIGIN,F(lower));draw(false);
    GL(POINTPARAMETERFV)("glPointParameterfv")(GL_POINT_SPRITE_COORD_ORIGIN,&upper);draw(true);
    GL(POINTPARAMETERIV)("glPointParameteriv")(GL_POINT_SPRITE_COORD_ORIGIN,&lower);draw(false);
    GL(POINTPARAMETERI)("glPointParameteri")(GL_POINT_SPRITE_COORD_ORIGIN,I(upper));draw(true);
    GL(ENABLEVERTEXATTRIBARRAY)("glEnableVertexAttribArray")(0);glPointSize(1);drop(p);
    for(auto n:{"glPointSize","glPointParameterf","glPointParameterfv","glPointParameteri","glPointParameteriv","glDisableVertexAttribArray"})pass(n,"GPU point 16px with both coordinate origins");
    p=program(vsPrefix()+"void main(){gl_Position=vec4(pos,0.0,1.0);bridge=vec4(1.0,0.0,1.0,1.0);}",fsPass());
    glClearColor(1,1,0,1);glClear(GL_COLOR_BUFFER_BIT);
    glLogicOp(GL_XOR);glEnable(GL_COLOR_LOGIC_OP);glDrawArrays(GL_TRIANGLES,0,3);ok("logic operation");
    pixel(20,30,0,255,255);glDrawArrays(GL_TRIANGLES,0,3);pixel(20,30,255,255,0);
    glDisable(GL_COLOR_LOGIC_OP);drop(p);pass("glLogicOp","two XOR passes over RGBA8");puts("primitives=PASS");
}
