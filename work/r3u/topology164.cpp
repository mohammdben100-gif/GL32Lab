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
 bool fan=mode[0]=='f';int bytes=mode.back()-'0';
 E shape=fan?GL_TRIANGLE_FAN:GL_LINE_LOOP;
 E ty=bytes==1?GL_UNSIGNED_BYTE:bytes==2?GL_UNSIGNED_SHORT:GL_UNSIGNED_INT;
 U vao;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 U b[2];FN(GENBUFFERS,GenBuffers)(2,b);
 auto bind=FN(BINDBUFFER,BindBuffer);auto data=FN(BUFFERDATA,BufferData);
 bind(GL_ARRAY_BUFFER,b[0]);
 float h=35.5f/48.0f;float verts[]={0,0,-h,-h,h,-h,h,h,-h,h,0,0,0,0};
 data(GL_ARRAY_BUFFER,sizeof verts,verts,GL_STATIC_DRAW);
 FN(VERTEXATTRIBPOINTER,VertexAttribPointer)(0,2,GL_FLOAT,0,0,nullptr);
 FN(ENABLEVERTEXATTRIBARRAY,EnableVertexAttribArray)(0);glViewport(0,0,96,96);
 E target=GL_ELEMENT_ARRAY_BUFFER;
 U ids[]={0,0,1,2,3,3,4,5,6,99,3,4,5,99,99,3,5,6,99};
 unsigned char packed[sizeof ids]={};
 if(bytes){
    bind(target,b[1]);for(int j=0;j<19;j++)memcpy(packed+j*bytes,ids+j,bytes);
    data(target,19*bytes,packed,GL_DYNAMIC_DRAW);
 }
 string ver=core?"#version 150 core\n":"#version 150 compatibility\n";
 U p=program(ver+"in vec2 pos;out vec3 tint;void main(){gl_Position=vec4(pos,0,1);"
    "tint=gl_VertexID>=1&&gl_VertexID<=4?vec3(0,1,float(gl_InstanceID)):vec3(1,0,0);}",
    ver+"in vec3 tint;out vec4 color;void main(){color=vec4(tint,1);}");
 int checks=0;U q;FN(GENQUERIES,GenQueries)(1,&q);
 auto inst=FN(DRAWELEMENTSINSTANCEDBASEVERTEX,DrawElementsInstancedBaseVertex);
 auto test=[&](int at,int count,int base,int copies,bool split,bool query){
    printf("at=%d count=%d base=%d instances=%d split=%d query=%d\n",at,count,base,copies,int(split),int(query));
    zero4();if(query)FN(BEGINQUERY,BeginQuery)(GL_PRIMITIVES_GENERATED,q);
    if(bytes)inst(shape,count,ty,(const void*)uintptr_t(at*bytes),copies,base);
    else FN(DRAWARRAYSINSTANCED,DrawArraysInstanced)(shape,1,count,copies);
    ok("shape draw");
    if(query){
        FN(ENDQUERY,EndQuery)(GL_PRIMITIVES_GENERATED);U raw=0;
        FN(GETQUERYOBJECTUIV,GetQueryObjectuiv)(q,GL_QUERY_RESULT,&raw);ok("count");
        U expected=count<2?0:U((fan?2:split?6:4)*copies);
        printf("primitives=%u expected=%u\n",raw,expected);require(raw==expected,"primitive count");
    }
    auto point=[&](int x,int y,bool lit){
        lit=lit&&count>1;pixel(x,y,0,lit?255:0,lit&&copies>1?255:0);++checks;
    };
    point(35,58,fan);point(63,32,fan);point(5,5,false);
    if(!fan){point(12,40,true);point(83,39,true);point(40,12,true);point(40,83,true);}
 };
 test(1,4,1,1,false,false);
 auto first=counters5();
 test(1,4,1,2,false,false);
 auto second=counters5();
 require(second.copies==first.copies&&second.compiled==first.compiled&&second.uploads==first.uploads,"steady");
 test(1,4,1,1,false,true);test(1,1,1,1,false,true);
 if(bytes){
    test(5,4,-2,2,false,true);
    glEnable(GL_PRIMITIVE_RESTART);FN(PRIMITIVERESTARTINDEX,PrimitiveRestartIndex)(99);
    test(9,10,-2,2,true,true);
    glDisable(GL_PRIMITIVE_RESTART);
    FN(BUFFERSUBDATA,BufferSubData)(target,bytes,4*bytes,packed+5*bytes);
    test(1,4,-2,1,false,false);
 }
 FN(DELETEQUERIES,DeleteQueries)(1,&q);drop(p);FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);FN(DELETEBUFFERS,DeleteBuffers)(2,b);
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS topology164 %s checks=%d\n",argv[1],checks);
}
