#define INCLUDE64
#include "feature63.cpp"
#undef main
static void block65(bool layout){
 I limit=0;glGetIntegerv(GL_MAX_UNIFORM_BUFFER_BINDINGS,&limit);
 if(!layout)require(limit>=36,"UBO 36 minimum");
 const char* src=layout?
 "#version 150\nlayout(std140) uniform Palette {float bias; vec2 tones[2]; layout(row_major) mat2 matrixValue; int factor;};out vec4 c;void main(){vec2 z=matrixValue*tones[1];c=vec4(z,bias*float(factor)+tones[0].y,1.);}":
 "#version 150\nlayout(std140) uniform Palette {vec4 tint;};out vec4 c;void main(){c=tint;}";
 auto p=program(v4,src);F data[24]={.25,.5,.75,1};
 if(layout){
 data[4]=0;data[5]=.25;data[8]=.125;data[9]=.25;
 data[12]=0;data[13]=1;data[16]=4;data[17]=0;
 I f=2;memcpy(data+20,&f,4);
 const char* names[]={"tones[0]","matrixValue","factor"};U ids[3]={};
 FN(GETUNIFORMINDICES,GetUniformIndices)(p,3,names,ids);
 I result[3]={};auto read=FN(GETACTIVEUNIFORMSIV,GetActiveUniformsiv);
 read(p,3,ids,GL_UNIFORM_OFFSET,result);
 printf("indices %u %u %u offsets %d %d %d\n",ids[0],ids[1],ids[2],result[0],result[1],result[2]);
 I total=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_ACTIVE_UNIFORMS,&total);
 for(I k=0;k<total;k++){char buf[128]={};I len=0;FN(GETACTIVEUNIFORMNAME,GetActiveUniformName)(p,k,128,&len,buf);printf("%d %s\n",k,buf);}
 ok("offset lookup");require(result[0]==16&&result[1]==48&&result[2]==80,"offsets");
 read(p,3,ids,GL_UNIFORM_ARRAY_STRIDE,result);require(result[0]==16,"array stride");
 read(p,3,ids,GL_UNIFORM_MATRIX_STRIDE,result);require(result[1]==16,"matrix stride");
 read(p,3,ids,GL_UNIFORM_IS_ROW_MAJOR,result);require(result[1]==1,"row major flag");
 }
 U b;FN(GENBUFFERS,GenBuffers)(1,&b);FN(BINDBUFFER,BindBuffer)(GL_UNIFORM_BUFFER,b);
 FN(BUFFERDATA,BufferData)(GL_UNIFORM_BUFFER,sizeof data,data,GL_DYNAMIC_DRAW);
 U slot=layout?1:35;
 FN(BINDBUFFERBASE,BindBufferBase)(GL_UNIFORM_BUFFER,slot,b);
 U i=FN(GETUNIFORMBLOCKINDEX,GetUniformBlockIndex)(p,"Palette");require(i!=GL_INVALID_INDEX,"block exists");
 FN(UNIFORMBLOCKBINDING,UniformBlockBinding)(p,i,slot);
 I n=0;FN(GETACTIVEUNIFORMBLOCKIV,GetActiveUniformBlockiv)(p,i,GL_UNIFORM_BLOCK_DATA_SIZE,&n);require(n==(layout?96:16),"std140 bytes");
 ok("binding");zero4();draw5();pixel(17,25,64,128,191);
 FN(BINDBUFFERBASE,BindBufferBase)(GL_UNIFORM_BUFFER,limit,b);require(glGetError()==GL_INVALID_VALUE,"upper bound");
 drop(p);FN(DELETEBUFFERS,DeleteBuffers)(1,&b);
}
static void buffer65(){
 auto p=program(v4,"#version 150\nuniform samplerBuffer rawData;out vec4 c;void main(){c=texelFetch(rawData,textureSize(rawData)-1);}");
 FN(UNIFORM1I,Uniform1i)(location5(p,"rawData"),0);
 U b,t;FN(GENBUFFERS,GenBuffers)(1,&b);FN(BINDBUFFER,BindBuffer)(GL_TEXTURE_BUFFER,b);
 glGenTextures(1,&t);glBindTexture(GL_TEXTURE_BUFFER,t);
 for(I n:{4097,65536,65535,1,2048}){
 std::vector<GLubyte> bytes(4*n,0);GLubyte rgba[]={45,99,201,255};memcpy(&bytes[4*n-4],rgba,4);
 FN(BUFFERDATA,BufferData)(GL_TEXTURE_BUFFER,n*4,bytes.data(),GL_DYNAMIC_DRAW);
 FN(TEXBUFFER,TexBuffer)(GL_TEXTURE_BUFFER,GL_RGBA8,b);
 I width=0;glGetTexLevelParameteriv(GL_TEXTURE_BUFFER,0,GL_TEXTURE_WIDTH,&width);
 printf("size=%d query=%d\n",n,width);require(width==n,"logical width");
 zero4();draw5();pixel(50,60,45,99,201);
 GLubyte change[]={26,198,20,255};
 FN(BUFFERSUBDATA,BufferSubData)(GL_TEXTURE_BUFFER,4*n-4,4,change);
 draw5();pixel(33,20,26,198,20);
 }
 drop(p);glDeleteTextures(1,&t);FN(DELETEBUFFERS,DeleteBuffers)(1,&b);
}
static void geometry65(){
 U p=FN(CREATEPROGRAM,CreateProgram)();
 U stages[]={shader(GL_VERTEX_SHADER,v4),
 shader(GL_GEOMETRY_SHADER,"#version 150\nlayout(triangles) in;layout(triangle_strip,max_vertices=256) out;void main(){for(int i=0;i<3;i++){gl_Position=gl_in[i].gl_Position;EmitVertex();}EndPrimitive();}"),
 shader(GL_FRAGMENT_SHADER,"#version 150\nout vec4 c;void main(){c=vec4(.25,.5,.75,1.);}")};
 for(auto id:stages){FN(ATTACHSHADER,AttachShader)(p,id);FN(DELETESHADER,DeleteShader)(id);}
 FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");FN(LINKPROGRAM,LinkProgram)(p);
 I n=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&n);
 if(!n){char s[2048]={};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,sizeof s,nullptr,s);puts(s);}require(n,"GS link");
 FN(GETPROGRAMIV,GetProgramiv)(p,GL_GEOMETRY_VERTICES_OUT,&n);require(n==256,"GS vertices");
 FN(USEPROGRAM,UseProgram)(p);zero4();draw5();pixel(40,22,64,128,191);drop(p);
}
int main(int argc,char** argv){
 SetErrorMode(3);setbuf(stdout,nullptr);require(argc==2,"args");Window w;require(wglMakeCurrent(w.dc,w.rc),"context");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;string m=argv[1];printf("gl=%s\n",glGetString(GL_VERSION));setup();
 if(m=="ubo36"||m=="layout")block65(m=="layout");
 else if(m=="buffer")buffer65();
 else if(m=="gs256")geometry65();
 else if(m=="vertexid"){
 auto p=program("#version 150\nin vec2 pos;out float ix;void main(){gl_Position=vec4(pos,0.,1.);ix=float(gl_VertexID);}",
 "#version 150\nin float ix;out vec4 c;void main(){c=vec4(ix*.5,.25,.75,1.);}");
 zero4();draw5();pixel(48,48,97,64,191);
 GLushort idx[]={2,0,1};zero4();glDrawElements(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,idx);ok("ID indexed");pixel(48,48,97,64,191);
 I bound=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&bound);require(bound,"restore VBO");
 drop(p);
 }else if(m=="expr"){
 auto p=program(v4,"#version 150\nlayout(std140) uniform Indices {vec4 tint[(1+2)*2-3];};out vec4 c;void main(){c=tint[2];}");
 auto i=FN(GETUNIFORMBLOCKINDEX,GetUniformBlockIndex)(p,"Indices");require(i!=GL_INVALID_INDEX,"block ID");
 I n=0;FN(GETACTIVEUNIFORMBLOCKIV,GetActiveUniformBlockiv)(p,i,GL_UNIFORM_BLOCK_DATA_SIZE,&n);require(n==48,"folded size");
 U b=0;FN(GENBUFFERS,GenBuffers)(1,&b);FN(BINDBUFFER,BindBuffer)(GL_UNIFORM_BUFFER,b);
 F data[12]={0,0,0,0,0,0,0,0,.25,.5,.75,1};FN(BUFFERDATA,BufferData)(GL_UNIFORM_BUFFER,48,data,GL_STATIC_DRAW);
 FN(BINDBUFFERBASE,BindBufferBase)(GL_UNIFORM_BUFFER,0,b);zero4();draw5();pixel(12,10,64,128,191);
 drop(p);FN(DELETEBUFFERS,DeleteBuffers)(1,&b);
 }else if(m=="math"){
 auto p=program(v4,R"(#version 150
 uniform float x;out vec4 c;
 void main(){
 vec2 a=vec2(x,-x);vec2 whole;vec2 f=modf(a*5.0,whole);
 c=vec4(asinh(sinh(a.x)),acosh(cosh(x*2.0)),atanh(tanh(x*3.0)),1.0);
 if(abs(f.y+0.25)>0.001||whole.y!=-1.0)c=vec4(0.0);
 })");
 FN(UNIFORM1F,Uniform1f)(location5(p,"x"),.25f);zero4();draw5();pixel(14,17,64,128,191);drop(p);
 }else require(false,"unknown test");
 glFinish();ok("final");printf("PASS %s\n",argv[1]);
}
