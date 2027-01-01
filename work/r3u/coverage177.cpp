#define GL32_APP_TEST
#include "lab/probe5.cpp"
#undef main
#include <algorithm>
#include <array>
using Create96=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
int main(int argc,char**argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;
 require(argc==2&&wglMakeCurrent(w.dc,w.rc),"bootstrap");
 require(strstr((const char*)glGetString(GL_VENDOR),"Intel")!=nullptr,"hardware");
 auto create=(Create96)wglGetProcAddress("gl32LabCreateEngineContext");
 bool core=string(argv[1]).find("core")==0;
 int a[]={0x2091,3,0x2092,2,0x9126,core?1:2,0};
 require(create&&wglMakeCurrent(nullptr,nullptr),"creator");
 auto rc=create(w.dc,nullptr,a);
 require(rc&&wglMakeCurrent(w.dc,rc),"candidate");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx&&counters5().vendor==0x8086,"Intel D3D");
 string mode=string(argv[1]).substr(string(argv[1]).find('-')+1);
 int checks=0,pixels=0;
 auto check=[&](bool v,const char* key){if(!v)printf("check=%d key=%s\n",checks,key);require(v,key);++checks;};
 auto error=[&](E e){E v=glGetError();if(e!=v)printf("error=%04x expect=%04x\n",v,e);check(v==e&&glGetError()==0,"error");};
 auto coverage=FN(SAMPLECOVERAGE,SampleCoverage);
 auto state=[&](F expected,bool invert){
    F v[2]={-1,7};GLboolean b[2]={99,66};
    glGetFloatv(GL_SAMPLE_COVERAGE_VALUE,v);glGetBooleanv(GL_SAMPLE_COVERAGE_INVERT,b);ok("state");
    if(v[0]!=expected||b[0]!=invert)printf("value=%g invert=%d want=%g/%d\n",v[0],b[0],expected,invert);
    check(v[0]==expected&&v[1]==7&&b[0]==invert&&b[1]==66,"state");
 };
 state(1,false);
 if(mode=="state"){
    check(!glIsEnabled(GL_SAMPLE_COVERAGE),"default");
    for(F x:{-4.f,-.125f,0.f,.125f,.5f,.875f,1.f,5.f,-std::numeric_limits<F>::infinity(),std::numeric_limits<F>::infinity()})
        for(bool invert:{false,true}){coverage(x,invert);state(std::clamp(x,0.f,1.f),invert);}
    glEnable(GL_SAMPLE_COVERAGE);check(glIsEnabled(GL_SAMPLE_COVERAGE),"enabled");glDisable(GL_SAMPLE_COVERAGE);
 }else{
    int n=std::stoi(mode);int full=(1<<n)-1;
    U vao;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);setup();
    U tex,f;E t=GL_TEXTURE_2D_MULTISAMPLE;glGenTextures(1,&tex);glBindTexture(t,tex);
    FN(TEXIMAGE2DMULTISAMPLE,TexImage2DMultisample)(t,n,GL_RGBA8,16,16,GL_TRUE);
    auto fb=FN(BINDFRAMEBUFFER,BindFramebuffer);auto use=FN(USEPROGRAM,UseProgram);
    FN(GENFRAMEBUFFERS,GenFramebuffers)(1,&f);fb(GL_FRAMEBUFFER,f);
    FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,t,tex,0);
    check(FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"ms color target");
    I actual=0;glGetIntegerv(GL_SAMPLES,&actual);check(actual==n,"count");
    U writer=program(v4,"#version 150\nout vec4 col;void main(){col=vec4(1,0,0,1);}");
    string fs="#version 150\nuniform sampler2DMS ink;out vec4 col;void main(){float mask=0.0;";
    for(int i=0;i<n;i++)fs+="mask+=texelFetch(ink,ivec2(5,5),"+std::to_string(i)+").r*"+std::to_string(1<<i)+".0;";
    fs+="col=vec4(mask/255.0,1.0,0.0,1.0);}";
    U reader=program(v4,fs);auto setMask=FN(SAMPLEMASKI,SampleMaski);
    auto draw=[&](F x,bool invert,int mask,bool enabled){
        fb(GL_FRAMEBUFFER,f);glViewport(0,0,16,16);glEnable(GL_MULTISAMPLE);zero4();
        coverage(x,invert);if(enabled)glEnable(GL_SAMPLE_COVERAGE);else glDisable(GL_SAMPLE_COVERAGE);
        glEnable(GL_SAMPLE_MASK);setMask(0,mask);use(writer);draw5();
        glDisable(GL_SAMPLE_MASK);glDisable(GL_SAMPLE_COVERAGE);
        fb(GL_FRAMEBUFFER,0);glViewport(0,0,96,96);use(reader);zero4();draw5();
        GLubyte rgba[4]={};glReadPixels(20,25,1,1,GL_RGBA,GL_UNSIGNED_BYTE,rgba);ok("sample read");
        printf("coverage=%.3f invert=%d mask=%02x enable=%d result=%02x\n",x,invert,mask,enabled,rgba[0]);++pixels;
        check(rgba[1]==255&&rgba[2]==0&&rgba[3]==255&&!(rgba[0]&~full),"exact mask");
        return int(rgba[0]);
    };
    int previous=0;
    for(int k=0;k<=n;++k){
        F x=F(k)/n;int bits=draw(x,false,full,true);int pop=0;
        for(int j=0;j<n;j++)pop+=(bits>>j)&1;
        check(pop==k&&(previous&bits)==previous,"density");
        check(draw(x,true,full,true)==(full^bits),"complement");
        check(draw(x,false,0x55,true)==(bits&0x55),"intersection");
        check(draw(x,true,0xaa,true)==((full^bits)&0xaa),"inverse intersection");
        previous=bits;
    }
    check(draw(0,false,full,false)==full,"coverage disabled");
    check(draw(std::numeric_limits<F>::infinity(),false,full,true)==full,"positive overflow");
    check(draw(-std::numeric_limits<F>::infinity(),true,full,true)==full,"negative overflow");
    use(0);FN(DELETEPROGRAM,DeleteProgram)(reader);FN(DELETEPROGRAM,DeleteProgram)(writer);
    FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&f);glDeleteTextures(1,&tex);FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);
 }
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS coverage177 %s checks=%d pixels=%d\n",argv[1],checks,pixels);
}
