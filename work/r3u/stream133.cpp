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
 unsigned count=0,bad=0;
 U vao=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 setup();I source=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&source);glViewport(0,0,16,16);
 bool separate=string(argv[1]).find("separate")!=string::npos;
 U p=FN(CREATEPROGRAM,CreateProgram)();
 auto stage=[&](E t,const string& src){U s=shader(t,src);FN(ATTACHSHADER,AttachShader)(p,s);FN(DELETESHADER,DeleteShader)(s);};
 stage(GL_VERTEX_SHADER,"#version 150 core\nin vec2 pos;flat out uint serial;out float ramp;"
      "void main(){serial=0xf0230001u+uint(gl_VertexID);ramp=float(gl_VertexID+1)*0.25;gl_Position=vec4(pos,0.0,1.0);}");
 stage(GL_FRAGMENT_SHADER,"#version 150 core\nflat in uint serial;in float ramp;out vec4 c;"
      "void main(){c=vec4(float(serial-0xf0230000u)*0.25,ramp,1.0,1.0);}");
 const char* varyings[]={"serial","ramp"};
 FN(TRANSFORMFEEDBACKVARYINGS,TransformFeedbackVaryings)(p,2,varyings,separate?GL_SEPARATE_ATTRIBS:GL_INTERLEAVED_ATTRIBS);
 FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");FN(LINKPROGRAM,LinkProgram)(p);
 I good=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&good);
 if(!good){char log[2048]={};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,2047,nullptr,log);puts(log);}
 require(good,"link flat and capture");FN(USEPROGRAM,UseProgram)(p);
 const E t=GL_TRANSFORM_FEEDBACK_BUFFER;
 auto bind=FN(BINDBUFFER,BindBuffer);auto data=FN(BUFFERDATA,BufferData);
 U dst[2]{};U slots=separate?2:1;FN(GENBUFFERS,GenBuffers)(slots,dst);
 U query=0;FN(GENQUERIES,GenQueries)(1,&query);
 for(E primitive:{GL_POINTS,GL_LINES,GL_TRIANGLES})for(bool first:{false,true})for(bool discard:{false,true}){
    int n=primitive==GL_POINTS?1:primitive==GL_LINES?2:3;
    F a[]={-1,-1,3,-1,-1,3},b[]={-.875f,.0625f,.875f,.0625f},v[]={.0625f,.0625f};
    bind(GL_ARRAY_BUFFER,source);data(GL_ARRAY_BUFFER,n*2*sizeof(F),n==3?a:n==2?b:v,GL_DYNAMIC_DRAW);
    FN(PROVOKINGVERTEX,ProvokingVertex)(first?GL_FIRST_VERTEX_CONVENTION:GL_LAST_VERTEX_CONVENTION);
    E storage=strstr(argv[1],"uniform")?GL_UNIFORM_BUFFER:strstr(argv[1],"copy")?GL_COPY_WRITE_BUFFER:
              strstr(argv[1],"texture")?GL_TEXTURE_BUFFER:GL_ARRAY_BUFFER;
    U raw[2][16];memset(raw,0x5a,sizeof raw);
    for(U j=0;j<slots;++j){
        bind(storage,dst[j]);data(storage,sizeof raw[j],raw[j],GL_STREAM_READ);ok("initial data");
        if(first)FN(BINDBUFFERRANGE,BindBufferRange)(t,j,dst[j],16,n*4*(separate?1:2));
        else FN(BINDBUFFERBASE,BindBufferBase)(t,j,dst[j]);
        ok("cross-target capture");
    }
    glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);
    if(discard)glEnable(GL_RASTERIZER_DISCARD);
    auto stats=counters5();
    FN(BEGINQUERY,BeginQuery)(GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN,query);
    FN(BEGINTRANSFORMFEEDBACK,BeginTransformFeedback)(primitive);ok("begin");
    glDrawArrays(primitive,0,n);ok("draw");
    FN(ENDTRANSFORMFEEDBACK,EndTransformFeedback)();FN(ENDQUERY,EndQuery)(GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN);
    if(discard)glDisable(GL_RASTERIZER_DISCARD);
    require(counters5().reads==stats.reads,"GPU capture without CPU transfer");
    U written=0;FN(GETQUERYOBJECTUIV,GetQueryObjectuiv)(query,GL_QUERY_RESULT,&written);ok("written");
    U expect[2][16];memset(expect,0x5a,sizeof expect);
    for(int i=0;i<n;++i){
        expect[0][(first?4:0)+i*(separate?1:2)]=0xf0230001u+U(i);
        F x=(i+1)*.25f;memcpy(&expect[separate?1:0][(first?4:0)+(separate?i:1+i*2)],&x,4);
    }
    for(U j=0;j<slots;++j){bind(t,dst[j]);FN(GETBUFFERSUBDATA,GetBufferSubData)(t,0,sizeof raw[j],raw[j]);}
    unsigned char q[4]={};glReadPixels(8,8,1,1,GL_RGBA,GL_UNSIGNED_BYTE,q);ok("read");
    int red=discard?0:64*(first?1:n);
    bool correct=written==1&&!memcmp(expect,raw,sizeof raw)&&abs(int(q[0])-red)<=1&&q[2]==(discard?0:255);
    if(!correct) {printf("mode=%x first=%d discard=%d prim=%u capture=%d red=%d expected=%d\n",primitive,first,discard,written,!memcmp(expect,raw,sizeof raw),q[0],red);++bad;}
    ++count;
 }
 FN(DELETEQUERIES,DeleteQueries)(1,&query);FN(USEPROGRAM,UseProgram)(0);FN(DELETEPROGRAM,DeleteProgram)(p);
 FN(DELETEBUFFERS,DeleteBuffers)(slots,dst);FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);
 U array=U(source);FN(DELETEBUFFERS,DeleteBuffers)(1,&array);ok("release");
 require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");require(!bad&&count==12,"capture and raster");
 printf("PASS stream133 %s cases=%u\n",argv[1],count);
}
