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
 auto image1=FN(COMPRESSEDTEXIMAGE1D,CompressedTexImage1D);
 auto image2=FN(COMPRESSEDTEXIMAGE2D,CompressedTexImage2D);
 auto image3=FN(COMPRESSEDTEXIMAGE3D,CompressedTexImage3D);
 auto sub1=FN(COMPRESSEDTEXSUBIMAGE1D,CompressedTexSubImage1D);
 auto sub2=FN(COMPRESSEDTEXSUBIMAGE2D,CompressedTexSubImage2D);
 auto sub3=FN(COMPRESSEDTEXSUBIMAGE3D,CompressedTexSubImage3D);
 auto get=FN(GETCOMPRESSEDTEXIMAGE,GetCompressedTexImage);
 auto gen=FN(GENBUFFERS,GenBuffers);auto bind=FN(BINDBUFFER,BindBuffer);
 auto buffer=FN(BUFFERDATA,BufferData);auto read=FN(GETBUFFERSUBDATA,GetBufferSubData);
 auto drop=FN(DELETEBUFFERS,DeleteBuffers);
 using Bytes=std::vector<unsigned char>;
 int checks=0,missed=0,frames=0;
 auto check=[&](bool b,const char* what){++checks;if(!b&&++missed<=5)printf("case=%s check=%d %s\n",mode.c_str(),checks,what);};
 auto error=[&](E want,const char* route){E actual=glGetError();if(actual!=want&&missed<4)printf("%s got=%04x want=%04x\n",route,actual,want);check(want==actual,route);};
 const E formats[]={GL_COMPRESSED_RED_RGTC1,GL_COMPRESSED_SIGNED_RED_RGTC1,GL_COMPRESSED_RG_RGTC2,GL_COMPRESSED_SIGNED_RG_RGTC2};
 if(mode=="invalid"){
    unsigned char raw[80]={};U ids[4]={};glGenTextures(4,ids);
    glBindTexture(GL_TEXTURE_1D,ids[0]);glBindTexture(GL_TEXTURE_2D,ids[1]);
    glBindTexture(GL_TEXTURE_3D,ids[2]);glBindTexture(GL_TEXTURE_RECTANGLE,ids[3]);ok("bind");
    for(E f:formats){
        I b=f==formats[0]||f==formats[1]?8:16;
        image1(GL_TEXTURE_1D,0,f,4,0,b,raw);error(GL_INVALID_ENUM,"1d");
        sub1(GL_TEXTURE_1D,0,0,4,f,b,raw);error(GL_INVALID_ENUM,"sub1d");
        image3(GL_TEXTURE_3D,0,f,4,4,1,0,b,raw);error(GL_INVALID_OPERATION,"volume");
        image2(GL_TEXTURE_RECTANGLE,0,f,4,4,0,b,raw);error(GL_INVALID_OPERATION,"rectangle");
        image2(GL_TEXTURE_2D,0,f,8,8,0,b*4,raw);ok("seed");
        sub2(GL_TEXTURE_2D,0,1,0,4,4,f,b,raw);error(GL_INVALID_OPERATION,"offset");
        sub2(GL_TEXTURE_2D,0,0,0,3,4,f,b,raw);error(GL_INVALID_OPERATION,"inside");
        sub2(GL_TEXTURE_2D,0,4,4,4,4,f,b-1,raw);error(GL_INVALID_VALUE,"size");
        sub2(GL_TEXTURE_2D,0,8,0,4,4,f,b,raw);error(GL_INVALID_VALUE,"bounds");
        image2(GL_TEXTURE_2D,0,f,8,8,0,b*4-1,raw);error(GL_INVALID_VALUE,"redefine");
        Bytes out(4*b,12);get(GL_TEXTURE_2D,0,out.data());ok("retained");
        check(out==Bytes(4*b,0),"preserve");
    }
    glDeleteTextures(4,ids);
 }else{
    int kind=mode.back()-'0';bool two=kind>1,sign=kind&1;
    bool pbo=mode[0]=='p',array=mode[0]=='a'||mode[0]=='l'||pbo,aligned=mode[0]=='b';
    int layers=array&&mode[0]!='l'?3:1;
    E t=array?GL_TEXTURE_2D_ARRAY:GL_TEXTURE_2D,f=formats[kind];int block=two?16:8;
    U vao=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
    setup();I source=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&source);
    string ver=core?"#version 150 core\n":"#version 150 compatibility\n";
    string fs=ver+"out vec4 color;uniform sampler2D"+(array?"Array":"")+" src;uniform ivec3 ext;"
      "void main(){ivec3 p=ext-ivec3(1);bool good=all(equal(textureSize(src,0),"+(array?"ext":"ext.xy")+"));"
      "vec4 a=texelFetch(src,"+(array?"p":"p.xy")+",0);vec2 uv=(vec2(p.xy)+vec2(0.5))/vec2(ext.xy);"
      "vec4 b=textureLod(src,"+(array?"vec3(uv,float(p.z))":"uv")+",0.0);"
      "vec4 want=vec4("+(sign?"-1.0":"1.0")+","+(two?"1.0":"0.0")+",0.0,1.0);"
      "bool fetchOK=all(lessThan(abs(a-want),vec4(0.01)));bool lodOK=all(lessThan(abs(b-want),vec4(0.01)));"
      "color=good&&fetchOK&&lodOK?vec4(0,1,0,1):vec4(good?0.5:1.0,fetchOK?0.0:1.0,lodOK?0.0:1.0,1.0);"
      +(array?"if(!good)color=vec4(vec3(textureSize(src,0))/255.0,1.0);":"")+"}";
    U programId=program(v4,fs);
    FN(UNIFORM1I,Uniform1i)(location5(programId,"src"),0);
    I ext=location5(programId,"ext");auto extent=FN(UNIFORM3I,Uniform3i);
    U tex=0,store=0;glGenTextures(1,&tex);glBindTexture(t,tex);
    glTexParameteri(t,GL_TEXTURE_MAG_FILTER,GL_NEAREST);glTexParameteri(t,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    if(pbo){gen(1,&store);glPixelStorei(GL_UNPACK_ROW_LENGTH,91);glPixelStorei(GL_PACK_ROW_LENGTH,93);}
    ok("init");
    auto input=[&](const Bytes& data)->const void*{
        if(!pbo)return data.data();
        Bytes guarded(data.size()+9,0xee);std::copy(data.begin(),data.end(),guarded.begin()+3);
        bind(GL_PIXEL_UNPACK_BUFFER,store);buffer(GL_PIXEL_UNPACK_BUFFER,guarded.size(),guarded.data(),GL_STATIC_DRAW);ok("unpack");
        return reinterpret_cast<const void*>(3);
    };
    auto verify=[&](const Bytes& expected){
        Bytes out(expected.size()+9,0xa5);
        if(pbo){bind(GL_PIXEL_UNPACK_BUFFER,0);bind(GL_PIXEL_PACK_BUFFER,store);
            buffer(GL_PIXEL_PACK_BUFFER,out.size(),out.data(),GL_STREAM_READ);get(t,0,reinterpret_cast<void*>(5));ok("compressed pack");
            read(GL_PIXEL_PACK_BUFFER,0,out.size(),out.data());bind(GL_PIXEL_PACK_BUFFER,0);
        }else get(t,0,out.data()+5);
        ok("retrieve");Bytes expectedAll(out.size(),0xa5);std::copy(expected.begin(),expected.end(),expectedAll.begin()+5);
        check(expectedAll==out,"block order/guard");
    };
    const int sizes[][2]={{4,4},{8,12},{1,1},{2,7},{3,5},{7,5},{9,1},{13,11}};
    for(int i=aligned?0:2;i<(aligned?2:8);++i){
        int w=sizes[i][0],h=sizes[i][1],bx=(w+3)/4,by=(h+3)/4,bytes=block*bx*by*layers;
        Bytes data(bytes,0);
        for(int j=0;j<bytes;++j)data[j]=(j*13+3)%119;
        const void* memory=input(data);
        if(array)image3(t,0,f,w,h,layers,0,bytes,memory);else image2(t,0,f,w,h,0,bytes,memory);
        E err=glGetError();if(err)printf("upload %dx%dx%d err=%04x\n",w,h,layers,err);
        check(!err,"upload");if(err)continue;
        auto query=[&](E key,I want){
            I x=-5;F y=-7;glGetTexLevelParameteriv(t,0,key,&x);glGetTexLevelParameterfv(t,0,key,&y);
            E e=glGetError();if((e||x!=want||y!=F(want))&&missed<3)printf("key=%x i=%d f=%f want=%d e=%x\n",key,x,y,want,e);
            check(!e&&x==want&&y==F(want),"metadata");
        };
        query(GL_TEXTURE_WIDTH,w);query(GL_TEXTURE_HEIGHT,h);query(GL_TEXTURE_DEPTH,layers);
        query(GL_TEXTURE_INTERNAL_FORMAT,f);query(GL_TEXTURE_COMPRESSED,1);query(GL_TEXTURE_COMPRESSED_IMAGE_SIZE,bytes);
        E ty=sign?GL_SIGNED_NORMALIZED:GL_UNSIGNED_NORMALIZED;
        query(GL_TEXTURE_RED_TYPE,ty);query(GL_TEXTURE_GREEN_TYPE,two?ty:GL_NONE);query(GL_TEXTURE_ALPHA_TYPE,GL_NONE);
        query(GL_TEXTURE_BLUE_SIZE,0);query(GL_TEXTURE_ALPHA_SIZE,0);
        verify(data);
        int x=4*(bx-1),y=4*(by-1);Bytes tail(block,0);tail[0]=sign?129:255;if(two)tail[8]=sign?127:255;
        memory=input(tail);
        if(array)sub3(t,0,x,y,layers-1,w-x,h-y,1,f,block,memory);
        else sub2(t,0,x,y,w-x,h-y,f,block,memory);
        ok("edge update");std::copy(tail.begin(),tail.end(),data.end()-block);verify(data);
        extent(ext,w,h,layers);zero4();draw5();pixel(35,31,0,255,0);++frames;
    }
    bind(GL_PIXEL_UNPACK_BUFFER,0);if(store)drop(1,&store);
    glDeleteTextures(1,&tex);FN(USEPROGRAM,UseProgram)(0);FN(DELETEPROGRAM,DeleteProgram)(programId);
    FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);U vb=U(source);drop(1,&vb);
 }
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("rgtc158 %s checks=%d frames=%d missed=%d\n",argv[1],checks,frames,missed);
 require(checks&&!missed,"RGTC checks");printf("PASS rgtc158 %s\n",argv[1]);
}
