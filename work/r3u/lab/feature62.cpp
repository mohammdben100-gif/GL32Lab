#define GL32_APP_TEST
#include "probe5.cpp"
#include <memory>
#include "probe_samples5.hpp"
static void profileTest(Window& w){
    using Creator=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
    auto create=proc<Creator>("wglCreateContextAttribsARB");
    using Extensions=const char*(WINAPI*)(HDC);
    auto ext=(Extensions)wglGetProcAddress("wglGetExtensionsStringARB");
    const char* list=ext?ext(w.dc):nullptr;
    printf("native_profile_extension=%d\n",int(list&&strstr(list,"WGL_ARB_create_context_profile")));
    for(int profile:{1,2,3}){
        int a[]={0x2091,3,0x2092,2,0x9126,profile,0};
        SetLastError(0);auto rc=create(w.dc,nullptr,a);DWORD e=GetLastError();
        printf("request=3.2 mask=%d made=%d last=0x%lx\n",profile,rc!=nullptr,e);
        require(!rc&&e==DWORD(profile==3?0x2096:0x2095),"profile refused");
        require(wglGetCurrentContext()==w.rc&&wglGetCurrentDC()==w.dc,"caller state");
    }
    if(dx)return;
    int av[]={0x2091,2,0x2092,1,0};
    require(wglMakeCurrent(nullptr,nullptr),"detach bootstrap");
    auto legacy=create(w.dc,w.rc,av);
    require(legacy&&!wglGetCurrentContext()&&!wglGetCurrentDC(),"cached creator after bootstrap detach");
    require(wglMakeCurrent(w.dc,legacy),"activate legacy");
    auto version=(const char*)glGetString(GL_VERSION);
    require(version&&strncmp(version,"2.1",3)==0,"hardware version");
    glClearColor(.25f,.5f,.75f,1);glClear(GL_COLOR_BUFFER_BIT);pixel(5,5,64,128,191);
    require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(legacy),"restore bootstrap");
    require(wglMakeCurrent(nullptr,nullptr),"detach 2");
    for(int profile:{1,2}){
        int a[]={0x2091,3,0x2092,2,0x9126,profile,0};
        require(!create(w.dc,nullptr,a)&&GetLastError()==0x2095&&!wglGetCurrentContext(),"no silent downgrade");
    }
    require(wglMakeCurrent(w.dc,w.rc),"restore 2");
}
static void project(){
    U tex;glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
    GLubyte data[]={255,0,0,255,0,255,0,255,0,0,255,255,255,255,0,255};
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,data);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);ok("texture");
    auto p=program(v4,R"(#version 150
uniform sampler2D atlas;
out vec4 color;
void main(){
    vec4 a=textureProj(atlas,vec3(1.5,0.5,2.0));
    vec4 b=textureProj(atlas,vec4(0.5,1.5,1.0,2.0));
    vec4 c=textureGrad(atlas,vec2(0.25,0.25),vec2(0.1,0.0),vec2(0.0,0.1));
    color=vec4(a.g,b.b,c.r,1.0);
})");
    FN(UNIFORM1I,Uniform1i)(location5(p,"atlas"),0);zero4();draw5();pixel(27,8,255,255,255);drop(p);glDeleteTextures(1,&tex);
}
static void interpolation(){
    auto p=program(R"(#version 150
in vec2 pos;
noperspective out float weight;
out float smoothWeight;
void main(){
    float w=pos.x>0.0?4.0:1.0;
    weight=pos.x>0.0?1.0:0.0;
    smoothWeight=weight;
    gl_Position=vec4(pos*w,0.0,w);
})",R"(#version 150
noperspective in float weight;
in float smoothWeight;
out vec4 result;
void main(){result=vec4(weight,smoothWeight,gl_FragCoord.w,1.0);})");
    for(int n:{0,2,4,8}){
        if(n&&!addr("glSampleMaski"))continue;
        std::unique_ptr<Target5> target;if(n)target=std::make_unique<Target5>(n);
        zero4();draw5();if(n)target->show();
        for(int x:{1,31,63,91}){
            double t=(x+.5)/192.0,w=1-.75*t;pixel(x,25,int(round(255*t)),int(round(255*t*.25/w)),int(round(255*w)));
        }
    }
    drop(p);
}
static void precision(){
    auto p=program(v4,R"(#version 150
precision highp float;
out highp vec4 result;
void main(){
    mediump vec3 a=vec3(-1.25,2.75,-3.75);
    result=vec4(abs(trunc(a))*0.25,1.0);
})");zero4();draw5();pixel(15,24,64,128,191);drop(p);
}
static void deriv(){
    auto p=program("#version 150\nin vec2 pos;out vec2 uv;void main(){uv=(pos+vec2(1.0))*48.0;gl_Position=vec4(pos,0.,1.);}",
       "#version 150\nin vec2 uv;out vec4 col;void main(){col=vec4(dFdx(uv.x)*0.25,dFdy(gl_FragCoord.y)*0.5,fwidth(uv.x+uv.y)*0.375,1.0);}");
    for(int n:{0,1,2,4,8}){
        if(n&&!addr("glSampleMaski"))continue;
        printf("samples=%d\n",n);
        std::unique_ptr<Target5> target;if(n)target=std::make_unique<Target5>(n);
        zero4();draw5();if(n)target->show();
        pixel(33,22,64,128,191);pixel(48,51,64,128,191);
    }
    drop(p);
}
static void blits(bool expansion){
    auto fb=FN(BINDFRAMEBUFFER,BindFramebuffer);auto blit=FN(BLITFRAMEBUFFER,BlitFramebuffer);
    for(int n:{1,2,4,8}){
        printf("samples=%d\n",n);
        Target5 t(n);zero4();
        auto source=program(v4,"#version 150\nout vec4 col;void main(){col=gl_FragCoord.x<48.0?vec4(1.,0.,0.,1.):vec4(0.,1.,0.,1.);}");
        if(expansion){
            fb(GL_FRAMEBUFFER,0);draw5();fb(GL_DRAW_FRAMEBUFFER,t.f);
            blit(0,0,96,96,0,0,96,96,GL_COLOR_BUFFER_BIT,GL_NEAREST);ok("replicate single to multisample");
            t.bind();glEnable(GL_SAMPLE_MASK);FN(SAMPLEMASKI,SampleMaski)(0,1);
            glClearColor(0,0,0,1);
            auto p=program(v4,"#version 150\nout vec4 blue;void main(){blue=vec4(0.,0.,1.,1.);}");
            draw5();glDisable(GL_SAMPLE_MASK);drop(p);t.show();
            int a=int(round(255./n));pixel(12,30,255-a,0,a);pixel(65,30,0,255-a,a);
        }else{
            draw5();fb(GL_FRAMEBUFFER,0);zero4();fb(GL_READ_FRAMEBUFFER,t.f);
            glScissor(17,23,51,24);glEnable(GL_SCISSOR_TEST);
            blit(0,0,96,96,0,0,96,96,GL_COLOR_BUFFER_BIT,GL_LINEAR);ok("scissored resolve");
            glDisable(GL_SCISSOR_TEST);fb(GL_FRAMEBUFFER,0);
            pixel(16,25,0,0,0);pixel(17,23,255,0,0);pixel(67,46,0,255,0);pixel(68,46,0,0,0);pixel(28,47,0,0,0);
            fb(GL_READ_FRAMEBUFFER,t.f);
            blit(0,0,96,96,0,0,95,96,GL_COLOR_BUFFER_BIT,GL_NEAREST);
            require(glGetError()==GL_INVALID_OPERATION,"reject unequal dimensions");
            blit(0,0,96,96,0,0,96,96,GL_COLOR_BUFFER_BIT,GL_REPEAT);
            require(glGetError()==GL_INVALID_ENUM,"bad filter");fb(GL_FRAMEBUFFER,0);
        }
        FN(USEPROGRAM,UseProgram)(source);drop(source);ok("release");
    }
}
#include "probe_extra62.hpp"
static void internalProfiles(Window& boot){
    require(dx,"D3D test environment");
    Window core,compat;
    using Limit=BOOL(WINAPI*)(HGLRC,UINT);
    auto limit=proc<Limit>("gl32LabConstrainForTestV1");
    require(!limit(core.rc,3)&&GetLastError()==0x2096,"mask validation");
    require(!limit(boot.rc,1)&&GetLastError()==ERROR_BUSY,"no hot switching");
    require(limit(core.rc,1)&&limit(compat.rc,2),"internal constraints");
    require(!limit(core.rc,2)&&GetLastError()==ERROR_BUSY,"immutable");
    require(wglGetCurrentContext()==boot.rc,"bootstrap unchanged");
    using Begin=void(APIENTRY*)(GLenum);auto begin=proc<Begin>("glBegin");
    const char* bad="#version 150 compatibility\nvoid main(){gl_FragColor=vec4(0.0,1.0,0.0,1.0);}";
    for(Window *target:{&core,&compat}){
        bool first=target==&core;
        require(wglMakeCurrent(target->dc,target->rc),"activate");
        auto version=(const char*)glGetString(GL_VERSION);
        require(version&&!strncmp(version,"0.6 ",4),"truthful version");
        static_assert(sizeof(inventory)/sizeof(inventory[0])==666);
        int present=0,blocked=0,legacy=0,index=0;
        for(const auto& item:inventory){
            const bool visible=addr(item.n)!=nullptr;
            present+=visible;
            if(index++>=316){
                require(visible!=first,item.n);
                if(visible)++legacy;else ++blocked;
            }
        }
        require((first?blocked:legacy)==350,"compatibility lookup partition");
        printf("legacy_visible=%d legacy_blocked=%d\n",legacy,blocked);
        printf("internal=%s version=%s lookups=%d\n",first?"core":"compatibility",version,present);
        require((addr("glBegin")==nullptr)==first,"legacy lookup");
        if(first){
            glBegin(GL_TRIANGLES);require(glGetError()==GL_INVALID_OPERATION,"static legacy entry");
            begin(GL_TRIANGLES);require(glGetError()==GL_INVALID_OPERATION,"cached compatibility entry");
            FN(ENABLEVERTEXATTRIBARRAY,EnableVertexAttribArray)(0);
            require(glGetError()==GL_INVALID_OPERATION,"Core requires VAO");
            U id=FN(CREATESHADER,CreateShader)(GL_FRAGMENT_SHADER);
            FN(SHADERSOURCE,ShaderSource)(id,1,&bad,nullptr);
            FN(COMPILESHADER,CompileShader)(id);I done=-1;
            FN(GETSHADERIV,GetShaderiv)(id,GL_COMPILE_STATUS,&done);
            require(done==0,"explicit compatibility shader rejected");
            FN(DELETESHADER,DeleteShader)(id);
        }else{
            glViewport(0,0,96,96);zero4();
            begin(GL_TRIANGLES);glColor3f(0,0,1);glVertex2f(-1,-1);glVertex2f(3,-1);glVertex2f(-1,3);glEnd();
            ok("fixed pipeline");pixel(29,39,0,0,255);
        }
        U vao=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
        setup();
        U p=program(v4,first?"#version 150 core\nout vec4 color;void main(){color=vec4(1.0,0.0,0.0,1.0);}":bad);
        zero4();draw5();pixel(29,39,first?255:0,first?0:255,0);drop(p);
        FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);ok("VAO delete");
        profileTest(*target);
    }
    require(wglMakeCurrent(core.dc,core.rc),"return to core");pixel(29,39,255,0,0);
    require(wglMakeCurrent(compat.dc,compat.rc),"return to compatibility");pixel(29,39,0,255,0);
    require(wglMakeCurrent(boot.dc,boot.rc),"bootstrap restore");
}
int main(int argc,char**argv){
    require(argc==2,"one case required");SetErrorMode(3);setbuf(stdout,nullptr);Window w;
    require(wglMakeCurrent(w.dc,w.rc),"context");dx=addr("gl32LabD3DInfoV2")!=nullptr;
    string m=argv[1];printf("mode=%s version=%s\n",argv[1],glGetString(GL_VERSION));
    if(m=="profile")profileTest(w);
    else if(m=="internal")internalProfiles(w);
    else{
        require(dx,"Direct3D expected");setup();
        if(m=="mip")mip62();else if(m=="weight")fragW();else if(m=="outputs")outputs62(addr("glSampleMaski")!=nullptr);
        else if(m=="precision")precision();else if(m=="project")project();else if(m=="interpolation")interpolation();
        else if(m=="derivatives")deriv();else if(m=="scissor")blits(false);else if(m=="expand")blits(true);else return 3;
    }
    glFinish();ok("end");printf("%s=PASS\n",argv[1]);return 0;
}
