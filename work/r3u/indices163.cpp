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
 int bytes=mode.back()-'0';bool cut=mode[0]=='c';
 E t=bytes==1?GL_UNSIGNED_BYTE:bytes==2?GL_UNSIGNED_SHORT:GL_UNSIGNED_INT;
 U vao=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 U buffers[2];FN(GENBUFFERS,GenBuffers)(2,buffers);
 auto bind=FN(BINDBUFFER,BindBuffer);auto data=FN(BUFFERDATA,BufferData);
 auto update=FN(BUFFERSUBDATA,BufferSubData);
 bind(GL_ARRAY_BUFFER,buffers[0]);
 float v[]={-.95f,-.94f,-.05f,-.94f,-.5f,-.06f,.05f,-.94f,.95f,-.94f,.5f,-.06f};
 data(GL_ARRAY_BUFFER,sizeof v,v,GL_STATIC_DRAW);
 FN(VERTEXATTRIBPOINTER,VertexAttribPointer)(0,2,GL_FLOAT,0,0,nullptr);
 FN(ENABLEVERTEXATTRIBARRAY,EnableVertexAttribArray)(0);
 glViewport(0,0,96,96);E target=GL_ELEMENT_ARRAY_BUFFER;
 bind(target,buffers[1]);
 U marker=bytes==1?255:bytes==2?65535:~0u;
 U raw[]={8,0,1,2,3,4,5,7,3,4,5,7,7,6,7,8,1,2,3,4,5,6,marker-2,marker-1,marker};
 unsigned char packed[sizeof raw]={};
 for(int j=0;j<25;j++)memcpy(packed+j*bytes,raw+j,bytes);
 data(target,25*bytes,packed,GL_DYNAMIC_DRAW);ok("upload");
 auto at=[&](int i){return (const void*)uintptr_t(i*bytes);};
 string ver=core?"#version 150 core\n":"#version 150 compatibility\n";
 U programId=program(ver+"in vec2 pos;out vec3 tint;void main(){gl_Position=vec4(pos.x,pos.y+float(gl_InstanceID),0,1);"
    "tint=vec3(gl_VertexID<3?1.0:0.0,gl_VertexID>=3&&gl_VertexID<6?1.0:0.0,float(gl_InstanceID));}",
    ver+"in vec3 tint;out vec4 color;void main(){color=vec4(tint,1);}");
 auto base=FN(DRAWELEMENTSBASEVERTEX,DrawElementsBaseVertex);
 auto range=FN(DRAWRANGEELEMENTSBASEVERTEX,DrawRangeElementsBaseVertex);
 auto many=FN(MULTIDRAWELEMENTSBASEVERTEX,MultiDrawElementsBaseVertex);
 auto inst=FN(DRAWELEMENTSINSTANCEDBASEVERTEX,DrawElementsInstancedBaseVertex);
 auto restart=FN(PRIMITIVERESTARTINDEX,PrimitiveRestartIndex);
 int checks=0;
 auto verify=[&](const char* stage,int mask){
    printf("%s mask=%d\n",stage,mask);ok(stage);
    for(int j=0;j<4;j++){
        bool lit=mask&(1<<j);
        pixel(j%2?72:24,j>=2?68:20,lit&&!(j%2)?255:0,lit&&j%2?255:0,lit&&j>=2?255:0);
        ++checks;
    }
    zero4();
 };
 zero4();E tri=GL_TRIANGLES,strip=GL_TRIANGLE_STRIP;
 if(!cut){
    glDrawElements(tri,6,t,at(1));verify("simple",3);
    auto before=counters5();
    for(int i=0;i<12;i++)glDrawElements(tri,6,t,at(1));
    auto after=counters5();
    require(after.draws-before.draws==12&&after.reads==before.reads&&after.copies==before.copies&&
        after.compiled==before.compiled&&after.uploads==before.uploads,"unchanged draws");
    verify("cached",3);
    base(tri,3,t,at(1),3);verify("positive",2);
    range(tri,3,5,3,t,at(4),-3);verify("negative",1);
    FN(DRAWRANGEELEMENTS,DrawRangeElements)(tri,3,5,3,t,at(4));verify("range",2);
    inst(tri,3,t,at(4),2,-3);verify("instances",5);
    FN(DRAWELEMENTSINSTANCED,DrawElementsInstanced)(tri,6,t,at(1),2);verify("inst plain",15);
    I n[]={3,0,3},bases[]={-3,0,3},first[]={0,0,3};
    const void* p[]={at(4),at(0),at(1)};
    many(tri,n,t,p,3,bases);verify("multi base",3);
    FN(MULTIDRAWELEMENTS,MultiDrawElements)(tri,n,t,p,3);verify("multi",3);
    FN(MULTIDRAWARRAYS,MultiDrawArrays)(tri,first,n,3);verify("arrays",3);
    update(target,bytes,3*bytes,packed+4*bytes);
    glDrawElements(tri,3,t,at(1));verify("update",2);
    FN(COPYBUFFERSUBDATA,CopyBufferSubData)(target,target,8*bytes,bytes,3*bytes);
    base(tri,3,t,at(1),-3);verify("copy before map",1);
    auto ptr=FN(MAPBUFFERRANGE,MapBufferRange)(target,bytes,3*bytes,GL_MAP_WRITE_BIT);
    require(ptr!=nullptr,"map");memcpy(ptr,packed+bytes,3*bytes);require(FN(UNMAPBUFFER,UnmapBuffer)(target),"unmap");
    glDrawElements(tri,3,t,at(1));verify("mapped",1);
    FN(COPYBUFFERSUBDATA,CopyBufferSubData)(target,target,4*bytes,bytes,3*bytes);
    glDrawElements(tri,3,t,at(1));verify("copy after map",2);
    auto partial=FN(MAPBUFFERRANGE,MapBufferRange)(target,bytes,3*bytes,
        GL_MAP_WRITE_BIT|GL_MAP_FLUSH_EXPLICIT_BIT|GL_MAP_INVALIDATE_RANGE_BIT);
    require(partial!=nullptr,"partial");memcpy(partial,packed+bytes,3*bytes);
    FN(FLUSHMAPPEDBUFFERRANGE,FlushMappedBufferRange)(target,0,3*bytes);
    require(FN(UNMAPBUFFER,UnmapBuffer)(target),"unmap explicit");
    U q=0;FN(GENQUERIES,GenQueries)(1,&q);FN(BEGINQUERY,BeginQuery)(GL_PRIMITIVES_GENERATED,q);
    glDrawElements(tri,3,t,at(1));FN(ENDQUERY,EndQuery)(GL_PRIMITIVES_GENERATED);
    U value=0;FN(GETQUERYOBJECTUIV,GetQueryObjectuiv)(q,GL_QUERY_RESULT,&value);
    require(value==1,"one primitive");FN(DELETEQUERIES,DeleteQueries)(1,&q);
    verify("flushed and queried",1);
    range(tri,4,2,3,t,at(1),0);require(glGetError()==GL_INVALID_VALUE,"range invalid");
    inst(tri,3,t,at(1),-1,0);require(glGetError()==GL_INVALID_VALUE,"negative instances");
    base(tri,3,GL_BYTE,at(1),0);require(glGetError()==GL_INVALID_ENUM,"signed");
    inst(tri,3,t,at(1),0,0);verify("zero",0);
 }else{
    glEnable(GL_PRIMITIVE_RESTART);restart(7);
    inst(strip,5,t,at(7),2,-3);verify("leading trailing restart",5);
    restart(99);U k=99;update(target,11*bytes,bytes,&k);update(target,12*bytes,bytes,&k);
    base(strip,8,t,at(8),-3);verify("adjacent cuts",3);
    base(tri,8,t,at(8),-3);verify("list cuts",3);
    restart(marker);update(target,11*bytes,bytes,&marker);update(target,12*bytes,bytes,&marker);
    base(strip,8,t,at(8),-3);verify("fixed cuts",3);
    glDisable(GL_PRIMITIVE_RESTART);
    if(bytes<=2){base(strip,3,t,at(22),2-int(marker));verify("maximum as data",1);}
    glEnable(GL_PRIMITIVE_RESTART);restart(7);
    base(strip,3,t,at(4),-3);verify("restart non-overlap",1);
    glDisable(GL_PRIMITIVE_RESTART);
    base(strip,3,t,at(4),-3);verify("disabled",1);
 }
 drop(programId);FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);FN(DELETEBUFFERS,DeleteBuffers)(2,buffers);
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS indices163 %s checks=%d\n",argv[1],checks);
}
