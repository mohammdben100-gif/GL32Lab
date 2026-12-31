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
 E target=strstr(argv[1],"uniform")?GL_UNIFORM_BUFFER:GL_ARRAY_BUFFER;
 unsigned checks=0,errors=0;
 auto check=[&](const char* op,E expect=0,bool valid=true){
  E err=glGetError();++checks;
  if(err!=expect||!valid){++errors;printf("FAIL %s err=%04x expected=%04x data=%d\n",op,err,expect,int(valid));}
 };
 auto q32=FN(GETBUFFERPARAMETERIV,GetBufferParameteriv);
 auto q64=FN(GETBUFFERPARAMETERI64V,GetBufferParameteri64v);
 auto query=[&](E t,E key,E expect,I wanted=0){
   I v[3]={77,33,77};GLint64 w[3]={77,0x1aaaaaaaall,77};
   q32(t,key,v+1);check("query32",expect,v[0]==77&&v[1]==(expect?33:wanted)&&v[2]==77);
   q64(t,key,w+1);check("query64",expect,w[0]==77&&w[1]==(expect?0x1aaaaaaaall:wanted)&&w[2]==77);
 };
 U old[4]={3,7,11,15},fresh[8]={1,2,3,4,5,6,7,8},got[8]={},id=0;
 auto read=FN(GETBUFFERSUBDATA,GetBufferSubData);
 auto data=FN(BUFFERDATA,BufferData);
 auto pointer=FN(GETBUFFERPOINTERV,GetBufferPointerv);
 query(target,GL_BUFFER_SIZE,GL_INVALID_OPERATION);
 query(GL_FLOAT,GL_BUFFER_SIZE,GL_INVALID_ENUM);
 read(target,0,0,got);check("empty unbound read",GL_INVALID_OPERATION);
 FN(GENBUFFERS,GenBuffers)(1,&id);FN(BINDBUFFER,BindBuffer)(target,id);check("bind");
 query(target,GL_FLOAT,GL_INVALID_ENUM);
 for(E u:{GL_STREAM_READ,GL_STREAM_COPY,GL_STREAM_DRAW,GL_DYNAMIC_DRAW,GL_DYNAMIC_READ,GL_DYNAMIC_COPY,GL_STATIC_READ,GL_STATIC_COPY,GL_STATIC_DRAW}){
    data(target,16,old,u);check("legal usage");query(target,GL_BUFFER_USAGE,0,u);
 }
 for(E u:{GL_FLOAT,GL_READ_ONLY,0x88e3,0x88eb}){
    data(target,32,fresh,u);check("illegal usage",GL_INVALID_ENUM);
    query(target,GL_BUFFER_SIZE,0,16);query(target,GL_BUFFER_USAGE,0,GL_STATIC_DRAW);
    read(target,0,16,got);check("intact",0,!memcmp(got,old,16));
 }
 data(target,16,old,GL_STATIC_DRAW);check("restore");
 read(target,17,0,got);check("empty out of bounds",GL_INVALID_VALUE);
 read(target,16,0,got);check("empty at end");
 auto map=FN(MAPBUFFERRANGE,MapBufferRange);
 auto unmap=FN(UNMAPBUFFER,UnmapBuffer);
 for(E access:{GL_MAP_READ_BIT,GL_MAP_WRITE_BIT}){
    auto ptr=map(target,4,8,access);check("map",0,ptr!=nullptr);if(!ptr)break;
    void* gotp=nullptr;pointer(target,GL_BUFFER_MAP_POINTER,&gotp);check("mapped pointer",0,gotp==ptr);
    data(target,32,fresh,GL_FLOAT);check("illegal while mapped",GL_INVALID_ENUM);
    query(target,GL_BUFFER_MAPPED,0,1);query(target,GL_BUFFER_MAP_OFFSET,0,4);
    query(target,GL_BUFFER_MAP_LENGTH,0,8);query(target,GL_BUFFER_ACCESS_FLAGS,0,access);
    data(target,32,fresh,GL_DYNAMIC_COPY);check("reinitialize");
    I mapped=-1;q32(target,GL_BUFFER_MAPPED,&mapped);check("unmapped",0,mapped==0);
    if(mapped){unmap(target);check("recover");continue;}
    pointer(target,GL_BUFFER_MAP_POINTER,&gotp);check("retired pointer",0,!gotp);
    query(target,GL_BUFFER_SIZE,0,32);query(target,GL_BUFFER_USAGE,0,GL_DYNAMIC_COPY);
    query(target,GL_BUFFER_MAP_OFFSET,0,0);query(target,GL_BUFFER_MAP_LENGTH,0,0);
    query(target,GL_BUFFER_ACCESS,0,GL_READ_WRITE);query(target,GL_BUFFER_ACCESS_FLAGS,0,0);
    read(target,0,32,got);check("new bytes",0,!memcmp(got,fresh,32));
 }
 FN(DELETEBUFFERS,DeleteBuffers)(1,&id);check("release");
 require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("objects130 %s checks=%u errors=%u\n",argv[1],checks,errors);
 require(!errors,"buffer invariants");puts("PASS objects130");
}
