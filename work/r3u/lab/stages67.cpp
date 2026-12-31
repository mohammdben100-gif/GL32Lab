#define INCLUDE64
#include "feature63.cpp"
#undef main
static void metadata(U p,const char* name,I offset,I stride=0,I major=0,I matrix=0){
 U idx=GL_INVALID_INDEX;
 FN(GETUNIFORMINDICES,GetUniformIndices)(p,1,&name,&idx);
 printf("%s idx=%u\n",name,idx);require(idx!=GL_INVALID_INDEX,"missing uniform");
 E props[]={GL_UNIFORM_OFFSET,GL_UNIFORM_ARRAY_STRIDE,GL_UNIFORM_IS_ROW_MAJOR,GL_UNIFORM_MATRIX_STRIDE};
 I values[]={offset,stride,major,matrix};
 for(int i=0;i<4;++i){
    I result=-7;FN(GETACTIVEUNIFORMSIV,GetActiveUniformsiv)(p,1,&idx,props[i],&result);
    printf("property %x = %d want %d\n",props[i],result,values[i]);
    require(result==values[i],"wrong layout");
 }
}
static void checkBlock(bool nested){
 const char* complexSrc="#version 150\n"
 "struct Light {float gain;vec2 weights;vec3 color;uint tag;};struct Duo {Light lights[2];vec4 bias;};"
 "layout(std140) uniform Palette {Duo pairs[2];float factor;} bank;"
 "uniform int choice;out vec4 c;void main(){int j=choice;"
 "c=vec4(bank.pairs[j].lights[1].color*bank.pairs[j].lights[1].gain+bank.pairs[0].bias.xyz,1.);"
 "if(bank.pairs[j].lights[1].tag!=0x80000005u||bank.pairs[j].lights[1].weights.y!=0.5||bank.factor!=0.25)c=vec4(0.);}";
 const char* matrixSrc="#version 150\nlayout(row_major,std140) uniform Palette {mat2x3 basis[2];layout(column_major)mat3x2 adjust;vec2 bias;};"
 "out vec4 c;void main(){vec3 p=basis[1]*vec2(1.,2.);vec2 q=adjust*p;c=vec4(q+bias,p.z,1.);}";
 U p=program(v4,nested?complexSrc:matrixSrc);
 F data[48]={};
 if(nested){
    FN(UNIFORM1I,Uniform1i)(location5(p,"choice"),1);
    metadata(p,"Palette.pairs[0].bias",64);
    metadata(p,"Palette.pairs[1].lights[1].weights",120);
    metadata(p,"Palette.pairs[1].lights[1].tag",140);
    metadata(p,"Palette.factor",160);
    data[16]=.125f;data[28]=.5f;data[31]=.5f;
    data[32]=.25f;data[33]=1;data[34]=1.5f;U v=0x80000005u;memcpy(data+35,&v,4);data[40]=.25f;
 }else{
    metadata(p,"basis[0]",0,48,1,16);
    metadata(p,"adjust",96,0,0,16);
    metadata(p,"bias",144);
    data[12]=.125f;data[17]=.25f;data[20]=.25f;data[21]=.25f;
    data[24]=1;data[29]=1;data[36]=.125f;
 }
 U block=FN(GETUNIFORMBLOCKINDEX,GetUniformBlockIndex)(p,"Palette");I n=0;
 FN(GETACTIVEUNIFORMBLOCKIV,GetActiveUniformBlockiv)(p,block,GL_UNIFORM_BLOCK_DATA_SIZE,&n);
 printf("bytes=%d\n",n);require(n==(nested?176:160),"block bytes");
 U b;FN(GENBUFFERS,GenBuffers)(1,&b);FN(BINDBUFFER,BindBuffer)(GL_UNIFORM_BUFFER,b);
 FN(BUFFERDATA,BufferData)(GL_UNIFORM_BUFFER,sizeof data,data,GL_DYNAMIC_DRAW);
 FN(BINDBUFFERBASE,BindBufferBase)(GL_UNIFORM_BUFFER,35,b);FN(UNIFORMBLOCKBINDING,UniformBlockBinding)(p,block,35);
 ok("binding");zero4();draw5();pixel(17,25,64,128,191);
 FN(BINDBUFFERBASE,BindBufferBase)(GL_UNIFORM_BUFFER,35,0);
 drop(p);FN(DELETEBUFFERS,DeleteBuffers)(1,&b);
}
static void indexed(){
 U b[3]={};FN(GENBUFFERS,GenBuffers)(3,b);
 FN(BINDBUFFER,BindBuffer)(GL_UNIFORM_BUFFER,b[2]);
 FN(BUFFERDATA,BufferData)(GL_UNIFORM_BUFFER,256,nullptr,GL_STATIC_DRAW);
 FN(BINDBUFFERRANGE,BindBufferRange)(GL_UNIFORM_BUFFER,35,b[2],16,128);ok("indexed range");
 for(E e:{GL_UNIFORM_BUFFER_BINDING,GL_UNIFORM_BUFFER_START,GL_UNIFORM_BUFFER_SIZE}){
    GLboolean x=37;FN(GETBOOLEANI_V,GetBooleani_v)(e,35,&x);printf("boolean 0x%x=%d\n",e,x);ok("indexed bool");require(x==1,"true");
    FN(GETBOOLEANI_V,GetBooleani_v)(e,36,&x);require(glGetError()==GL_INVALID_VALUE,"invalid upper bound");
 }
 FN(BINDBUFFERBASE,BindBufferBase)(GL_UNIFORM_BUFFER,35,0);
 GLboolean x=37;FN(GETBOOLEANI_V,GetBooleani_v)(GL_UNIFORM_BUFFER_BINDING,35,&x);ok("unbound");require(!x,"false");
 FN(DELETEBUFFERS,DeleteBuffers)(3,b);
}
int main(int argc,char**argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;require(argc==2&&wglMakeCurrent(w.dc,w.rc),"context");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"D3D required");setup();
 string s=argv[1];
 if(s=="nested"||s=="rows")checkBlock(s=="nested");
 else if(s=="indexed")indexed();else return 2;
 glFinish();ok("end");printf("PASS %s\n",argv[1]);return 0;
}
