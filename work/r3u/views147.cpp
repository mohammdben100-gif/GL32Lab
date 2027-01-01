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
 U vao=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 setup();I source=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&source);
 auto bind=FN(BINDBUFFER,BindBuffer);auto alloc=FN(BUFFERDATA,BufferData);
 auto attach=FN(TEXBUFFER,TexBuffer);auto active=FN(ACTIVETEXTURE,ActiveTexture);
 U b=0,t[2]={};FN(GENBUFFERS,GenBuffers)(1,&b);bind(GL_COPY_WRITE_BUFFER,b);
 glGenTextures(2,t);const E target=GL_TEXTURE_BUFFER;
 string ver=core?"#version 150 core\n":"#version 150 compatibility\n";
 U p=program(v4,ver+R"(uniform usamplerBuffer narrow;uniform usamplerBuffer wide;
 uniform int n;uniform uint lastByte;uniform uint lastWord;uniform float reference;
 out vec4 color;void main(){
 int k=textureSize(narrow);int w=textureSize(wide);
 bool valid=k==n&&w==n/4&&texelFetch(narrow,k-1).x==lastByte&&texelFetch(wide,w-1).x==lastWord;
 float f=mod(float(k)-35.0,7.0);
 color=(valid&&f==reference)?vec4(0,1,0,1):vec4(1,0,0,1);
 })");
 auto iv=FN(UNIFORM1I,Uniform1i);auto ui=FN(UNIFORM1UI,Uniform1ui);
 iv(location5(p,"narrow"),0);iv(location5(p,"wide"),1);
 unsigned calls=0;bool attached=false;unsigned char raw[68];
 for(int size:{4,5,7,8,9,15,16,17,31,32,33,63,64,65}){
    for(int i=0;i<size;i++)raw[i]=(i*61+size*13+99)&255;
    alloc(GL_COPY_WRITE_BUFFER,size,raw,GL_DYNAMIC_DRAW);ok("resize");
    for(int j=0;j<2;j++){
       active(GL_TEXTURE0+j);glBindTexture(target,t[j]);
       if(!attached)attach(target,j?GL_R32UI:GL_R8UI,b);
       I width=-1;glGetTexLevelParameteriv(target,0,GL_TEXTURE_WIDTH,&width);
       ok("width");require(width==(j?size/4:size),"view span");
    }
    attached=true;active(GL_TEXTURE0);
    U expected=0;for(int j=0;j<4;j++)expected|=U(raw[size-size%4-4+j])<<(j*8);
    iv(location5(p,"n"),size);ui(location5(p,"lastByte"),raw[size-1]);ui(location5(p,"lastWord"),expected);
    // Independent integer oracle for the GLSL floating remainder, including negatives.
    FN(UNIFORM1F,Uniform1f)(location5(p,"reference"),float(((size-35)%7+7)%7));ok("oracle");
    printf("size=%d\n",size);zero4();draw5();pixel(35,31,0,255,0);calls++;
 }
 glDeleteTextures(2,t);U ids[]={b,U(source)};FN(DELETEBUFFERS,DeleteBuffers)(2,ids);
 FN(USEPROGRAM,UseProgram)(0);FN(DELETEPROGRAM,DeleteProgram)(p);
 FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);ok("release");
 require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS views147 %s frames=%u\n",argv[1],calls);
}
