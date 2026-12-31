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
 string decl=ver+"uniform sampler2D img;out vec4 color;";
 if(mode=="invalid"){
   for(string code:{"uniform ivec2 delta; void main(){","void main(){ivec2 delta=ivec2(1,0);","const ivec2 delta=ivec2(1,0);void main(){ivec2 delta=ivec2(1,0);"}){
      string fs=decl+code+"color=texelFetchOffset(img,ivec2(0),0,delta);}";
      U s=FN(CREATESHADER,CreateShader)(GL_FRAGMENT_SHADER);
      const char* src=fs.c_str();FN(SHADERSOURCE,ShaderSource)(s,1,&src,nullptr);FN(COMPILESHADER,CompileShader)(s);
      I status=-1;FN(GETSHADERIV,GetShaderiv)(s,GL_COMPILE_STATUS,&status);
      require(status==0,"runtime offset must be rejected");FN(DELETESHADER,DeleteShader)(s);
   }
 }else{
   U vao=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
   setup();I source=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&source);
   string arg="ivec2((2+1)/3,1-1)",prefix="",call;
   if(mode=="local"){prefix="const int n=2;const ivec2 d=ivec2(n-1,0);";arg="d";}
   if(mode=="global"){decl+="const ivec2 d=ivec2(1,0);";arg="d";}
   if(mode=="helper"){
      decl+="vec4 tap(){const int h=2;return texelFetchOffset(img,ivec2(0),0,ivec2(h-1,0));}";call="tap()";
   }else if(mode=="bias"){
      prefix="const int n=1;";call="textureOffset(img,vec2(0.125,0.5),ivec2(n,0),0.0)";
   }else call="texelFetchOffset(img,ivec2(0),0,"+arg+")";
   U p=program(v4,decl+"void main(){"+prefix+"color="+call+";}");
   U t=0;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);
   unsigned char pixels[]={255,0,0,255,0,255,0,255,0,0,255,255,255,255,0,255};
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
   glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,4,1,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
   FN(UNIFORM1I,Uniform1i)(location5(p,"img"),0);ok("setup");
   zero4();draw5();pixel(35,31,0,255,0);
   glDeleteTextures(1,&t);FN(USEPROGRAM,UseProgram)(0);FN(DELETEPROGRAM,DeleteProgram)(p);
   FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);U vb=U(source);FN(DELETEBUFFERS,DeleteBuffers)(1,&vb);
 }
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS offset136 %s\n",argv[1]);
}
