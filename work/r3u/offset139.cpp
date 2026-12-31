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
 string ver=core?"#version 150 core\n":"#version 150 compatibility\n";
 U vao=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 setup();I source=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&source);
 int passed=0;
 for(int dim=1;dim<=3;++dim){
    string kind=dim==1?"int":dim==2?"ivec2":"ivec3";
    string head=ver+"uniform usampler"+std::to_string(dim)+"D img;out vec4 color;";
    string coord=dim==1?"8":dim==2?"ivec2(8,0)":"ivec3(8,0,0)";
    string arg=dim==1?"k":dim==2?"ivec2(k,0)":"ivec3(k,0,0)";
    auto fetch=[&](string d){return "texelFetchOffset(img,"+coord+",0,"+d+").x";};
    if(mode=="runtime"){
       string fn=head+"const "+kind+" d="+kind+"(0); uint tap("+kind+" d){return "+fetch("d")+";}void main(){color=vec4(float(tap("+kind+"(1))));}";
       string local=head+"const "+kind+" d="+kind+"(0); void main(){"+kind+" d="+kind+"(1);color=vec4(float("+fetch("d")+"));}";
       string dyn=head+"uniform int k;void main(){color=vec4(float("+fetch(arg)+"));}";
       for(auto& fs:{fn,local,dyn}){
          U sh=FN(CREATESHADER,CreateShader)(GL_FRAGMENT_SHADER);const char* src=fs.c_str();
          FN(SHADERSOURCE,ShaderSource)(sh,1,&src,nullptr);FN(COMPILESHADER,CompileShader)(sh);
          I status=-1;FN(GETSHADERIV,GetShaderiv)(sh,GL_COMPILE_STATUS,&status);
          require(status==0,"dynamic offset");FN(DELETESHADER,DeleteShader)(sh);++passed;
       }
       continue;
    }
    string prefix="const int k=0;const "+kind+" zero="+kind+"(0);";
    string fs=head+prefix+"void main(){bool valid=true;";
    for(int i=0;i<16;++i){
       string idx=std::to_string(i);
       fs+="{const int k="+idx+"-8;";
       string off=arg;
       if(mode=="arith")off="-(zero-"+arg+")";
       if(mode=="swizzle"){
          fs+="const ivec4 v=ivec4(0,k,0,0);";
          off=dim==1?"v.y":dim==2?"v.yx":"v.yxz";
       }
       if(mode=="scope"){
          fs+="{int k=1;valid=valid&&(k==1);}";
          off=arg;
       }
       if(mode=="construct")off=dim==1?"int(k)":dim==2?"ivec2(int(k),0)":"ivec3(ivec2(k,0),0)";
       if(mode=="range")off=dim==1?"((k+8)-8)":dim==2?"ivec2(0+k,0)":"ivec3(0+k,0,0)";
       fs+="valid=valid&&("+fetch(off)+"=="+std::to_string(0x80000001u+i)+"u);}";
    }
    fs+="color=valid?vec4(0.0,1.0,0.0,1.0):vec4(1.0,0.0,0.0,1.0);}";
    printf("dim=%d mode=%s\n",dim,mode.c_str());
    U p=program(v4,fs);
    E t=dim==1?GL_TEXTURE_1D:dim==2?GL_TEXTURE_2D:GL_TEXTURE_3D;
    U id=0,raw[64]={};for(int k=0;k<16;k++)raw[4*k]=0x80000001u+k;
    glGenTextures(1,&id);glBindTexture(t,id);
    glTexParameteri(t,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(t,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    if(dim==1)glTexImage1D(t,0,GL_RGBA32UI,16,0,GL_RGBA_INTEGER,GL_UNSIGNED_INT,raw);
    else if(dim==2)glTexImage2D(t,0,GL_RGBA32UI,16,1,0,GL_RGBA_INTEGER,GL_UNSIGNED_INT,raw);
    else FN(TEXIMAGE3D,TexImage3D)(t,0,GL_RGBA32UI,16,1,1,0,GL_RGBA_INTEGER,GL_UNSIGNED_INT,raw);
    FN(UNIFORM1I,Uniform1i)(location5(p,"img"),0);ok("setup");
    zero4();draw5();pixel(35,31,0,255,0);passed+=16;
    glDeleteTextures(1,&id);FN(USEPROGRAM,UseProgram)(0);FN(DELETEPROGRAM,DeleteProgram)(p);
 }
 FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);U vb=U(source);FN(DELETEBUFFERS,DeleteBuffers)(1,&vb);
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 require(passed==(mode=="runtime"?9:48),"case count");
 printf("PASS offset139 %s checks=%d\n",argv[1],passed);
}
