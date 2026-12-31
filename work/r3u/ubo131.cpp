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
 U vao=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 setup();I vertex=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&vertex);
 string mode=string(argv[1]).substr(string(argv[1]).find('-')+1);
 bool whole=mode=="base",large=mode=="large",store=mode=="pack";
 E t=whole?GL_ARRAY_BUFFER:large?GL_COPY_WRITE_BUFFER:store?GL_PIXEL_PACK_BUFFER:GL_TRANSFORM_FEEDBACK_BUFFER;
 U names[2]={};FN(GENBUFFERS,GenBuffers)(2,names);
 auto bind=FN(BINDBUFFER,BindBuffer);auto data=FN(BUFFERDATA,BufferData);auto sub=FN(BUFFERSUBDATA,BufferSubData);
 auto base=FN(BINDBUFFERBASE,BindBufferBase);auto range=FN(BINDBUFFERRANGE,BindBufferRange);
 auto copy=FN(COPYBUFFERSUBDATA,CopyBufferSubData);auto map=FN(MAPBUFFERRANGE,MapBufferRange);
 auto flush=FN(FLUSHMAPPEDBUFFERRANGE,FlushMappedBufferRange);auto unmap=FN(UNMAPBUFFER,UnmapBuffer);
 auto idx=FN(GETINTEGERI_V,GetIntegeri_v);
 const int off=whole?0:large?65536:32,n=whole?16:large?131077:80;
 std::vector<unsigned char> init(n,0x7e);
 float green[]={0,1,0,1},red[]={1,0,0,1},blue[]={0,0,1,1};
 memcpy(init.data(),red,16);memcpy(init.data()+off,green,16);
 auto alloc=[&](E target){bind(target,names[0]);data(target,n,init.data(),GL_DYNAMIC_DRAW);ok("allocate");};
 alloc(t);if(store)bind(t,0);
 U p=program(v4,"#version 150\nlayout(std140) uniform Palette {vec4 ink;};out vec4 c;void main(){c=ink;}");
 U block=FN(GETUNIFORMBLOCKINDEX,GetUniformBlockIndex)(p,"Palette");require(block!=GL_INVALID_INDEX,"block");
 FN(UNIFORMBLOCKBINDING,UniformBlockBinding)(p,block,35);ok("block");
 E u=GL_UNIFORM_BUFFER;
 if(whole)base(u,35,names[0]);else range(u,35,names[0],off,16);ok("cross-target UBO");
 I v=-1;idx(GL_UNIFORM_BUFFER_BINDING,35,&v);require(U(v)==names[0],"index");
 glGetIntegerv(GL_UNIFORM_BUFFER_BINDING,&v);ok("generic");require(U(v)==names[0],"generic id");
 idx(GL_UNIFORM_BUFFER_START,35,&v);require(v==off,"offset");
 unsigned frames=0,total=0;
 auto check=[&](int r,int g,int b,bool refresh=true){
   zero4();auto before=counters5();draw5();auto after=counters5();
   require(after.reads==before.reads,"no GPU readback for uniform binding");
   unsigned delta=after.copies-before.copies;
   if(refresh)require(delta==(whole?1u:2u),"GPU transfer count");else require(!delta,"cache reuse");
   total+=delta;pixel(43,28,r,g,b);++frames;
 };
 check(0,255,0);check(0,255,0,false);
 range(u,35,names[0],1,8);require(glGetError()==GL_INVALID_VALUE,"unaligned");
 check(0,255,0,false);
 if(off){sub(u,0,16,blue);ok("other range");check(0,255,0,false);}
 sub(u,off,16,red);ok("subdata");check(255,0,0);
 bind(GL_COPY_READ_BUFFER,names[1]);data(GL_COPY_READ_BUFFER,16,blue,GL_STATIC_DRAW);
 copy(GL_COPY_READ_BUFFER,u,0,off,16);ok("copy");check(0,0,255);
 auto ptr=map(u,off,16,GL_MAP_WRITE_BIT|GL_MAP_INVALIDATE_RANGE_BIT);
 require(ptr,"mapped");memcpy(ptr,green,16);require(unmap(u),"unmap");check(0,255,0);
 ptr=map(u,off,16,GL_MAP_WRITE_BIT|GL_MAP_FLUSH_EXPLICIT_BIT);
 require(ptr,"explicit");memcpy(ptr,red,16);flush(u,0,16);ok("flush");require(unmap(u),"unmap explicit");
 check(255,0,0);check(255,0,0,false);
 if(off){copy(u,u,0,off,16);ok("self copy");check(0,0,255);}
 if(store){
    glClearColor(1,0,0,1);glClear(GL_COLOR_BUFFER_BIT);bind(t,names[0]);
    glReadPixels(1,1,1,1,GL_RGBA,GL_FLOAT,(void*)uintptr_t(off));ok("pack writes");
    bind(t,0);check(255,0,0);
 }
 alloc(GL_ARRAY_BUFFER);check(0,255,0);check(0,255,0,false);
 base(u,35,0);FN(DELETEBUFFERS,DeleteBuffers)(2,names);
 FN(USEPROGRAM,UseProgram)(0);FN(DELETEPROGRAM,DeleteProgram)(p);
 FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);U vb=U(vertex);FN(DELETEBUFFERS,DeleteBuffers)(1,&vb);
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS ubo131 %s frames=%u copies=%u\n",argv[1],frames,total);
}
