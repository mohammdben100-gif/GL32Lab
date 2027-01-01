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
 int checks=0,pixels=0;
 auto check=[&](bool v,const char* key){if(!v)printf("check=%d key=%s\n",checks,key);require(v,key);++checks;};
 auto error=[&](E e){E v=glGetError();if(e!=v)printf("error=%04x expect=%04x\n",v,e);check(v==e&&glGetError()==0,"error");};
 U vao;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);setup();
 if(mode=="map"||mode=="mapped"){
    auto bind=FN(BINDBUFFER,BindBuffer);auto map=FN(MAPBUFFER,MapBuffer);auto end=FN(UNMAPBUFFER,UnmapBuffer);
    auto get=FN(GETBUFFERPARAMETERIV,GetBufferParameteriv);auto ptr=FN(GETBUFFERPOINTERV,GetBufferPointerv);
    for(E t:{GL_ARRAY_BUFFER,GL_ELEMENT_ARRAY_BUFFER,GL_TEXTURE_BUFFER,GL_UNIFORM_BUFFER,GL_COPY_READ_BUFFER,GL_COPY_WRITE_BUFFER,GL_TRANSFORM_FEEDBACK_BUFFER,GL_PIXEL_PACK_BUFFER,GL_PIXEL_UNPACK_BUFFER}){
        U id;FN(GENBUFFERS,GenBuffers)(1,&id);bind(t,id);
        E other=t==GL_COPY_READ_BUFFER?GL_COPY_WRITE_BUFFER:GL_COPY_READ_BUFFER;bind(other,id);
        U data[16];for(U i=0;i<16;++i)data[i]=0xf1234567u^(i*3791u);
        FN(BUFFERDATA,BufferData)(t,sizeof(data),data,GL_DYNAMIC_DRAW);ok("data");
        auto state=[&](E key,I want){
            I v[]={-1,77};get(other,key,v);if(v[0]!=want)printf("t=%x pname=%x v=%d want=%d\n",t,key,v[0],want);
            check(v[0]==want&&v[1]==77,"state");
        };
        auto pointer=[&](void* expected){
            void* v=&data[1];ptr(other,GL_BUFFER_MAP_POINTER,&v);check(v==expected,"pointer");ok("pointer");
        };
        if(mode=="mapped"){
            check(!map(t,GL_STATIC_DRAW),"bad access");error(GL_INVALID_ENUM);pointer(nullptr);
            void* v=map(t,GL_READ_ONLY);check(v,"first");check(!map(other,GL_READ_WRITE),"double");error(GL_INVALID_OPERATION);
            pointer(v);check(end(other),"other unmap");check(!end(t),"twice");error(GL_INVALID_OPERATION);
            bind(t,0);check(!map(t,GL_READ_ONLY),"unbound");error(GL_INVALID_OPERATION);
        }else{
            for(E access:{GL_READ_ONLY,GL_WRITE_ONLY,GL_READ_WRITE,GL_READ_ONLY}){
                U* p=(U*)map(t,access);ok("map");check(p,"pointer");pointer(p);
                state(GL_BUFFER_MAPPED,GL_TRUE);state(GL_BUFFER_ACCESS,access);state(GL_BUFFER_MAP_OFFSET,0);
                state(GL_BUFFER_MAP_LENGTH,sizeof(data));state(GL_BUFFER_ACCESS_FLAGS,access==GL_READ_ONLY?1:access==GL_WRITE_ONLY?2:3);
                if(access!=GL_WRITE_ONLY)check(!memcmp(p,data,sizeof data),"contents");
                if(access==GL_WRITE_ONLY)for(U i=0;i<16;i++)p[i]=data[i]=~data[i];
                if(access==GL_READ_WRITE)p[3]=data[3]^=0xfedcba98u;
                check(end(other),"unmap");pointer(nullptr);state(GL_BUFFER_MAPPED,0);state(GL_BUFFER_ACCESS_FLAGS,0);state(GL_BUFFER_MAP_LENGTH,0);
            }
        }
        FN(DELETEBUFFERS,DeleteBuffers)(1,&id);ok("release buffer");
    }
 }else{
    auto begin=FN(BEGINCONDITIONALRENDER,BeginConditionalRender);auto end=FN(ENDCONDITIONALRENDER,EndConditionalRender);
    auto bq=FN(BEGINQUERY,BeginQuery);auto eq=FN(ENDQUERY,EndQuery);auto get=FN(GETQUERYOBJECTUIV,GetQueryObjectuiv);
    U q[4];FN(GENQUERIES,GenQueries)(4,q);
    U prog=program(v4,"#version 150\nout vec4 col;void main(){col=vec4(0,1,0,1);}");
    for(int i=0;i<2;++i){
        bq(GL_SAMPLES_PASSED,q[i]);if(i)draw5();eq(GL_SAMPLES_PASSED);ok("query");
        U count=42;get(q[i],GL_QUERY_RESULT,&count);ok("result");check(i?count>0:count==0,"count");
    }
    if(mode=="invalid"){
        end();error(GL_INVALID_OPERATION);begin(q[1],GL_ALWAYS);error(GL_INVALID_ENUM);
        begin(0,GL_QUERY_WAIT);error(GL_INVALID_VALUE);begin(q[3],GL_QUERY_WAIT);error(GL_INVALID_VALUE);
        bq(GL_PRIMITIVES_GENERATED,q[2]);eq(GL_PRIMITIVES_GENERATED);ok("wrong type");
        begin(q[2],GL_QUERY_WAIT);error(GL_INVALID_OPERATION);
        bq(GL_SAMPLES_PASSED,q[0]);begin(q[0],GL_QUERY_WAIT);error(GL_INVALID_OPERATION);eq(GL_SAMPLES_PASSED);
        begin(q[1],GL_QUERY_WAIT);ok("begin");begin(q[0],GL_QUERY_WAIT);error(GL_INVALID_OPERATION);end();ok("end");
    }else{
        E method=mode=="nowait"?GL_QUERY_NO_WAIT:mode=="region"?GL_QUERY_BY_REGION_WAIT:mode=="async"?GL_QUERY_BY_REGION_NO_WAIT:GL_QUERY_WAIT;
        for(int i:{0,1,0,1}){
            zero4();
            if(mode=="active")bq(GL_SAMPLES_PASSED,q[3]);
            begin(q[i],method);ok("begin");
            if(mode=="clear"){glClearColor(0,1,0,1);glClear(GL_COLOR_BUFFER_BIT);}else draw5();
            end();ok("end");
            if(mode=="active"){
                eq(GL_SAMPLES_PASSED);U count=31;get(q[3],GL_QUERY_RESULT,&count);ok("outer");check(i?count>0:count==0,"query interaction");
            }
            pixel(33,31,0,255*i,0);++pixels;draw5();pixel(33,31,0,255,0);++pixels;
        }
        check(pixels==8,"predicate frames");
    }
    drop(prog);FN(DELETEQUERIES,DeleteQueries)(4,q);
 }
 FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS query175 %s checks=%d pixels=%d\n",argv[1],checks,pixels);
}
