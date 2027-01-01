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
 auto image=FN(COMPRESSEDTEXIMAGE2D,CompressedTexImage2D);auto arrayImage=FN(COMPRESSEDTEXIMAGE3D,CompressedTexImage3D);
 auto sub=FN(COMPRESSEDTEXSUBIMAGE2D,CompressedTexSubImage2D);auto arraySub=FN(COMPRESSEDTEXSUBIMAGE3D,CompressedTexSubImage3D);
 auto get=FN(GETCOMPRESSEDTEXIMAGE,GetCompressedTexImage);
 using Bytes=std::vector<unsigned char>;
 int k=mode.back()-'0';bool sign=k&1,rg=k>=2,array=mode[0]!='t';int depth=mode[0]=='a'?3:1;
 const E formats[]={GL_COMPRESSED_RED_RGTC1,GL_COMPRESSED_SIGNED_RED_RGTC1,GL_COMPRESSED_RG_RGTC2,GL_COMPRESSED_SIGNED_RG_RGTC2};
 const E f=formats[k],t=array?GL_TEXTURE_2D_ARRAY:GL_TEXTURE_2D;
 int block=rg?16:8,checks=0,frames=0;
 auto check=[&](bool b,const char* msg){require(b,msg);++checks;};
 U vao=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 setup();I source=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&source);
 string ver=core?"#version 150 core\n":"#version 150 compatibility\n";
 string coord=array?"p":"p.xy",uv=array?"vec3(tc,float(p.z))":"tc";
 string shape=array?"ivec3(info.xy,"+std::to_string(depth)+")":string("info.xy");
 string fs=ver+"out vec4 color;uniform sampler2D"+(array?"Array":"")+" src;uniform ivec4 info;uniform vec4 want;"
   "void main(){ivec3 p=info.xyz-ivec3(1);int l=info.w;bool dim=all(equal(textureSize(src,l),"+shape+"));"
   "vec4 a=texelFetch(src,"+coord+",l);vec2 tc=(vec2(p.xy)+vec2(0.5))/vec2(info.xy);"
   "vec4 b=textureLod(src,"+uv+",float(l));"
   "bool fetchOK=all(lessThan(abs(a-want),vec4(0.01)));bool lodOK=all(lessThan(abs(b-want),vec4(0.01)));"
   "color=dim&&fetchOK&&lodOK?vec4(0,1,0,1):vec4(dim?0.5:1.0,fetchOK?0.0:1.0,lodOK?0.0:1.0,1.0);}";
 U p=program(v4,fs);
 FN(UNIFORM1I,Uniform1i)(location5(p,"src"),0);I info=location5(p,"info"),want=location5(p,"want");
 auto set=FN(UNIFORM4I,Uniform4i);auto expected=FN(UNIFORM4F,Uniform4f);
 const int sizes[][2]={{16,8},{13,11},{9,5}};
 for(auto& size:sizes){
    int W=size[0],H=size[1],N=W==16?5:4;
    U name=0;glGenTextures(1,&name);glBindTexture(t,name);glTexParameteri(t,GL_TEXTURE_MIN_FILTER,GL_NEAREST_MIPMAP_NEAREST);
    glTexParameteri(t,GL_TEXTURE_MAG_FILTER,GL_NEAREST);ok("bind");
    std::array<Bytes,5> data;
    auto extent=[](int w,int n){return std::max(1,w>>n);};
    auto bytes=[&](int w,int h){return ((w+3)/4)*((h+3)/4)*block;};
    for(int i=0;i<N;i++){
        int l=i?N-i:0,w=extent(W,l),h=extent(H,l),slice=bytes(w,h);
        printf("allocate %dx%d l=%d size=%dx%d d=%d\n",W,H,l,w,h,depth);
        auto& v=data[l];v.resize(slice*depth);
        for(int j=0;j<int(v.size());j+=block){v[j]=12+l*19+j/slice*4;if(rg)v[j+8]=80-l*5;}
        if(array)arrayImage(t,l,f,w,h,depth,0,v.size(),v.data());
        else image(t,l,f,w,h,0,v.size(),v.data());
        ok("new level");
    }
    for(int pass=0;pass<2;pass++)for(int l=0;l<N;l++){
        int w=extent(W,l),h=extent(H,l);auto& v=data[l];
        int x=(w-1)&~3,y=(h-1)&~3;
        if(!pass){
            Bytes original(v.size());get(t,l,original.data());ok("before update");
            if(original!=v){
                size_t j=std::mismatch(original.begin(),original.end(),v.begin()).first-original.begin();
                printf("initial l=%d offset=%zu got=%d want=%d\n",l,j,original[j],v[j]);
            }
            check(original==v,"initial mip contents");
            auto tail=v.data()+v.size()-block;
            tail[0]=sign?129+l*5:255-l*7;if(rg)tail[8]=23+l;
            if(array)arraySub(t,l,x,y,depth-1,w-x,h-y,1,f,block,tail);
            else sub(t,l,x,y,w-x,h-y,f,block,tail);
            ok("edge write");
        }
        auto query=[&](E field,int value){
            int out=-3;glGetTexLevelParameteriv(t,l,field,&out);ok("query");
            if(out!=value)printf("p=%x got=%d want=%d\n",field,out,value);
            check(out==value,"metadata");
        };
        query(GL_TEXTURE_WIDTH,w);query(GL_TEXTURE_HEIGHT,h);query(GL_TEXTURE_DEPTH,depth);
        query(GL_TEXTURE_COMPRESSED_IMAGE_SIZE,v.size());query(GL_TEXTURE_INTERNAL_FORMAT,f);
        Bytes result(v.size()+8,0x5b),keep=result;std::copy(v.begin(),v.end(),keep.begin()+4);
        get(t,l,result.data()+4);ok("read");
        if(result!=keep){
            size_t j=std::mismatch(result.begin(),result.end(),keep.begin()).first-result.begin();
            printf("after pass=%d l=%d x=%d y=%d offset=%zu got=%d want=%d\n",pass,l,x,y,j,result[j],keep[j]);
        }
        check(result==keep,"level bytes and neighbors");
        auto red=[&](int q){return sign?(q>127?q-256:q)/127.f:q/255.f;};
        if(!pass){
            std::vector<float> out(w*h*depth*2,-9.0f);
            glGetTexImage(t,l,GL_RG,GL_FLOAT,out.data());ok("decode");
            for(int j=0;j<depth;j++){
                int dst=((j+1)*w*h-1)*2,src=(j+1)*bytes(w,h)-block;
                check(std::abs(out[dst]-red(v[src]))<0.0001f,"red");
                check(std::abs(out[dst+1]-(rg?red(v[src+8]):0.0f))<0.0001f,"green");
            }
        }else for(int layer=0;layer<depth;layer++){
            printf("sample l=%d layer=%d\n",l,layer);
            int src=(layer+1)*bytes(w,h)-block;
            set(info,w,h,layer+1,l);expected(want,red(v[src]),rg?red(v[src+8]):0,0,1);
            zero4();draw5();pixel(35,31,0,255,0);++frames;
        }
    }
    glDeleteTextures(1,&name);
 }
 FN(USEPROGRAM,UseProgram)(0);FN(DELETEPROGRAM,DeleteProgram)(p);
 FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);U vb=U(source);FN(DELETEBUFFERS,DeleteBuffers)(1,&vb);
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS mip160 %s checks=%d frames=%d\n",argv[1],checks,frames);
}
