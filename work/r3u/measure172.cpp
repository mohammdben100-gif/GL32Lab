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
 int count=mode=="small"?6:mode=="dense"?16:12;
 int stride=count*16;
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
    memcpy(row,pos+2*(vertex%3),8);
    for(int k=1;k<count;k++){
        I fields[]={vertex>=3?40+k:0,11-k,70-k,31};
        if(pack){for(int j=0;j<3;j++)row[8+3*(k-1)+j]=GLbyte(fields[j]);}
        else memcpy(row+16*k,fields,16);
    }
 }
 auto buffer=FN(BUFFERDATA,BufferData);buffer(GL_ARRAY_BUFFER,data.size(),data.data(),GL_DYNAMIC_DRAW);
 string fs=ver+"in vec3 shade;out vec4 color;void main(){color=vec4(shade,1);}";
 U p=program(ver+decl+"out vec3 shade;void main(){gl_Position=vec4(pos,0.0,1.0);shade=("+expr+
       "&&gl_VertexID>=3&&gl_VertexID<6)?vec3(0,1,float(gl_InstanceID)):vec3(1,0,0);}",fs);
 I active=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_ACTIVE_ATTRIBUTES,&active);require(active==count,"active count");
 auto enable=FN(ENABLEVERTEXATTRIBARRAY,EnableVertexAttribArray);auto disable=FN(DISABLEVERTEXATTRIBARRAY,DisableVertexAttribArray);
 auto set=FN(VERTEXATTRIBI4I,VertexAttribI4i);
 glViewport(0,0,96,96);
 FN(VERTEXATTRIBPOINTER,VertexAttribPointer)(0,2,GL_FLOAT,0,stride,nullptr);enable(0);
 int slots[16]={};U mask=1;
 for(int k=1;k<count;k++){
    int at=FN(GETATTRIBLOCATION,GetAttribLocation)(p,name(k).c_str());slots[k]=at;
    require(at>0&&at<max&&!(mask&(1u<<at)),"slot map");mask|=1u<<at;
    FN(VERTEXATTRIBIPOINTER,VertexAttribIPointer)(at,pack?3:4,pack?GL_BYTE:GL_INT,stride,(void*)uintptr_t(pack?8+3*(k-1):16*k));
    if(current)set(at,40+k,11-k,70-k,31);else enable(at);
 }
 ok("bindings");int frames=0;
 U copyTotal=0,readTotal=0;bool recording=true;
 auto verify=[&](bool good,bool indexed,int copies){
    zero4();auto before=counters5();
    if(indexed)FN(DRAWELEMENTSINSTANCEDBASEVERTEX,DrawElementsInstancedBaseVertex)(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,nullptr,copies,-3);
    else FN(DRAWARRAYSINSTANCED,DrawArraysInstanced)(GL_TRIANGLES,3,3,copies);
    auto after=counters5();if(recording){copyTotal+=after.copies-before.copies;readTotal+=after.reads-before.reads;}
    if(auto e=glGetError()){char log[2048]={};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,sizeof log,nullptr,log);printf("error=%04x %s\n",e,log);require(false,"draw");}
    pixel(35,35,good?0:255,good?255:0,good&&copies==2?255:0);++frames;
 };
 U elem;FN(GENBUFFERS,GenBuffers)(1,&elem);FN(BINDBUFFER,BindBuffer)(GL_ELEMENT_ARRAY_BUFFER,elem);
 GLushort idx[]={6,7,8};buffer(GL_ELEMENT_ARRAY_BUFFER,sizeof idx,idx,GL_STATIC_DRAW);
 for(int step=0;step<5;step++){
    if(step)buffer(GL_ARRAY_BUFFER,data.size(),data.data(),GL_DYNAMIC_DRAW);
    verify(true,step%2,1);
 }
 recording=false;auto warm=counters5();
 for(int j=0;j<8;j++)verify(true,false,1);
 auto z=counters5();
 // The pixel oracle accounts for its own reads. Isolate the draw once more.
 auto before=counters5();glDrawArrays(GL_TRIANGLES,3,3);auto after=counters5();
 require(after.draws-before.draws==1&&after.reads==before.reads&&after.copies==before.copies&&after.compiled==before.compiled&&after.uploads==before.uploads,"steady");
 require(z.draws-warm.draws==8&&!readTotal,"no staging reads");
 drop(p);FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);U ids[]={b,elem};FN(DELETEBUFFERS,DeleteBuffers)(2,ids);
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS measure172 %s frames=%d copies=%u reads=%u\n",argv[1],frames,copyTotal,readTotal);
}
