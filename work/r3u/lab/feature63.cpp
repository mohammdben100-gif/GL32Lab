#define GL32_APP_TEST
#include "probe5.cpp"
static U fbo63(){
    U f=0;FN(GENFRAMEBUFFERS,GenFramebuffers)(1,&f);
    FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,f);return f;
}
static void check63(){
    ok("attachment");require(FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"FBO complete");
}
static void unbind63(){FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,0);}
static void verifyMasks(){
    auto mask=FN(SAMPLEMASKI,SampleMaski);
    auto get=FN(GETBOOLEANI_V,GetBooleani_v);
    for(U bits:{0u,1u,256u,0x80000000u,~0u}){
        mask(0,bits);GLboolean yes=2;get(GL_SAMPLE_MASK_VALUE,0,&yes);ok("boolean mask");
        I actual=0;FN(GETINTEGERI_V,GetIntegeri_v)(GL_SAMPLE_MASK_VALUE,0,&actual);
        printf("bits=%08x bool=%d int=%08x\n",bits,yes,U(actual));require(yes==(bits!=0)&&U(actual)==bits,"mask round trip");
    }
    GLboolean v=2;get(GL_SAMPLE_MASK_VALUE,1,&v);require(glGetError()==GL_INVALID_VALUE&&v==2,"boolean bounds");
    mask(1,5);require(glGetError()==GL_INVALID_VALUE,"mask bounds");
}
static void storage63(){
    U f=fbo63(),r=0;FN(GENRENDERBUFFERS,GenRenderbuffers)(1,&r);FN(BINDRENDERBUFFER,BindRenderbuffer)(GL_RENDERBUFFER,r);
    auto allocate=FN(RENDERBUFFERSTORAGEMULTISAMPLE,RenderbufferStorageMultisample);
    auto attach=FN(FRAMEBUFFERRENDERBUFFER,FramebufferRenderbuffer);
    for(int n:{3,5,7,2,1,0,4}){
        allocate(GL_RENDERBUFFER,n,GL_RGBA8,96,96);ok("allocate");
        if(n==3)attach(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,r);
        check63();int k=n==3?4:n>4?8:n;
        I actual=-1;FN(GETRENDERBUFFERPARAMETERIV,GetRenderbufferParameteriv)(GL_RENDERBUFFER,GL_RENDERBUFFER_SAMPLES,&actual);
        printf("requested=%d actual=%d\n",n,actual);require(actual==k,"rounded samples");
        glGetIntegerv(GL_SAMPLES,&actual);require(actual==k,"live attachment samples");
        auto xy=FN(GETMULTISAMPLEFV,GetMultisamplefv);
        for(int j=0;j<k;j++){
            F a[2]={};xy(GL_SAMPLE_POSITION,j,a);int x=k==8?4:k>=2?2:1;
            require(a[0]==((j%x)+.5f)/x&&a[1]==((j/x)+.5f)/(k/x),"sample positions");
        }
        F guard[2]={-1,-1};xy(GL_SAMPLE_POSITION,k,guard);
        require(glGetError()==GL_INVALID_VALUE&&guard[0]==-1&&guard[1]==-1,"position bounds");
        xy(GL_RGBA,0,guard);require(glGetError()==GL_INVALID_ENUM,"position name");
        glClearColor(.25f,.75f,.5f,1);glClear(GL_COLOR_BUFFER_BIT);
        FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_DRAW_FRAMEBUFFER,0);
        FN(BLITFRAMEBUFFER,BlitFramebuffer)(0,0,96,96,0,0,96,96,GL_COLOR_BUFFER_BIT,GL_NEAREST);
        unbind63();ok("resolve renderbuffer");pixel(16,22,64,191,128);
        FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,f);
    }
    allocate(GL_RENDERBUFFER,-1,GL_RGBA8,96,96);require(glGetError()==GL_INVALID_VALUE,"negative samples");check63();
    unbind63();FN(DELETERENDERBUFFERS,DeleteRenderbuffers)(1,&r);FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&f);
}
static void typed63(bool array,bool sign){
    U f=fbo63(),t=0;glGenTextures(1,&t);
    E target=array?GL_TEXTURE_2D_MULTISAMPLE_ARRAY:GL_TEXTURE_2D_MULTISAMPLE;
    E format=sign?GL_RGBA8I:GL_RGBA8UI;
    glBindTexture(target,t);
    if(array){
        FN(TEXIMAGE3DMULTISAMPLE,TexImage3DMultisample)(target,4,format,96,96,3,1);
        ok("integer multisample array allocation");
        FN(FRAMEBUFFERTEXTURELAYER,FramebufferTextureLayer)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,t,0,2);
    }else{
        FN(TEXIMAGE2DMULTISAMPLE,TexImage2DMultisample)(target,4,format,96,96,1);
        ok("integer multisample allocation");
        FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,target,t,0);
    }
    check63();I v=-1;glGetTexLevelParameteriv(target,0,GL_TEXTURE_INTERNAL_FORMAT,&v);require(v==I(format),"typed format");
    I a[]={-4,11,42,0};U b[]={4,11,42,0};
    if(sign)FN(CLEARBUFFERIV,ClearBufferiv)(GL_COLOR,0,a);else FN(CLEARBUFFERUIV,ClearBufferuiv)(GL_COLOR,0,b);
    ok("integer clear");
    auto p=program(v4,sign?"#version 150 core\nout ivec4 value;void main(){value=ivec4(-78,97,65,1);}":
        "#version 150 core\nout uvec4 value;void main(){value=uvec4(78u,97u,65u,1u);}");
    glEnable(GL_SAMPLE_MASK);FN(SAMPLEMASKI,SampleMaski)(0,5);draw5();glDisable(GL_SAMPLE_MASK);drop(p);unbind63();
    string tag=sign?"i":"u";
    string fetch="#version 150\nuniform "+tag+"sampler2DMS"+(array?"Array":"")+" src;uniform int pick;out vec4 color;void main(){";
    fetch+=string(array?"ivec3":"ivec2")+" dims=textureSize(src);"+tag+"vec4 val=texelFetch(src,"+(array?"ivec3(dims.xy/2,2)":"dims/2")+",pick);";
    fetch+="color=vec4(abs(vec3(val.xyz))/255.0,1.0);}";
    p=program(v4,fetch);
    FN(UNIFORM1I,Uniform1i)(location5(p,"src"),0);
    for(int j=0;j<4;j++){
        FN(UNIFORM1I,Uniform1i)(location5(p,"pick"),j);zero4();draw5();bool odd=j&1;
        pixel(36,40,odd?4:78,odd?11:97,odd?42:65);
    }
    drop(p);
    U dest=0;glGenTextures(1,&dest);glBindTexture(GL_TEXTURE_2D,dest);
    glTexImage2D(GL_TEXTURE_2D,0,format,96,96,0,GL_RGBA_INTEGER,sign?GL_BYTE:GL_UNSIGNED_BYTE,nullptr);
    U other=fbo63();FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,dest,0);check63();
    FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_READ_FRAMEBUFFER,f);
    FN(BLITFRAMEBUFFER,BlitFramebuffer)(0,0,96,96,0,0,96,96,GL_COLOR_BUFFER_BIT,GL_NEAREST);
    FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_READ_FRAMEBUFFER,other);ok("integer resolve");
    GLubyte bytes[4]={};glReadPixels(36,40,1,1,GL_RGBA_INTEGER,sign?GL_BYTE:GL_UNSIGNED_BYTE,bytes);ok("read integer");
    int x=sign?int(GLbyte(bytes[0])):int(bytes[0]);
    printf("integer=%d %u %u\n",x,bytes[1],bytes[2]);require(x==(sign?-78:78)&&bytes[1]==97&&bytes[2]==65,"first sample resolve");
    unbind63();glDeleteTextures(1,&t);glDeleteTextures(1,&dest);
    FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&other);FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&f);
}
static void resize63(bool array){
    E target=array?GL_TEXTURE_2D_MULTISAMPLE_ARRAY:GL_TEXTURE_2D_MULTISAMPLE;
    U t=0;glGenTextures(1,&t);glBindTexture(target,t);
    U f[2]={fbo63(),fbo63()};
    for(int n:{4,8,2}){
        if(array)FN(TEXIMAGE3DMULTISAMPLE,TexImage3DMultisample)(target,n,GL_RGBA8,96,96,2,1);
        else FN(TEXIMAGE2DMULTISAMPLE,TexImage2DMultisample)(target,n,GL_RGBA8,96,96,1);
        ok("replace attached image");
        for(int i=0;i<2;i++){
            FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,f[i]);
            if(n==4){
                if(array)FN(FRAMEBUFFERTEXTURELAYER,FramebufferTextureLayer)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,t,0,i);
                else FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,target,t,0);
            }
            check63();I got=0;glGetIntegerv(GL_SAMPLES,&got);require(got==n,"redefined FBO samples");
            glClearColor(i,1-i,.5f,1);glClear(GL_COLOR_BUFFER_BIT);
            FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_DRAW_FRAMEBUFFER,0);
            FN(BLITFRAMEBUFFER,BlitFramebuffer)(0,0,96,96,0,0,96,96,GL_COLOR_BUFFER_BIT,GL_NEAREST);
            unbind63();pixel(36,33,i*255,(1-i)*255,128);
        }
    }
    glDeleteTextures(1,&t);FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(2,f);
}
static void shader63(string test){
    if(test=="operators"){
        U p=program(v4,R"(#version 150 core
uniform uint seed, flags;
out vec4 result;
void main(){
    uint x=(seed << 3u) | (flags >> 5u);
    x^=0x12u;
    uint y=0xC0u;
    y>>=2u;
    result=vec4(float(x)/255.0,float(y)/255.0,float(seed & 0x0fu)/255.0,1.);
})");
        FN(UNIFORM1UI,Uniform1ui)(location5(p,"seed"),17);
        FN(UNIFORM1UI,Uniform1ui)(location5(p,"flags"),96);
        zero4();draw5();pixel(20,34,153,48,1);drop(p);return;
    }
    if(test=="helper"){
        U f=fbo63(),t=0;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D_MULTISAMPLE,t);
        FN(TEXIMAGE2DMULTISAMPLE,TexImage2DMultisample)(GL_TEXTURE_2D_MULTISAMPLE,4,GL_RGBA8,96,96,1);
        FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D_MULTISAMPLE,t,0);
        check63();zero4();glEnable(GL_SAMPLE_MASK);FN(SAMPLEMASKI,SampleMaski)(0,10);
        U p=program(v4,"#version 150\nout vec4 color;void main(){color=vec4(0.25,0.75,1.0,1.0);}");
        draw5();drop(p);glDisable(GL_SAMPLE_MASK);unbind63();
        p=program(v4,R"(#version 150
uniform sampler2DMS inputMS;
out vec4 result;
vec4 collect(int which){
    ivec2 extent=textureSize(inputMS);
    return texelFetch(inputMS,extent/2,which);
}
void main(){
    vec4 sum=vec4(0.0);
    for(int j=0;j<4;++j)sum+=collect(j);
    result=sum/4.0;
})");
        FN(UNIFORM1I,Uniform1i)(location5(p,"inputMS"),0);zero4();draw5();pixel(45,21,32,96,128);
        drop(p);glDeleteTextures(1,&t);FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&f);return;
    }
    if(test=="offsets"){
        U t=0;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);
        GLubyte texels[]={255,0,0,255, 0,255,0,255, 0,0,255,255, 255,255,0,255};
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,texels);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        U p=program(v4,R"(#version 150
uniform sampler2D atlas;
out vec4 result;
vec4 readAt(ivec2 where){
    return texelFetchOffset(atlas,where,0,ivec2(1,0));
}
void main(){
    vec4 a=readAt(ivec2(0,0));
    vec4 b=textureLodOffset(atlas,vec2(0.25),0.0,ivec2(0,1));
    vec4 c=textureProjLodOffset(atlas,vec3(1.5,1.5,2.0),0.0,ivec2(-1,-1));
    result=vec4(a.g,b.b,c.r,1.0);
})");
        FN(UNIFORM1I,Uniform1i)(location5(p,"atlas"),0);zero4();draw5();pixel(30,45,255,255,255);
        drop(p);glDeleteTextures(1,&t);return;
    }
    require(false,"unknown shader test");
}
static void coverage63(Window& boot,UINT profile){
    using Create=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
    using Limit=BOOL(WINAPI*)(HGLRC,UINT);
    int params[]={0x2091,3,0x2092,2,0x9126,int(profile),0};
    auto create=proc<Create>("wglCreateContextAttribsARB");
    SetLastError(0);auto actual=create(boot.dc,nullptr,params);DWORD error=GetLastError();
    printf("public_request=3.2 mask=%u handle=%d error=0x%lx\n",profile,actual!=nullptr,error);
    require(!actual&&error==0x2095&&wglGetCurrentContext()==boot.rc,"strict guard");
    Window lab;
    if(dx)require(proc<Limit>("gl32LabConstrainForTestV1")(lab.rc,profile),"profile constraint");
    require(wglMakeCurrent(lab.dc,lab.rc),"profile bind");
    if(dx)require((addr("glBegin")==nullptr)==(profile==1),"legacy separation");
    U vao=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);setup();
    U f=fbo63(),t=0;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D_MULTISAMPLE,t);
    FN(TEXIMAGE2DMULTISAMPLE,TexImage2DMultisample)(GL_TEXTURE_2D_MULTISAMPLE,8,GL_RGBA8,96,96,1);
    FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D_MULTISAMPLE,t,0);
    check63();
    U expected=0;
    for(U i=0;i<8;i++){
        F xy[2];FN(GETMULTISAMPLEFV,GetMultisamplefv)(GL_SAMPLE_POSITION,i,xy);ok("positions");
        if(xy[0]+xy[1]<1)expected|=1u<<i;
    }
    require(expected==0x17,"8x positions");
    string header=profile==1?"#version 150 core\n":"#version 150 compatibility\n";
    U tri=program(header+"in vec2 pos;void main(){gl_Position=vec4((pos-vec2(1.0))*0.5,0.0,1.0);}",
        header+"out vec4 col;void main(){col=vec4(1.0,0.0,0.0,1.0);}");
    U fetch=program(v4,header+"uniform sampler2DMS imageMS;uniform int pick;out vec4 col;void main(){col=texelFetch(imageMS,ivec2(23,72),pick);}");
    const auto pick=location5(fetch,"pick");FN(UNIFORM1I,Uniform1i)(location5(fetch,"imageMS"),0);
    for(U mask:{0xffu,0x56u,0u}){
        FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,f);
        FN(USEPROGRAM,UseProgram)(tri);zero4();glEnable(GL_SAMPLE_MASK);FN(SAMPLEMASKI,SampleMaski)(0,mask);draw5();glDisable(GL_SAMPLE_MASK);
        FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_DRAW_FRAMEBUFFER,0);
        FN(BLITFRAMEBUFFER,BlitFramebuffer)(0,0,96,96,0,0,96,96,GL_COLOR_BUFFER_BIT,GL_NEAREST);
        unbind63();ok("edge resolve");int hits=0;
        for(int j=0;j<8;j++)hits+=((expected&mask)>>j)&1;
        printf("internal_profile=%u mask=%x sample_bits=%x hits=%d\n",profile,mask,expected&mask,hits);
        unsigned observed=0;
        FN(USEPROGRAM,UseProgram)(fetch);
        for(int j=0;j<8;j++){
          FN(UNIFORM1I,Uniform1i)(pick,j);draw5();unsigned char col[4];glReadPixels(19,27,1,1,GL_RGBA,GL_UNSIGNED_BYTE,col);
          if(col[0]>127)observed|=1u<<j;
        }
        printf("fetched_bits=%02x expected=%02x\n",observed,expected&mask);
        require(observed==(expected&mask),"individual mask bits");
        FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_READ_FRAMEBUFFER,f);
        FN(BLITFRAMEBUFFER,BlitFramebuffer)(0,0,96,96,0,0,96,96,GL_COLOR_BUFFER_BIT,GL_NEAREST);
        unbind63();
        pixel(23,72,int(round(hits*255./8)),0,0);pixel(23,73,0,0,0);
        FN(USEPROGRAM,UseProgram)(fetch);
        for(int j=0;j<8;j++){
            FN(UNIFORM1I,Uniform1i)(pick,j);draw5();pixel(19,27,((expected&mask)>>j)&1?255:0,0,0);
        }
    }
    drop(fetch);FN(USEPROGRAM,UseProgram)(tri);drop(tri);
    FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);
    glDeleteTextures(1,&t);FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&f);ok("release");
    require(wglMakeCurrent(boot.dc,boot.rc),"restore bootstrap");
}
#ifndef INCLUDE64
int main(int argc,char** argv){
    require(argc==2,"case");SetErrorMode(3);setbuf(stdout,nullptr);Window w;require(wglMakeCurrent(w.dc,w.rc),"context");
    dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx&&addr("glSampleMaski"),"sample device");setup();
    string m=argv[1];printf("bits=%u case=%s version=%s\n",U(sizeof(void*)*8),argv[1],glGetString(GL_VERSION));
    if(m=="edgecore"||m=="edgecompat")coverage63(w,m=="edgecore"?1:2);
    else if(m=="masks")verifyMasks();else if(m=="storage")storage63();else if(m=="resize"||m=="resizearray")resize63(m=="resizearray");
    else if(m=="uint"||m=="int"||m=="uintarray"||m=="intarray")typed63(m.find("array")!=string::npos,m[0]=='i');else shader63(m);
    glFinish();ok("end");printf("%s=PASS\n",argv[1]);
}
#endif
