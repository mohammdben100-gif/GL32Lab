#define INCLUDE64
#include "feature63.cpp"
#undef main
int main(int argc,char**argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;require(wglMakeCurrent(w.dc,w.rc),"context");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"D3D");setup();
 bool geometry=argc>1&&string(argv[1])=="gs";
 I cap=0;glGetIntegerv(GL_MAX_TRANSFORM_FEEDBACK_INTERLEAVED_COMPONENTS,&cap);ok("cap");printf("cap=%d\n",cap);
 string names[16];const char* pointers[16];string outs,assign;
 for(int i=0;i<16;++i){
    names[i]="val"+std::to_string(i);pointers[i]=names[i].c_str();
    outs="out vec4 "+names[i]+";"+outs;
    assign+=names[i]+"=vec4(pos*"+std::to_string(i+1)+".0,"+std::to_string(i)+".0,pos.x+pos.y);";
 }
 U p=FN(CREATEPROGRAM,CreateProgram)();
 auto add=[&](E type,string source){U s=shader(type,source);FN(ATTACHSHADER,AttachShader)(p,s);FN(DELETESHADER,DeleteShader)(s);};
 add(GL_VERTEX_SHADER,"#version 150\nin vec2 pos;"+(geometry?string():outs)+"void main(){gl_Position=vec4(pos,0.,1.);"+(geometry?string():assign)+"}");
 if(geometry)add(GL_GEOMETRY_SHADER,"#version 150\nlayout(triangles) in;layout(triangle_strip,max_vertices=3) out;"+outs+"void main(){for(int j=0;j<3;j++){gl_Position=gl_in[j].gl_Position;vec2 pos=gl_Position.xy;"+assign+"EmitVertex();}EndPrimitive();}");
 add(GL_FRAGMENT_SHADER,"#version 150\nout vec4 c;void main(){c=vec4(.5,.25,.75,1.);}");
 FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");
 FN(TRANSFORMFEEDBACKVARYINGS,TransformFeedbackVaryings)(p,16,pointers,GL_INTERLEAVED_ATTRIBS);ok("varyings");
 FN(LINKPROGRAM,LinkProgram)(p);I linked=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&linked);
 if(!linked){char msg[2048]={};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,2048,nullptr,msg);puts(msg);}
 require(linked,"linked");FN(USEPROGRAM,UseProgram)(p);
 U b;FN(GENBUFFERS,GenBuffers)(1,&b);E t=GL_TRANSFORM_FEEDBACK_BUFFER;
 FN(BINDBUFFER,BindBuffer)(t,b);
 F data[386];std::fill(data,data+386,-999.f);
 FN(BUFFERDATA,BufferData)(t,sizeof data,data,GL_DYNAMIC_COPY);
 bool base=argc>2;
 if(base)FN(BINDBUFFERBASE,BindBufferBase)(t,0,b);
 else FN(BINDBUFFERRANGE,BindBufferRange)(t,0,b,4,sizeof(data)-8);
 ok("range");
 zero4();FN(BEGINTRANSFORMFEEDBACK,BeginTransformFeedback)(GL_TRIANGLES);ok("begin");
 draw5();draw5();FN(ENDTRANSFORMFEEDBACK,EndTransformFeedback)();ok("end");
 pixel(24,25,128,64,191);FN(GETBUFFERSUBDATA,GetBufferSubData)(t,0,sizeof data,data);ok("read");
 require(data[base?384:0]==-999&&data[385]==-999,"guards");
 int wrong=0;
 for(int i=0;i<6;++i)for(int j=0;j<16;++j){
    F x=i%3==1?3:-1,y=i%3==2?3:-1;F expected[]={x*(j+1),y*(j+1),F(j),x+y};
    for(int k=0;k<4;++k){F got=data[!base+i*64+4*j+k];if(got!=expected[k]&&++wrong<24)printf("vertex %d field %d component %d got %g expected %g\n",i,j,k,got,expected[k]);}
 }
 printf("mismatches=%d\n",wrong);require(!wrong,"TF values");
 FN(DELETEBUFFERS,DeleteBuffers)(1,&b);drop(p);glFinish();ok("finish");require(cap>=64,"64 components");
 printf("PASS tf67 %s 384 ordered components + guards\n",geometry?"geometry":"vertex");return 0;
}
