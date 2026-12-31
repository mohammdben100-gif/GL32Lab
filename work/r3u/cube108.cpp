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
 bool core=string(argv[1])=="core";
 int a[]={0x2091,3,0x2092,2,0x9126,core?1:2,0};
 require(create&&wglMakeCurrent(nullptr,nullptr),"creator");
 auto rc=create(w.dc,nullptr,a);
 require(rc&&wglMakeCurrent(w.dc,rc),"candidate");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx&&counters5().vendor==0x8086,"Intel D3D");
 U tex=0,fb=0,vao=0;
 FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 setup();I buf=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&buf);
 glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_CUBE_MAP,tex);
 glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
 glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 unsigned char init[8*8*4]={};
 for(int i=0;i<6;i++){for(int k=0;k<64;k++){init[4*k+2]=i+13;init[4*k+3]=255;}glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X+i,0,GL_RGBA8,8,8,0,GL_RGBA,GL_UNSIGNED_BYTE,init);}
 auto set=FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D);
 auto bind=FN(BINDFRAMEBUFFER,BindFramebuffer);
 auto all=FN(FRAMEBUFFERTEXTURE,FramebufferTexture);
 FN(GENFRAMEBUFFERS,GenFramebuffers)(1,&fb);
 bind(GL_FRAMEBUFFER,fb);glViewport(0,0,8,8);ok("setup");
 const E ca=GL_COLOR_ATTACHMENT0,t=GL_FRAMEBUFFER;
 auto query=[&](E key,I value){
    I n=-1;FN(GETFRAMEBUFFERATTACHMENTPARAMETERIV,GetFramebufferAttachmentParameteriv)(t,ca,key,&n);
    ok("query");require(n==value,"face metadata");
 };
 auto selectFace=[&](int i){
    E face=GL_TEXTURE_CUBE_MAP_POSITIVE_X+i;
    set(t,ca,face,tex,0);ok("face bind");
    require(FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(t)==GL_FRAMEBUFFER_COMPLETE,"complete face");
    query(GL_FRAMEBUFFER_ATTACHMENT_LAYERED,0);query(GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_CUBE_MAP_FACE,face);
    query(GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LAYER,0);
 };
 for(int i=0;i<6;i++){
    selectFace(i);unsigned char v[4]={};glReadPixels(2,2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,v);ok("init read");
    require(v[2]==i+13&&v[3]==255,"upload preserved");
    glClearColor(float(i+1)/8,0,0,1);glClear(GL_COLOR_BUFFER_BIT);ok("clear face");
 }
 unsigned pixels=0,errors=0;
 auto pixel=[&](int i,int x,int y,bool gs){
    unsigned char v[4]={};glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,v);ok("read");
    int expect=(i+1)*32;
    if(abs(int(v[gs])-expect)>1||v[!gs]!=0||v[2]||v[3]!=255){
        if(errors++<25)printf("face=%d gs=%d actual=%u,%u,%u,%u\n",i,int(gs),v[0],v[1],v[2],v[3]);
    }
    ++pixels;
 };
 for(int i=5;i>=0;i--){selectFace(i);pixel(i,2,2,false);}
 all(t,ca,tex,0);ok("all faces");
 require(FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(t)==GL_FRAMEBUFFER_COMPLETE,"layered status");
 query(GL_FRAMEBUFFER_ATTACHMENT_LAYERED,1);query(GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_CUBE_MAP_FACE,0);
 glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);
 U p=FN(CREATEPROGRAM,CreateProgram)();
 auto stage=[&](E t,const string& src){auto s=shader(t,src);FN(ATTACHSHADER,AttachShader)(p,s);FN(DELETESHADER,DeleteShader)(s);};
 stage(GL_VERTEX_SHADER,"#version 150 core\nin vec2 pos;void main(){gl_Position=vec4(pos,0.0,1.0);}");
 stage(GL_GEOMETRY_SHADER,"#version 150 core\nlayout(triangles) in;layout(triangle_strip,max_vertices=18) out;flat out int faceID;"
   "void main(){for(int i=0;i<6;i++){for(int k=0;k<3;k++){gl_Position=gl_in[k].gl_Position;faceID=i;gl_Layer=i;EmitVertex();}EndPrimitive();}}");
 stage(GL_FRAGMENT_SHADER,"#version 150 core\nflat in int faceID;out vec4 c;void main(){c=vec4(0.0,float(faceID+1)/8.0,0.0,1.0);}");
 FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");FN(LINKPROGRAM,LinkProgram)(p);
 I good=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&good);
 if(!good){char log[2048]={};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,2047,nullptr,log);puts(log);}
 require(good,"link");FN(USEPROGRAM,UseProgram)(p);draw5();ok("geometry cube");
 for(int i=0;i<6;i++){selectFace(i);pixel(i,1,1,true);pixel(i,2,2,true);}
 FN(USEPROGRAM,UseProgram)(0);FN(DELETEPROGRAM,DeleteProgram)(p);
 bind(t,0);
 p=program("#version 150 core\nin vec2 pos;void main(){gl_Position=vec4(pos,0.0,1.0);}",
    "#version 150 core\nuniform samplerCube tex;uniform vec3 dir;out vec4 c;void main(){c=texture(tex,dir);}");
 FN(USEPROGRAM,UseProgram)(p);FN(UNIFORM1I,Uniform1i)(location5(p,"tex"),0);
 for(int i=0;i<6;++i){
    float v[3]={};v[i/2]=(i&1)?-1.f:1.f;
    FN(UNIFORM3F,Uniform3f)(location5(p,"dir"),v[0],v[1],v[2]);draw5();ok("cube sampling");pixel(i,2,2,true);
 }
 FN(USEPROGRAM,UseProgram)(0);FN(DELETEPROGRAM,DeleteProgram)(p);
 FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&fb);glDeleteTextures(1,&tex);
 FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);U b=U(buf);FN(DELETEBUFFERS,DeleteBuffers)(1,&b);
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 require(!errors,"independent faces");
 printf("PASS cube108 %s pixels=%u\n",argv[1],pixels);
}
