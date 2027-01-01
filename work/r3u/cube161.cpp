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
 auto image=FN(COMPRESSEDTEXIMAGE2D,CompressedTexImage2D);auto sub=FN(COMPRESSEDTEXSUBIMAGE2D,CompressedTexSubImage2D);
 auto get=FN(GETCOMPRESSEDTEXIMAGE,GetCompressedTexImage);
 using Bytes=std::vector<unsigned char>;
 const E formats[]={GL_COMPRESSED_RED_RGTC1,GL_COMPRESSED_SIGNED_RED_RGTC1,GL_COMPRESSED_RG_RGTC2,GL_COMPRESSED_SIGNED_RG_RGTC2};
 int kind=mode.back()-'0',block=kind>=2?16:8;
 bool sign=kind&1;
 E fmt=formats[kind],target=GL_TEXTURE_CUBE_MAP;
 int W=mode[0]=='p'?5:8,N=W==5?3:4;
 int checks=0,frames=0;
 auto check=[&](bool b,const char* s){require(b,s);++checks;};
 U vao=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 setup();I source=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&source);
 U tex=0;glGenTextures(1,&tex);glBindTexture(target,tex);
 glTexParameteri(target,GL_TEXTURE_MAG_FILTER,GL_NEAREST);glTexParameteri(target,GL_TEXTURE_MIN_FILTER,GL_NEAREST_MIPMAP_NEAREST);
 glTexParameteri(target,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(target,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);ok("bind");
 Bytes content[6][4];
 auto face=[](int n){return E(GL_TEXTURE_CUBE_MAP_POSITIVE_X+n);};
 for(int l=0;l<N;++l)for(int side:{4,1,5,3,0,2}){
    int n=W>>l,blocks=(n+3)/4;
    Bytes& data=content[side][l];data.resize(blocks*blocks*block);
    for(int i=0;i<blocks*blocks;i++){
        data[i*block]=7+side*13+l*7+8*i;
        if(block==16)data[i*block+8]=94-side*7-l*5-8*i;
    }
    printf("define l=%d side=%d width=%d\n",l,side,n);
    image(face(side),l,fmt,n,n,0,data.size(),data.data());ok("face upload");
 }
 // Use a new endpoint in one corner on one face at each level.
 for(int l=0;l<N;++l){
    int n=W>>l,x=(n-1)&~3,side=(l+2)%6;
    auto& data=content[side][l];auto last=data.data()+data.size()-block;
    last[0]=sign?129:237;
    sub(face(side),l,x,x,n-x,n-x,fmt,block,last);ok("write corner");
 }
 auto red=[&](int q){return sign?(q>127?q-256:q)/127.f:q/255.f;};
 for(int side=0;side<6;++side)for(int l=0;l<N;++l){
    int n=W>>l;auto& data=content[side][l];
    auto query=[&](E key,I want){I v=-1;glGetTexLevelParameteriv(face(side),l,key,&v);ok("metadata");check(v==want,"level");};
    query(GL_TEXTURE_DEPTH,1);query(GL_TEXTURE_WIDTH,n);query(GL_TEXTURE_COMPRESSED_IMAGE_SIZE,data.size());
    Bytes dst(data.size()*6+12,0xb1),keep=dst;std::copy(data.begin(),data.end(),keep.begin()+3);
    get(face(side),l,dst.data()+3);ok("read blocks");check(dst==keep,"one face only");
    std::vector<float> out(n*n*6+1,-7);
    glGetTexImage(face(side),l,GL_RED,GL_FLOAT,out.data());ok("read red");
    check(out[n*n]==-7&&std::abs(out[n*n-1]-red(data[data.size()-block]))<0.0001f,"decoded guard");
 }
 string ver=core?"#version 150 core\n":"#version 150 compatibility\n";
 string fs=ver+"out vec4 color;uniform samplerCube src;uniform vec3 dir;uniform vec4 want;uniform int lod;uniform int width;"
  "void main(){bool sizeOK=all(equal(textureSize(src,lod),ivec2(width)));"
  "vec4 a=textureLod(src,dir,float(lod));bool hit=all(lessThan(abs(a-want),vec4(0.012)));"
  "if(lod==0){vec4 b=texture(src,dir);hit=hit&&all(lessThan(abs(b-want),vec4(0.012)));}"
  "color=sizeOK&&hit?vec4(0,1,0,1):vec4(sizeOK?0.5:1.0,0.0,a.r,1.0);}";
 U p=program(v4,fs);auto one=FN(UNIFORM1I,Uniform1i);one(location5(p,"src"),0);
 I dir=location5(p,"dir"),want=location5(p,"want"),lod=location5(p,"lod"),dim=location5(p,"width");
 auto set=FN(UNIFORM3F,Uniform3f);auto expected=FN(UNIFORM4F,Uniform4f);
 for(int l=0;l<N;++l)for(int side=0;side<6;++side)for(float u:{0.125f,0.625f,0.95f}){
    int n=W>>l;auto& data=content[side][l];int b=int(n*u)/4;int index=(b*((n+3)/4)+b)*block;
    float st=2*u-1;float v[6][3]={{1,-st,-st},{-1,-st,st},{st,1,st},{st,-1,-st},{st,-st,1},{-st,-st,-1}};
    set(dir,v[side][0],v[side][1],v[side][2]);one(lod,l);one(dim,n);
    expected(want,red(data[index]),block==16?red(data[index+8]):0,0,1);
    printf("fetch side=%d l=%d s=%.3f expect=%d\n",side,l,u,data[index]);
    zero4();draw5();pixel(35,31,0,255,0);++frames;
 }
 FN(USEPROGRAM,UseProgram)(0);FN(DELETEPROGRAM,DeleteProgram)(p);glDeleteTextures(1,&tex);
 FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);U vb=U(source);FN(DELETEBUFFERS,DeleteBuffers)(1,&vb);
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS cube161 %s checks=%d frames=%d\n",argv[1],checks,frames);
}
