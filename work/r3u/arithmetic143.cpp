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
 string head=ver+"out vec4 color;",body;
 bool mix=mode.find("mix")==0;
 if(mix){
   head+="uniform vec4 a;uniform vec4 b;uniform vec4 mask;";
   if(mode=="mixscalar")body="bool good=mix(a.x,b.x,mask.x>0.0)==2.0&&mix(a.y,b.y,mask.y>0.0)==3.0;";
   else if(mode=="mixfloat")body="vec2 f=vec2(a.x,b.y);bool good=all(equal(mix(f,f+vec2(4.0),0.25),vec2(3.0,4.0)));";
   else {
      string op="mix(a,b,greaterThan(mask,vec4(0.0)))";
      if(mode=="mixfunc"){head+="vec4 pick(){return "+op+";}";op="pick()";}
      body="bool good=all(equal("+op+",vec4(2.0,3.0,4.0,5.0)));";
   }
 }else{
   if(mode=="helper")head+="float sampleMod(inout float t){return mod(t++,3.0);}";
   if(mode=="helper"||mode=="left")
      body="float v=8.0;float z="+string(mode=="left"?"mod(v++,3.0)":"sampleMod(v)")+";bool good=v==9.0&&z==2.0;";
   if(mode=="right")body="float v=3.0;float z=mod(8.0,v++);bool good=v==4.0&&z==2.0;";
   if(mode=="vecscalar")body="vec3 v=vec3(-4.0,1.0,5.0);float d=3.0;vec3 z=mod(v++,d++);bool good=all(equal(v,vec3(-3.0,2.0,6.0)))&&d==4.0&&all(equal(z,vec3(2.0,1.0,2.0)));";
   if(mode=="vecvec")body="vec2 v=vec2(3.0,-3.0);vec2 z=mod(vec2(8.0),v++);bool good=all(equal(v,vec2(4.0,-2.0)))&&all(equal(z,vec2(2.0,-1.0)));";
   if(mode=="negative")body="bool good=all(equal(mod(vec4(-5.0,5.0,-5.0,5.0),vec4(2.0,2.0,-2.0,-2.0)),vec4(1.0,1.0,-1.0,-1.0)));";
 }
 require(!body.empty(),"unknown");
 U p=program(v4,head+"void main(){"+body+"color=good?vec4(0.0,1.0,0.0,1.0):vec4(1.0,0.0,0.0,1.0);}");
 if(mix){
   auto send=FN(UNIFORM4F,Uniform4f);float nan;U bits=0x7fc00001;memcpy(&nan,&bits,4);
   send(location5(p,"a"),2,nan,4,nan);send(location5(p,"b"),nan,3,nan,5);
   if(mode!="mixfloat")send(location5(p,"mask"),-1,1,-1,1);
   ok("input");
 }
 zero4();draw5();pixel(35,31,0,255,0);
 FN(USEPROGRAM,UseProgram)(0);FN(DELETEPROGRAM,DeleteProgram)(p);
 FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);U vb=U(source);FN(DELETEBUFFERS,DeleteBuffers)(1,&vb);
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS arithmetic143 %s\n",argv[1]);
}
