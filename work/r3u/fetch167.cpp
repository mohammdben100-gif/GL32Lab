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
 U vao,b;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 FN(GENBUFFERS,GenBuffers)(1,&b);FN(BINDBUFFER,BindBuffer)(GL_ARRAY_BUFFER,b);
 I max=0;glGetIntegerv(GL_MAX_VERTEX_ATTRIBS,&max);require(max>=16,"at least 16");
 bool current=mode=="current16",longStep=mode=="stride",pack=mode=="compact";
 int count=longStep?3:pack?8:mode=="array15"?15:16;
 int stride=longStep?2112:pack?32:256;
 std::vector<unsigned char> data(stride*6,0);
 float pos[]={-1,-1,3,-1,-1,3};
 string ver=core?"#version 150 core\n":"#version 150 compatibility\n";
 string decl="in vec2 pos;",expr="gl_InstanceID<2";
 auto name=[](int k){return "inputValue"+std::to_string(k);};
 for(int k=1;k<count;k++){
    auto var=name(k);decl+="in ivec4 "+var+";";
    expr+="&&"+var+".x=="+std::to_string(40+k)+"&&"+var+".y=="+std::to_string(11-k)+"&&"+var+".z=="+std::to_string(70-k)+"&&"+var+".w=="+(pack?"1":"31");
 }
 for(int vertex=0;vertex<6;vertex++){
    unsigned char* row=data.data()+stride*vertex;
    if(vertex<3){float values[]={float(vertex+10),float(vertex+20)};memcpy(row,values,8);}
    else memcpy(row,pos+2*(vertex%3),8);
    if(mode=="stride"){int values[]={int(pos[2*(vertex%3)]),int(pos[2*(vertex%3)+1])};memcpy(row,values,8);}
    for(int k=1;k<count;k++){
        I fields[]={vertex>=3?40+k:0,11-k,70-k,31};
        if(pack){for(int j=0;j<3;j++)row[8+3*(k-1)+j]=GLbyte(fields[j]);}
        else memcpy(row+16*k,fields,16);
    }
 }
 auto buffer=FN(BUFFERDATA,BufferData);buffer(GL_ARRAY_BUFFER,data.size(),data.data(),GL_DYNAMIC_DRAW);
 string fs=ver+"in vec3 shade;out vec4 color;void main(){color=vec4(shade,1);}";
 U p=program(ver+decl+"out vec3 shade;void main(){vec2 t=vec2(gl_VertexID==4?3.0:-1.0,gl_VertexID==5?3.0:-1.0);gl_Position=vec4(t,0.0,1.0);"
       "shade=vec3(pos,("+expr+")?1.0:0.0);}",fs);
 I active=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_ACTIVE_ATTRIBUTES,&active);require(active==count,"active count");
 auto enable=FN(ENABLEVERTEXATTRIBARRAY,EnableVertexAttribArray);auto disable=FN(DISABLEVERTEXATTRIBARRAY,DisableVertexAttribArray);
 auto set=FN(VERTEXATTRIBI4I,VertexAttribI4i);
 glViewport(0,0,96,96);
 FN(VERTEXATTRIBPOINTER,VertexAttribPointer)(0,2,longStep?GL_INT:GL_FLOAT,0,stride,nullptr);enable(0);
 int slots[16]={};U mask=1;
 for(int k=1;k<count;k++){
    int at=FN(GETATTRIBLOCATION,GetAttribLocation)(p,name(k).c_str());slots[k]=at;
    require(at>0&&at<max&&!(mask&(1u<<at)),"slot map");mask|=1u<<at;
    FN(VERTEXATTRIBIPOINTER,VertexAttribIPointer)(at,pack?3:4,pack?GL_BYTE:GL_INT,stride,(void*)uintptr_t(pack?8+3*(k-1):16*k));
    if(current)set(at,40+k,11-k,70-k,31);else enable(at);
 }
 ok("bindings");int frames=0;
 U tex,fb;glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,96,96,0,GL_RGBA,GL_FLOAT,nullptr);
 FN(GENFRAMEBUFFERS,GenFramebuffers)(1,&fb);FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,fb);
 FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
 require(FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"fbo");
 auto verify=[&](bool good,bool indexed,int copies){
    zero4();
    if(indexed)FN(DRAWELEMENTSINSTANCEDBASEVERTEX,DrawElementsInstancedBaseVertex)(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,nullptr,copies,-3);
    else FN(DRAWARRAYSINSTANCED,DrawArraysInstanced)(GL_TRIANGLES,3,3,copies);
    if(auto e=glGetError()){char log[2048]={};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,sizeof log,nullptr,log);printf("error=%04x %s\n",e,log);require(false,"draw");}
    printf("frame=%d ",frames++);for(int xy:{0,1,2}){
       float out[4]={};glReadPixels(xy==1?94:1,xy==2?94:1,1,1,GL_RGBA,GL_FLOAT,out);ok("read");
       printf("(%g,%g,%g) ",out[0],out[1],out[2]);}puts("");
 };
 U elem;FN(GENBUFFERS,GenBuffers)(1,&elem);FN(BINDBUFFER,BindBuffer)(GL_ELEMENT_ARRAY_BUFFER,elem);
 GLushort idx[]={6,7,8};buffer(GL_ELEMENT_ARRAY_BUFFER,sizeof idx,idx,GL_STATIC_DRAW);
 verify(true,false,1);verify(true,true,2);
 for(int j=1;j<3;j++){
    int at=slots[j];disable(at);set(at,0,0,0,0);verify(false,false,1);
    set(at,40+j,11-j,70-j,pack?1:31);verify(true,true,1);
    enable(at);verify(true,false,2);
 }
 // Replace the store with different bytes while retaining the VAO.
 unsigned off=pack?8:16;
 for(int r=3;r<6;r++)data[stride*r+off]=0;
 buffer(GL_ARRAY_BUFFER,data.size(),data.data(),GL_DYNAMIC_DRAW);verify(false,true,1);
 FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&fb);glDeleteTextures(1,&tex);drop(p);FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);U ids[]={b,elem};FN(DELETEBUFFERS,DeleteBuffers)(2,ids);
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS diag167 %s frames=%d\n",argv[1],frames);
}
