#define INCLUDE64
#include "feature63.cpp"
#undef main
#include "render64.hpp"
static void expect65(E code){
 E got=glGetError();if(got!=code)printf("expected=0x%x actual=0x%x\n",code,got);
 require(got==code,"error code");ok("single error");
}
static void feedback65(const string& m){
 U p=FN(CREATEPROGRAM,CreateProgram)();auto set=FN(TRANSFORMFEEDBACKVARYINGS,TransformFeedbackVaryings);
 const char* label="value";auto mode=GL_SEPARATE_ATTRIBS;
 U v=shader(GL_VERTEX_SHADER,"#version 150\nin vec2 pos;out vec2 value;void main(){value=pos;gl_Position=vec4(pos,0.,1.);}");
 U f=shader(GL_FRAGMENT_SHADER,"#version 150\nout vec4 col;void main(){col=vec4(1.);}");
 for(auto x:{v,f})FN(ATTACHSHADER,AttachShader)(p,x);
 FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");
 if(m=="glTransformFeedbackVaryings"){
   set(p,1,&label,0);expect65(GL_INVALID_ENUM);set(p,-1,&label,mode);expect65(GL_INVALID_VALUE);
 }
 set(p,1,&label,mode);FN(LINKPROGRAM,LinkProgram)(p);
 auto query=FN(GETPROGRAMIV,GetProgramiv);I n=0;query(p,GL_LINK_STATUS,&n);require(n,"feedback link");
 FN(USEPROGRAM,UseProgram)(p);ok("retain linked program for deferred delete");
 if(m=="glTransformFeedbackVaryings"){
   query(p,GL_TRANSFORM_FEEDBACK_BUFFER_MODE,&n);require(n==mode,"separate mode");
   query(p,GL_TRANSFORM_FEEDBACK_VARYINGS,&n);require(n==1,"count");
 }else if(m=="glGetTransformFeedbackVarying"){
   auto get=FN(GETTRANSFORMFEEDBACKVARYING,GetTransformFeedbackVarying);
   char buf[4]={0,0,0,33};E type=0;I size=-1;
   get(p,0,3,&n,&size,&type,buf);require(n==2&&size==1&&type==GL_FLOAT_VEC2&&string(buf)=="va"&&buf[3]==33,"bounded name");
   get(p,1,3,&n,&size,&type,buf);expect65(GL_INVALID_VALUE);
 }else{
   auto begin=FN(BEGINTRANSFORMFEEDBACK,BeginTransformFeedback);auto end=FN(ENDTRANSFORMFEEDBACK,EndTransformFeedback);
   U b=0;F init[8]={41,0,0,0,0,0,0,42},out[8]={};
   FN(GENBUFFERS,GenBuffers)(1,&b);FN(BINDBUFFER,BindBuffer)(GL_TRANSFORM_FEEDBACK_BUFFER,b);
   FN(BUFFERDATA,BufferData)(GL_TRANSFORM_FEEDBACK_BUFFER,32,init,GL_DYNAMIC_COPY);
   FN(BINDBUFFERRANGE,BindBufferRange)(GL_TRANSFORM_FEEDBACK_BUFFER,0,b,4,24);
   FN(USEPROGRAM,UseProgram)(p);
   if(m=="glBeginTransformFeedback"){
     begin(GL_TRIANGLE_STRIP);expect65(GL_INVALID_ENUM);begin(GL_TRIANGLES);begin(GL_TRIANGLES);expect65(GL_INVALID_OPERATION);
   }else{require(m=="glEndTransformFeedback","TF target");end();expect65(GL_INVALID_OPERATION);begin(GL_TRIANGLES);}
   draw5();end();ok("capture");FN(GETBUFFERSUBDATA,GetBufferSubData)(GL_TRANSFORM_FEEDBACK_BUFFER,0,32,out);
   F expected[]={41,-1,-1,3,-1,-1,3,42};require(!memcmp(out,expected,32),"range and sentinels");
   if(m=="glEndTransformFeedback"){begin(GL_TRIANGLES);end();ok("restart capture");}
   FN(DELETEBUFFERS,DeleteBuffers)(1,&b);
 }
 for(auto x:{v,f})FN(DELETESHADER,DeleteShader)(x);drop(p);
}
static void blocks65(const string& m){
 const E t=GL_UNIFORM_BUFFER;
 auto range=FN(BINDBUFFERRANGE,BindBufferRange);
 auto base=FN(BINDBUFFERBASE,BindBufferBase);
 U buf=0;FN(GENBUFFERS,GenBuffers)(1,&buf);FN(BINDBUFFER,BindBuffer)(t,buf);
 F words[]={.5,.25,1,1, .125,.25,.5,1, .25,.75,.5,1};
 FN(BUFFERDATA,BufferData)(t,sizeof words,words,GL_DYNAMIC_DRAW);
 I n=-1;GLint64 q=-1;char s[32]={};
 auto q64=FN(GETINTEGER64I_V,GetInteger64i_v);
 if(m=="glBindBufferRange"){
    range(t,3,buf,2,16);expect65(GL_INVALID_VALUE);range(t,3,buf,16,32);
    q64(GL_UNIFORM_BUFFER_START,3,&q);require(q==16,"start");q64(GL_UNIFORM_BUFFER_SIZE,3,&q);require(q==32,"size");
 }else if(m=="glBindBufferBase"){
    base(t,2,buf);glGetIntegerv(GL_UNIFORM_BUFFER_BINDING,&n);require(U(n)==buf,"generic");
    q64(GL_UNIFORM_BUFFER_BINDING,2,&q);require(q==buf,"indexed");base(t,2,0);q64(GL_UNIFORM_BUFFER_BINDING,2,&q);require(!q,"unbind");
 }else if(m=="glGetInteger64i_v"){
    range(t,0,buf,16,32);q64(GL_UNIFORM_BUFFER_SIZE,0,&q);require(q==32,"size64");q64(GL_UNIFORM_BUFFER_SIZE,999,&q);expect65(GL_INVALID_VALUE);require(q==32,"preserve invalid");
 }else{
    U p=program(v4,"#version 150\nlayout(std140) uniform Theme {vec4 bias;vec4 tint;};out vec4 c;void main(){c=tint+bias;}");
    auto bi=FN(GETUNIFORMBLOCKINDEX,GetUniformBlockIndex);auto block=bi(p,"Theme");require(block!=GL_INVALID_INDEX,"block");
    const char* names[]={"tint","bias","missing"};U ids[3]={};FN(GETUNIFORMINDICES,GetUniformIndices)(p,3,names,ids);
    auto get=FN(GETACTIVEUNIFORMBLOCKIV,GetActiveUniformBlockiv);
    if(m=="glGetUniformBlockIndex"){require(bi(p,"theme")==GL_INVALID_INDEX&&bi(p,"Theme")==block,"case sensitive lookup");}
    else if(m=="glGetUniformIndices"){require(ids[0]!=ids[1]&&ids[0]!=GL_INVALID_INDEX&&ids[1]!=GL_INVALID_INDEX&&ids[2]==GL_INVALID_INDEX,"ordered IDs");}
    else if(m=="glGetActiveUniformName"){FN(GETACTIVEUNIFORMNAME,GetActiveUniformName)(p,ids[0],3,&n,s);require(n==2&&string(s)=="ti","bounded name");}
    else if(m=="glGetActiveUniformsiv"){
      I pos[2]={};auto read=FN(GETACTIVEUNIFORMSIV,GetActiveUniformsiv);
      read(p,2,ids,GL_UNIFORM_OFFSET,pos);require(pos[0]==16&&pos[1]==0,"ordered offsets");read(p,1,ids+2,GL_UNIFORM_OFFSET,pos);expect65(GL_INVALID_VALUE);
    }else if(m=="glGetActiveUniformBlockName"){FN(GETACTIVEUNIFORMBLOCKNAME,GetActiveUniformBlockName)(p,block,32,&n,s);require(n==5&&string(s)=="Theme","name");}
    else if(m=="glGetActiveUniformBlockiv"){get(p,block,GL_UNIFORM_BLOCK_DATA_SIZE,&n);require(n==32,"block size");get(p,block,GL_UNIFORM_BLOCK_ACTIVE_UNIFORMS,&n);require(n==2,"active fields");}
    else{
      require(m=="glUniformBlockBinding","UBO target");auto bind=FN(UNIFORMBLOCKBINDING,UniformBlockBinding);
      bind(p,block,999);expect65(GL_INVALID_VALUE);range(t,3,buf,16,32);bind(p,block,3);
      get(p,block,GL_UNIFORM_BLOCK_BINDING,&n);require(n==3,"binding");zero4();draw5();pixel(35,46,96,255,255);
    }
    drop(p);
 }
 FN(DELETEBUFFERS,DeleteBuffers)(1,&buf);
}
#include "unit_images65.hpp"
static void check65(const string& m){
#include "unit65.inc"
 if(m=="glVertexAttribIPointer"){
    auto set=FN(VERTEXATTRIBIPOINTER,VertexAttribIPointer);I k=0;
    set(2,2,GL_FLOAT,0,nullptr);expect65(GL_INVALID_ENUM);
    set(2,2,GL_SHORT,4,nullptr);auto q=FN(GETVERTEXATTRIBIIV,GetVertexAttribIiv);
    q(2,GL_VERTEX_ATTRIB_ARRAY_INTEGER,&k);require(k==1,"integer delivery");q(2,GL_VERTEX_ATTRIB_ARRAY_STRIDE,&k);require(k==4,"stride");
 }else if(m=="glGetVertexAttribIiv"){
    I k[4]={};FN(VERTEXATTRIBI2I,VertexAttribI2i)(2,-12,34);auto get=FN(GETVERTEXATTRIBIIV,GetVertexAttribIiv);
    get(2,GL_CURRENT_VERTEX_ATTRIB,k);require(k[0]==-12&&k[1]==34&&!k[2]&&k[3]==1,"signed readback");get(999,GL_CURRENT_VERTEX_ATTRIB,k);expect65(GL_INVALID_VALUE);
 }else if(m=="glGetVertexAttribIuiv"){
    U k[4]={};FN(VERTEXATTRIBI1UI,VertexAttribI1ui)(2,0x80000000u);auto get=FN(GETVERTEXATTRIBIUIV,GetVertexAttribIuiv);
    get(2,GL_CURRENT_VERTEX_ATTRIB,k);require(k[0]==0x80000000u&&!k[1]&&!k[2]&&k[3]==1,"high bit");get(999,GL_CURRENT_VERTEX_ATTRIB,k);expect65(GL_INVALID_VALUE);
 }else if(m=="glGetUniformuiv"){
    U p=program(v4,"#version 150\nuniform uvec2 a;out vec4 c;void main(){c=vec4(vec2(a),0.,1.);}");
    I loc=location5(p,"a");U val[3]={0,0,77};FN(UNIFORM2UI,Uniform2ui)(loc,17,82);
    FN(GETUNIFORMUIV,GetUniformuiv)(p,loc,val);require(val[0]==17&&val[1]==82&&val[2]==77,"uniform sentinel");drop(p);
 }else if(m.find("TransformFeedback")!=string::npos)feedback65(m);
 else if(m.find("Uniform")!=string::npos||m.find("glBindBuffer")==0||m=="glGetInteger64i_v")blocks65(m);
 else if(m=="glColorMaski"||m=="glGetBooleani_v"||m=="glGetIntegeri_v"){
    FN(COLORMASKI,ColorMaski)(0,0,1,1,0);
    if(m=="glColorMaski"){glClearColor(1,1,1,1);glClear(GL_COLOR_BUFFER_BIT);glColorMask(1,1,1,1);zero4();
       FN(COLORMASKI,ColorMaski)(0,0,1,1,0);glClearColor(1,1,1,1);glClear(GL_COLOR_BUFFER_BIT);pixel(5,10,0,255,255);}
    else if(m=="glGetBooleani_v"){GLboolean v[4]={};FN(GETBOOLEANI_V,GetBooleani_v)(GL_COLOR_WRITEMASK,0,v);require(!v[0]&&v[1]&&v[2]&&!v[3],"boolean mask");}
    else{I v[4]={};FN(GETINTEGERI_V,GetIntegeri_v)(GL_COLOR_WRITEMASK,0,v);require(!v[0]&&v[1]==1&&v[2]==1&&!v[3],"int mask");}
 }else if(m=="glEnablei"||m=="glDisablei"||m=="glIsEnabledi"){
    auto on=FN(ENABLEI,Enablei);auto off=FN(DISABLEI,Disablei);auto get=FN(ISENABLEDI,IsEnabledi);
    if(m=="glEnablei"){on(GL_BLEND,1);require(get(GL_BLEND,1)&&!get(GL_BLEND,0),"indexed enable");on(GL_BLEND,999);expect65(GL_INVALID_VALUE);}
    if(m=="glDisablei"){glEnable(GL_BLEND);off(GL_BLEND,1);require(get(GL_BLEND,0)&&!get(GL_BLEND,1),"indexed disable");off(GL_DEPTH_TEST,0);expect65(GL_INVALID_ENUM);}
    if(m=="glIsEnabledi"){require(!get(GL_BLEND,0),"initial blend");on(GL_BLEND,0);require(get(GL_BLEND,0)&&glIsEnabled(GL_BLEND),"state 0");get(GL_BLEND,999);expect65(GL_INVALID_VALUE);}
 }else if(m=="glPrimitiveRestartIndex"){
    for(U i:{0u,65535u,17u}){I k=-1;FN(PRIMITIVERESTARTINDEX,PrimitiveRestartIndex)(i);glGetIntegerv(GL_PRIMITIVE_RESTART_INDEX,&k);require(U(k)==i,"restart index");}
 }else if(m=="glProvokingVertex"){
    auto set=FN(PROVOKINGVERTEX,ProvokingVertex);I k=0;set(GL_FIRST_VERTEX_CONVENTION);set(0);expect65(GL_INVALID_ENUM);
    glGetIntegerv(GL_PROVOKING_VERTEX,&k);require(k==GL_FIRST_VERTEX_CONVENTION,"convention retained");
 }else image65(m);
}
int main(int argc,char** argv){
 SetErrorMode(3);setbuf(stdout,nullptr);require(argc==2,"target");Window w;require(wglMakeCurrent(w.dc,w.rc),"context");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(addr(argv[1])!=nullptr,"target entry");
 printf("arch=%zu gl=%s target=%s\n",8*sizeof(void*),glGetString(GL_VERSION),argv[1]);
 setup();ok("setup");check65(argv[1]);glFinish();ok("end");printf("PASS %s\n",argv[1]);
}
