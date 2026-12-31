static void blocksTest(){
 U b;FN(GENBUFFERS,GenBuffers)(1,&b);FN(BINDBUFFER,BindBuffer)(GL_UNIFORM_BUFFER,b);
 F values[]={0,0,0,0,.25,.5,.75,1};FN(BUFFERDATA,BufferData)(GL_UNIFORM_BUFFER,sizeof values,values,GL_DYNAMIC_DRAW);
 FN(BINDBUFFERRANGE,BindBufferRange)(GL_UNIFORM_BUFFER,2,b,16,16);ok("range");
 GLint64 q=-1;FN(GETINTEGER64I_V,GetInteger64i_v)(GL_UNIFORM_BUFFER_START,2,&q);require(q==16,"start");I n=-1;
 FN(GETINTEGERI_V,GetIntegeri_v)(GL_UNIFORM_BUFFER_BINDING,2,&n);require(U(n)==b,"indexed binding");
 auto p=program(v4,"#version 150 core\nlayout(std140) uniform Palette {vec4 tint;};out vec4 pixel;void main(){pixel=tint;}");
 auto i=FN(GETUNIFORMBLOCKINDEX,GetUniformBlockIndex)(p,"Palette");require(i!=GL_INVALID_INDEX,"Palette");
 require(FN(GETUNIFORMBLOCKINDEX,GetUniformBlockIndex)(p,"Absent")==GL_INVALID_INDEX,"absent");
 FN(UNIFORMBLOCKBINDING,UniformBlockBinding)(p,i,2);
 FN(GETACTIVEUNIFORMBLOCKIV,GetActiveUniformBlockiv)(p,i,GL_UNIFORM_BLOCK_DATA_SIZE,&n);require(n==16,"block bytes");
 char name[40]={};I written=0;
 FN(GETACTIVEUNIFORMBLOCKNAME,GetActiveUniformBlockName)(p,i,40,&written,name);require(string(name)=="Palette"&&written==7,"block name");
 const char* fields[]={"tint","missing"};U indices[2]={};
 FN(GETUNIFORMINDICES,GetUniformIndices)(p,2,fields,indices);require(indices[0]!=GL_INVALID_INDEX&&indices[1]==GL_INVALID_INDEX,"member indices");
 FN(GETACTIVEUNIFORMNAME,GetActiveUniformName)(p,indices[0],40,&written,name);require(string(name)=="tint"&&written==4,"member name");
 FN(GETACTIVEUNIFORMSIV,GetActiveUniformsiv)(p,1,indices,GL_UNIFORM_OFFSET,&n);require(n==0,"member offset");
 FN(GETACTIVEUNIFORMSIV,GetActiveUniformsiv)(p,1,indices,GL_UNIFORM_TYPE,&n);require(n==GL_FLOAT_VEC4,"field type");
 ok("reflection");zero4();draw5();pixel(21,31,64,128,191);
 F c[]={.75,.25,1,1};FN(BUFFERSUBDATA,BufferSubData)(GL_UNIFORM_BUFFER,16,16,c);zero4();draw5();pixel(21,31,191,64,255);
 drop(p);FN(DELETEBUFFERS,DeleteBuffers)(1,&b);
}
static void bufferTextureTest(){
 U b=0,t=0;FN(GENBUFFERS,GenBuffers)(1,&b);FN(BINDBUFFER,BindBuffer)(GL_TEXTURE_BUFFER,b);
 GLubyte a[]={0,0,0,255,34,178,90,255};FN(BUFFERDATA,BufferData)(GL_TEXTURE_BUFFER,8,a,GL_DYNAMIC_DRAW);
 glGenTextures(1,&t);glBindTexture(GL_TEXTURE_BUFFER,t);FN(TEXBUFFER,TexBuffer)(GL_TEXTURE_BUFFER,GL_RGBA8,b);ok("bind texture buffer");
 auto p=program(v4,"#version 150\nuniform samplerBuffer inputData;out vec4 result;void main(){result=texelFetch(inputData,textureSize(inputData)-1);}");
 FN(UNIFORM1I,Uniform1i)(location5(p,"inputData"),0);zero4();draw5();pixel(10,40,34,178,90);
 GLubyte v[]={130,60,33,255};FN(BUFFERSUBDATA,BufferSubData)(GL_TEXTURE_BUFFER,4,4,v);draw5();pixel(19,55,130,60,33);
 drop(p);glDeleteTextures(1,&t);FN(DELETEBUFFERS,DeleteBuffers)(1,&b);
}
static void feedbackTest(){
 auto p=FN(CREATEPROGRAM,CreateProgram)();auto vs=shader(GL_VERTEX_SHADER,"#version 150\nin vec2 pos;out vec2 captured;void main(){captured=pos;gl_Position=vec4(pos,0.,1.);}");
 auto ps=shader(GL_FRAGMENT_SHADER,"#version 150\nout vec4 color;void main(){color=vec4(1.);}");
 for(U x:{vs,ps})FN(ATTACHSHADER,AttachShader)(p,x);FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");
 const char* out="captured";FN(TRANSFORMFEEDBACKVARYINGS,TransformFeedbackVaryings)(p,1,&out,GL_INTERLEAVED_ATTRIBS);FN(LINKPROGRAM,LinkProgram)(p);
 I okLink=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&okLink);require(okLink,"stream link");
 char label[32]{};I size=0,length=0;E type=0;FN(GETTRANSFORMFEEDBACKVARYING,GetTransformFeedbackVarying)(p,0,32,&length,&size,&type,label);
 require(size==1&&length==8&&type==GL_FLOAT_VEC2&&string(label)==out,"capture reflection");
 U b=0;FN(GENBUFFERS,GenBuffers)(1,&b);FN(BINDBUFFER,BindBuffer)(GL_TRANSFORM_FEEDBACK_BUFFER,b);
 FN(BUFFERDATA,BufferData)(GL_TRANSFORM_FEEDBACK_BUFFER,24,nullptr,GL_DYNAMIC_COPY);
 FN(BINDBUFFERBASE,BindBufferBase)(GL_TRANSFORM_FEEDBACK_BUFFER,0,b);FN(USEPROGRAM,UseProgram)(p);
 zero4();glEnable(GL_RASTERIZER_DISCARD);FN(BEGINTRANSFORMFEEDBACK,BeginTransformFeedback)(GL_TRIANGLES);draw5();
 FN(ENDTRANSFORMFEEDBACK,EndTransformFeedback)();glDisable(GL_RASTERIZER_DISCARD);pixel(16,17,0,0,0);
 F result[6]={},expected[]={-1,-1,3,-1,-1,3};FN(GETBUFFERSUBDATA,GetBufferSubData)(GL_TRANSFORM_FEEDBACK_BUFFER,0,24,result);
 require(!memcmp(result,expected,24),"captured vertex bytes");
 FN(ENDTRANSFORMFEEDBACK,EndTransformFeedback)();require(glGetError()==GL_INVALID_OPERATION,"duplicate end");
 for(U x:{vs,ps})FN(DELETESHADER,DeleteShader)(x);FN(DELETEBUFFERS,DeleteBuffers)(1,&b);drop(p);
}
