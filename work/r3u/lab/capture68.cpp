#define INCLUDE64
#include "feature63.cpp"
#undef main
int main(int argc,char** argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;require(argc>1&&wglMakeCurrent(w.dc,w.rc),"activate");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"dx");setup();
 string kind=argv[1];E mode=kind=="point"?GL_POINTS:kind=="line"?GL_LINES:GL_TRIANGLES;
 bool mixed=argc>2&&string(argv[2])=="integer",instanced=argc>3;
 bool indexed=argc>4,gs=argc>5;int count=mode==GL_LINES?2:3;
 string fields=mixed?"flat out ivec2 a;flat out uvec2 b;":"out vec2 a;out vec2 b;";
 string fill=mixed?"a=ivec2(int(0x80000001u),-12345-j);b=uvec2(0xffffffffu,0x81000001u+uint(j));":"a=vec2(-1.,float(j));b=vec2(2.,3.);";
 U program=FN(CREATEPROGRAM,CreateProgram)();
 auto add=[&](E t,string s){U h=shader(t,"#version 150\n"+s);FN(ATTACHSHADER,AttachShader)(program,h);FN(DELETESHADER,DeleteShader)(h);};
 add(GL_VERTEX_SHADER,"in vec2 pos;"+(gs?string():fields)+"void main(){gl_Position=vec4(pos,0.,1.);int j=gl_VertexID+10*gl_InstanceID;"+(gs?string():fill)+"}");
 if(gs){
    string shape=mode==GL_LINES?"line_strip":mode==GL_POINTS?"points":"triangle_strip";
    add(GL_GEOMETRY_SHADER,"layout(triangles) in;layout("+shape+",max_vertices=3) out;"+fields+"void main(){for(int j=0;j<"+std::to_string(count)+";j++){gl_Position=gl_in[j].gl_Position;"+fill+"EmitVertex();}EndPrimitive();}");
 }
 add(GL_FRAGMENT_SHADER,"out vec4 c;void main(){c=vec4(1.);}");
 const char* names[]={"a","b"};FN(BINDATTRIBLOCATION,BindAttribLocation)(program,0,"pos");
 FN(TRANSFORMFEEDBACKVARYINGS,TransformFeedbackVaryings)(program,2,names,GL_INTERLEAVED_ATTRIBS);
 FN(LINKPROGRAM,LinkProgram)(program);I linked=0;FN(GETPROGRAMIV,GetProgramiv)(program,GL_LINK_STATUS,&linked);
 if(!linked){char msg[2048]={};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(program,2048,nullptr,msg);puts(msg);}
 require(linked,"link");FN(USEPROGRAM,UseProgram)(program);
 for(int i=0;i<2;i++){
    char name[8]={};I len=0,size=0;E type=0;
    FN(GETTRANSFORMFEEDBACKVARYING,GetTransformFeedbackVarying)(program,i,8,&len,&size,&type,name);
    require(len==1&&size==1&&name[0]==names[i][0]&&type==(mixed?(i?GL_UNSIGNED_INT_VEC2:GL_INT_VEC2):GL_FLOAT_VEC2),"type reflection");
 }
 U buf[2];FN(GENBUFFERS,GenBuffers)(2,buf);
 auto bind=FN(BINDBUFFER,BindBuffer);auto store=FN(BUFFERDATA,BufferData);
 GLushort idx[]={2,0,1};if(indexed){bind(GL_ELEMENT_ARRAY_BUFFER,buf[1]);store(GL_ELEMENT_ARRAY_BUFFER,sizeof idx,idx,GL_STATIC_DRAW);}
 U data[26];std::fill(data,data+26,0xdeadbeefu);E target=GL_TRANSFORM_FEEDBACK_BUFFER;
 bind(target,buf[0]);store(target,sizeof data,data,GL_DYNAMIC_COPY);
 FN(BINDBUFFERRANGE,BindBufferRange)(target,0,buf[0],4,96);ok("setup");
 FN(BEGINTRANSFORMFEEDBACK,BeginTransformFeedback)(mode);ok("begin");
 int instances=instanced?2:1;
 if(gs)draw5();
 else if(indexed)FN(DRAWELEMENTSINSTANCED,DrawElementsInstanced)(mode,count,GL_UNSIGNED_SHORT,nullptr,instances);
 else if(instanced)FN(DRAWARRAYSINSTANCED,DrawArraysInstanced)(mode,0,count,instances);
 else glDrawArrays(mode,0,count);
 ok("draw");FN(ENDTRANSFORMFEEDBACK,EndTransformFeedback)();ok("end");
 FN(GETBUFFERSUBDATA,GetBufferSubData)(target,0,sizeof data,data);ok("read");
 int vertices=count*(gs?1:instances);
 for(int i=0;i<vertices;i++){
    U j=gs?i:10*(i/count)+(indexed?idx[i%count]:i%count);
    U want[]={0x80000001u,U(-12345)-j,0xffffffffu,0x81000001u+j};F floats[]={-1.f,F(j),2.f,3.f};
    auto got=data+1+4*i;printf("%d %08x %08x %08x %08x\n",i,got[0],got[1],got[2],got[3]);
    require(!memcmp(got,mixed?(void*)want:(void*)floats,16),"captured components");
 }
 require(data[0]==0xdeadbeefu,"prefix");for(int i=1+4*vertices;i<26;i++)require(data[i]==0xdeadbeefu,"suffix");
 puts("PASS capture68");
}
