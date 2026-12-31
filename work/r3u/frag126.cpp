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
 bool live=mode=="live",arr=mode=="array",tail=mode=="tail";
 string ver=core?"#version 150 core\n":"#version 150 compatibility\n";
 U vao=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 setup();I b=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&b);
 U fb=0,t=0;FN(GENFRAMEBUFFERS,GenFramebuffers)(1,&fb);FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,fb);
 glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,16,16,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
 FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t,0);
 require(FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"complete");
 glViewport(0,0,16,16);glClearColor(0,1,0,1);glClear(GL_COLOR_BUFFER_BIT);
 E slots[]={GL_NONE,GL_NONE,GL_NONE,GL_COLOR_ATTACHMENT0};FN(DRAWBUFFERS,DrawBuffers)(4,slots);ok("route");
 U p=FN(CREATEPROGRAM,CreateProgram)();
 auto stage=[&](E kind,const string& src){U s=shader(kind,src);FN(ATTACHSHADER,AttachShader)(p,s);FN(DELETESHADER,DeleteShader)(s);};
 stage(GL_VERTEX_SHADER,ver+"in vec2 pos;void main(){gl_Position=vec4(pos,0.0,1.0);}");
 FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");
 string f=ver;
 auto bind=FN(BINDFRAGDATALOCATION,BindFragDataLocation);
 auto location=FN(GETFRAGDATALOCATION,GetFragDataLocation);
 if(live||arr||tail){
    f+=live?"out vec4 activeColor,unused;":tail?"out vec4 activeColor;out vec4 unused[7];":"out vec4 activeColor[4];out vec4 unused;";
    bind(p,arr?0:3,"activeColor");bind(p,3,"unused");
    f+="void main(){";
    f+=arr?"activeColor[3u]":"activeColor";
 }else{
    string idx=mode=="uint"?"3u":mode=="add"?"1+2":mode=="shift"?"(1<<2)-1":mode=="const"?"slot":mode=="max"?"gl_MaxDrawBuffers-5":"0x03";
    f+="void main(){";
    if(mode=="const")f+="const int slot=1+2;";
    f+="gl_FragData["+idx+"]";
 }
 stage(GL_FRAGMENT_SHADER,f+"=vec4(1.0,0.0,0.25,1.0);}");
 FN(LINKPROGRAM,LinkProgram)(p);I linked=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&linked);
 if(!linked){char log[2048]={};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,sizeof log,nullptr,log);puts(log);}
 require(linked,"link active");require(location(p,"unused")==-1&&location(p,"unused[0]")==-1,"inactive location");
 if(live||arr||tail)require(location(p,arr?"activeColor[3]":"activeColor")==3,"active location");
 FN(USEPROGRAM,UseProgram)(p);draw5();
 for(int k:{1,6,12}){
    unsigned char v[4]={};glReadPixels(k,7,1,1,GL_RGBA,GL_UNSIGNED_BYTE,v);ok("read");
    require(v[0]==255&&!v[1]&&v[2]==64&&v[3]==255,"output 3 pixel");
 }
 FN(USEPROGRAM,UseProgram)(0);FN(DELETEPROGRAM,DeleteProgram)(p);FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,0);
 FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&fb);glDeleteTextures(1,&t);FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);
 U buf=U(b);FN(DELETEBUFFERS,DeleteBuffers)(1,&buf);ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS frag126 %s pixels=3\n",argv[1]);
}
