#define INCLUDE64
#include "feature63.cpp"
#undef main
static void capture(bool separate,int count,bool base=false,bool twice=false){
 const char* names[]={"four","scalar","pairVal","triple","sixth","fifth","eighth","seventh"};
 U p=FN(CREATEPROGRAM,CreateProgram)();
 string src="#version 150\nin vec2 pos;out vec4 four;out vec3 triple;out vec2 pairVal;out float scalar;void main(){gl_Position=vec4(pos,0.,1.);four=vec4(pos,7.,8.);triple=vec3(pos.yx,2.);pairVal=pos*2.;scalar=pos.x+pos.y;}";
 if(count==8){
    src="#version 150\nin vec2 pos;";
    for(int i=0;i<8;i++)src+="out vec4 "+string(names[7-i])+";";
    src+="void main(){gl_Position=vec4(pos,0.,1.);";
    for(int i=0;i<8;i++)src+=string(names[i])+"=vec4(pos,"+std::to_string(i)+".,1.);";
    src+="}";
 }
 U v=shader(GL_VERTEX_SHADER,src),f=shader(GL_FRAGMENT_SHADER,"#version 150\nout vec4 c;void main(){c=vec4(0.5,0.25,0.75,1.);}");
 for(auto x:{v,f})FN(ATTACHSHADER,AttachShader)(p,x);
 FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");
 E mode=separate?GL_SEPARATE_ATTRIBS:GL_INTERLEAVED_ATTRIBS;
 auto set=FN(TRANSFORMFEEDBACKVARYINGS,TransformFeedbackVaryings);
 if(separate){set(p,5,names,mode);require(glGetError()==GL_INVALID_VALUE,"separate bound");}
 set(p,count,names,mode);ok("select ordered outputs");
 FN(LINKPROGRAM,LinkProgram)(p);I success=0;auto query=FN(GETPROGRAMIV,GetProgramiv);query(p,GL_LINK_STATUS,&success);
 if(!success){char msg[1024]={};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,1024,nullptr,msg);puts(msg);}
 require(success,"linked");FN(USEPROGRAM,UseProgram)(p);
 query(p,GL_TRANSFORM_FEEDBACK_VARYINGS,&success);require(success==count,"reflection count");
 query(p,GL_TRANSFORM_FEEDBACK_BUFFER_MODE,&success);require(U(success)==mode,"reflection mode");
 int widths[]={4,1,2,3};int maxLen=0;
 for(int j=0;j<count;j++){
    char out[64]={};I len=0,n=0;E ty=0;
    FN(GETTRANSFORMFEEDBACKVARYING,GetTransformFeedbackVarying)(p,j,64,&len,&n,&ty,out);
    int size=count==8?4:widths[j];maxLen=std::max(maxLen,int(strlen(names[j]))+1);
    require(!strcmp(names[j],out)&&len==I(strlen(out))&&n==1&&ty==E(size==1?GL_FLOAT:GL_FLOAT_VEC2+size-2),"name and type");
 }
 query(p,GL_TRANSFORM_FEEDBACK_VARYING_MAX_LENGTH,&success);require(success==maxLen,"name capacity");
 int slots=separate?count:1;U ids[4];FN(GENBUFFERS,GenBuffers)(slots,ids);
 const E t=GL_TRANSFORM_FEEDBACK_BUFFER;
 std::vector<F> expected[4];F coords[]={-1,-1,3,-1,-1,3};
 for(int i=0;i<3;i++)for(int j=0;j<count;j++){
     F x=coords[2*i],y=coords[2*i+1],z[4][4]={{x,y,7,8},{x+y},{2*x,2*y},{y,x,2}},vec[]={x,y,F(j),1};
     auto& values=expected[separate?j:0];auto ptr=count==8?vec:z[j];values.insert(values.end(),ptr,ptr+(count==8?4:widths[j]));
 }
 for(int i=0;i<slots;++i){
    if(twice){auto first=expected[i];expected[i].insert(expected[i].end(),first.begin(),first.end());}
    if(!base){expected[i].insert(expected[i].begin(),81+i);expected[i].push_back(93+i);}
    std::vector<F> empty(expected[i].size());empty.front()=81+i;empty.back()=93+i;
    int n=4*empty.size();FN(BINDBUFFER,BindBuffer)(t,ids[i]);FN(BUFFERDATA,BufferData)(t,n,empty.data(),GL_DYNAMIC_COPY);
    if(base)FN(BINDBUFFERBASE,BindBufferBase)(t,i,ids[i]);
    else FN(BINDBUFFERRANGE,BindBufferRange)(t,i,ids[i],4,n-8);ok("TF binding");
    I value=0;FN(GETINTEGERI_V,GetIntegeri_v)(GL_TRANSFORM_FEEDBACK_BUFFER_BINDING,i,&value);require(U(value)==ids[i],"indexed binding");
 }
 zero4();if(twice){glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);ok("blend");}
 FN(BEGINTRANSFORMFEEDBACK,BeginTransformFeedback)(GL_TRIANGLES);ok("begin");
 draw5();if(twice){pixel(24,25,128,64,191);draw5();}
 FN(ENDTRANSFORMFEEDBACK,EndTransformFeedback)();ok("end");
 if(twice)pixel(24,25,255,128,255);else pixel(24,25,128,64,191);
 for(int i=0;i<slots;i++){
    FN(BINDBUFFER,BindBuffer)(t,ids[i]);auto actual=expected[i];std::fill(actual.begin(),actual.end(),-999);
    FN(GETBUFFERSUBDATA,GetBufferSubData)(t,0,actual.size()*4,actual.data());ok("read");
    printf("slot=%d values=%d first=%g last=%g\n",i,int(actual.size()),actual.front(),actual.back());
    if(actual!=expected[i])for(size_t j=0;j<actual.size()&&j<35;j++)printf("%g/%g ",actual[j],expected[i][j]);puts("");
    require(actual==expected[i],"TF data and sentinels");
 }
 FN(DELETEBUFFERS,DeleteBuffers)(slots,ids);for(auto x:{v,f})FN(DELETESHADER,DeleteShader)(x);drop(p);
}
static void volume(){
 U t;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_3D,t);
 auto store=FN(TEXIMAGE3D,TexImage3D);
 for(int j=0;j<3;j++){
    I v[]={1,1,1};v[j]=2048;
    std::vector<GLubyte> data(2048*4);data[0]=77;
    store(GL_TEXTURE_3D,0,GL_RGBA8,v[0],v[1],v[2],0,GL_RGBA,GL_UNSIGNED_BYTE,data.data());ok("2048 axis");
    GLubyte pixel[]={83,64,120,255};FN(TEXSUBIMAGE3D,TexSubImage3D)(GL_TEXTURE_3D,0,v[0]-1,v[1]-1,v[2]-1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);ok("last texel");
    I n=0;E prop[]={GL_TEXTURE_WIDTH,GL_TEXTURE_HEIGHT,GL_TEXTURE_DEPTH};
    glGetTexLevelParameteriv(GL_TEXTURE_3D,0,prop[j],&n);require(n==2048,"axis size");
    v[j]++;store(GL_TEXTURE_3D,0,GL_RGBA8,v[0],v[1],v[2],0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    require(glGetError()==GL_INVALID_VALUE,"reject oversized axis");
    std::vector<GLubyte> out(data.size());
    glGetTexImage(GL_TEXTURE_3D,0,GL_RGBA,GL_UNSIGNED_BYTE,out.data());ok("volume read");
    memcpy(&data[data.size()-4],pixel,4);
    if(data!=out){size_t diff=0;for(size_t i=0;i<data.size();i++)if(data[i]!=out[i]&&diff++<10)printf("index=%d exp=%d actual=%d\n",int(i),data[i],out[i]);}
    if(data!=out&&j==2){
        glGetTexImage(GL_TEXTURE_3D,0,GL_RGBA,GL_UNSIGNED_BYTE,out.data());ok("repeat read");
        printf("second first=%d last=%d\n",out[0],out[out.size()-4]);
        glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        U prog=program(v4,"#version 150\nuniform sampler3D rawData;uniform int position;out vec4 c;void main(){c=texelFetch(rawData,ivec3(0,0,position),0);}");
        FN(UNIFORM1I,Uniform1i)(location5(prog,"rawData"),0);
        for(int z:{0,2047}){
            FN(UNIFORM1I,Uniform1i)(location5(prog,"position"),z);
            zero4();draw5();GLubyte first[4]={};glReadPixels(20,20,1,1,GL_RGBA,GL_UNSIGNED_BYTE,first);ok("shader first");
            printf("sample z=%d actual=%d\n",z,first[0]);
        }
        require(false,"Initial read incorrect");
    }
    require(data==out,"3D shape and endpoints");
    printf("axis=%d extent=%d last=%d\n",j,n,out[data.size()-4]);
 }
 glDeleteTextures(1,&t);
}
static void textureBuffer(bool large){
 U p=program(v4,"#version 150\nuniform samplerBuffer rawData;out vec4 c;void main(){c=texelFetch(rawData,textureSize(rawData)-1);}");
 FN(UNIFORM1I,Uniform1i)(location5(p,"rawData"),0);U b,t;
 FN(GENBUFFERS,GenBuffers)(1,&b);FN(BINDBUFFER,BindBuffer)(GL_TEXTURE_BUFFER,b);
 glGenTextures(1,&t);glBindTexture(GL_TEXTURE_BUFFER,t);
 for(int k=0;k<2;k++){
    I count=k==0?(large?33554432:11):123;
    GLubyte pixel[]={GLubyte(43+k),GLubyte(117+k),GLubyte(208-k),255};
    FN(BUFFERDATA,BufferData)(GL_TEXTURE_BUFFER,count*4,nullptr,GL_DYNAMIC_DRAW);ok("TBO allocation");
    FN(BUFFERSUBDATA,BufferSubData)(GL_TEXTURE_BUFFER,(count-1)*4,4,pixel);
    if(!k)FN(TEXBUFFER,TexBuffer)(GL_TEXTURE_BUFFER,GL_RGBA8,b);
    I w=0;glGetTexLevelParameteriv(GL_TEXTURE_BUFFER,0,GL_TEXTURE_WIDTH,&w);
    printf("width=%d expected=%d\n",w,count);require(w==count,"TBO resize without reattach");
    zero4();draw5();::pixel(50,50,pixel[0],pixel[1],pixel[2]);
 }
 glDeleteTextures(1,&t);FN(DELETEBUFFERS,DeleteBuffers)(1,&b);drop(p);
}
int main(int argc,char** argv){
 SetErrorMode(3);setbuf(stdout,nullptr);require(argc==2,"name");Window w;require(wglMakeCurrent(w.dc,w.rc),"context");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"D3D");setup();string mode=argv[1];
 if(mode=="wide")capture(false,8);
 else if(mode=="appendsplit"||mode=="appendmix")capture(mode=="appendsplit",4,false,true);
 else if(mode=="basewide"||mode=="basemix"||mode=="basesplit")capture(mode=="basesplit",mode=="basewide"?8:4,true);
 else if(mode=="split"||mode=="mix")capture(mode=="split",4);
 else if(mode=="volume")volume();
 else if(mode=="resize"||mode=="large")textureBuffer(mode=="large");
 else if(mode=="query"){
    E props[]={GL_MAX_3D_TEXTURE_SIZE,GL_MAX_TEXTURE_BUFFER_SIZE,GL_MAX_TRANSFORM_FEEDBACK_SEPARATE_ATTRIBS,GL_MAX_TRANSFORM_FEEDBACK_INTERLEAVED_COMPONENTS,GL_MAX_TRANSFORM_FEEDBACK_SEPARATE_COMPONENTS};
    I expected[]={2048,33554432,4,32,4};
    for(int i=0;i<5;i++){I val=0;glGetIntegerv(props[i],&val);printf("0x%x value=%d\n",props[i],val);ok("query");require(val==expected[i],"effective limits");}
 }else require(false,"known test");ok("end");printf("PASS %s\n",argv[1]);return 0;
}
