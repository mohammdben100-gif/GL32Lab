#include <cmath>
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
 auto raw=FN(GETCOMPRESSEDTEXIMAGE,GetCompressedTexImage);
 auto bind=FN(BINDBUFFER,BindBuffer);auto set=FN(BUFFERDATA,BufferData);
 auto copy=FN(GETBUFFERSUBDATA,GetBufferSubData);auto drop=FN(DELETEBUFFERS,DeleteBuffers);
 using Bytes=std::vector<unsigned char>;
 const E formats[]={GL_COMPRESSED_RED_RGTC1,GL_COMPRESSED_SIGNED_RED_RGTC1,GL_COMPRESSED_RG_RGTC2,GL_COMPRESSED_SIGNED_RG_RGTC2};
 int kind=mode.back()-'0',lanes=1+kind/2,depth=mode[0]=='a'?3:1;
 bool sign=kind&1,pbo=mode[0]!='d';
 E target=depth==1?GL_TEXTURE_2D:GL_TEXTURE_2D_ARRAY;
 const int W=7,H=5;
 Bytes compressed(depth*4*lanes*8);
 // Each palette places the two extrema and all the inner interpolation
 // codes in different texel positions. Use a forward encoder as the oracle.
 std::vector<double> pixels(depth*W*H*4);
 for(int z=0;z<depth;z++)for(int block=0;block<4;block++)for(int ch=0;ch<lanes;++ch){
    auto ptr=compressed.data()+((z*4+block)*lanes+ch)*8;
    bool descend=(z+block+ch)%2;
    int lo=sign?-128:13,hi=(sign?113:239)-z*9-ch*13;
    ptr[0]=descend?hi:lo;ptr[1]=descend?lo:hi;
    double a=sign?-1.0:lo/255.,b=double(hi)/(sign?127:255);
    double palette[8]={descend?b:a,descend?a:b,0,0,0,0,sign?-1.0:0.0,1.0};
    int div=descend?7:5;
    for(int k=1;k<div;k++)palette[k+1]=((div-k)*palette[0]+k*palette[1])/div;
    for(int i=0;i<16;i++){
        unsigned code=(5*i+block+z+ch)%8;
        for(int bit=0;bit<3;++bit)if(code&(1<<bit))ptr[2+(i*3+bit)/8]|=1<<((i*3+bit)%8);
        int x=4*(block&1)+i%4,y=4*(block>>1)+i/4;
        if(x>=W||y>=H)continue;
        int j=((z*H+y)*W+x)*4;pixels[j+ch]=palette[code];pixels[j+3]=1;
    }
 }
 U tex=0,buffer=0;glGenTextures(1,&tex);glBindTexture(target,tex);
 if(depth==1)image(target,0,formats[kind],W,H,0,compressed.size(),compressed.data());
 else arrayImage(target,0,formats[kind],W,H,depth,0,compressed.size(),compressed.data());
 ok("compressed allocation");
 FN(GENBUFFERS,GenBuffers)(1,&buffer);
 int checks=0,missed=0;
 auto check=[&](bool b,const char* s){++checks;if(!b&&++missed<=4)printf("check=%d mismatch=%s\n",checks,s);};
 struct Type{E type;int unit;};
 const Type types[]={{GL_FLOAT,4},{GL_HALF_FLOAT,2},{GL_UNSIGNED_BYTE,1},{GL_BYTE,1},{GL_UNSIGNED_SHORT,2},{GL_SHORT,2},{GL_INT,4},{GL_UNSIGNED_INT,4}};
 for(auto spec:types){
    int u=spec.unit;E type=spec.type;
    bool fp=type==GL_FLOAT||type==GL_HALF_FLOAT;
    bool signedOut=type==GL_BYTE||type==GL_SHORT||type==GL_INT;
    bool reverse=pbo&&u>1;
    glPixelStorei(GL_PACK_ALIGNMENT,8);glPixelStorei(GL_PACK_SWAP_BYTES,reverse);
    glPixelStorei(GL_PACK_ROW_LENGTH,pbo?11:0);glPixelStorei(GL_PACK_SKIP_PIXELS,pbo?2:0);
    glPixelStorei(GL_PACK_SKIP_ROWS,pbo?1:0);glPixelStorei(GL_PACK_IMAGE_HEIGHT,pbo?9:0);glPixelStorei(GL_PACK_SKIP_IMAGES,pbo?1:0);
    int pitch=((pbo?11:W)*4*u+7)&~7,layer=(pbo?9:H)*pitch;
    int first=8+(pbo?2*4*u+pitch:0)+(depth>1?layer:0);
    Bytes got(first+layer*depth+13,0xcd),expected=got;
    for(int z=0;z<depth;z++)for(int y=0;y<H;y++)for(int x=0;x<W;x++)for(int c=0;c<4;c++){
        int component=pbo&&c<3?2-c:c;
        double v=pixels[((z*H+y)*W+x)*4+component];
        unsigned bits=0;
        if(type==GL_FLOAT){float f=float(v);memcpy(&bits,&f,4);}
        else if(fp){
            if(v!=0){int e=0;double m=std::frexp(std::abs(v),&e);
                bits=(v<0?0x8000:0)+((e+13)*1024)+int(std::nearbyint(m*2048));}
        }else{
            double max=std::ldexp(1.,u*8)-1;
            auto n=signedOut?std::floor(v*max/2.0):std::floor(std::max(v,0.)*max+.5);
            bits=unsigned(static_cast<long long>(n));
        }
        for(int j=0;j<u;j++)expected[first+layer*z+y*pitch+u*(4*x+c)+(reverse?u-1-j:j)]=bits>>(8*j);
    }
    if(pbo){bind(GL_PIXEL_PACK_BUFFER,buffer);set(GL_PIXEL_PACK_BUFFER,got.size(),got.data(),GL_STREAM_READ);}
    glGetTexImage(target,0,pbo?GL_BGRA:GL_RGBA,type,pbo?reinterpret_cast<void*>(8):got.data()+8);
    E e=glGetError();if(e)printf("type=%x gl=%x\n",type,e);
    check(!e,"read");
    if(pbo){copy(GL_PIXEL_PACK_BUFFER,0,got.size(),got.data());bind(GL_PIXEL_PACK_BUFFER,0);ok("PBO");}
    if(got!=expected&&missed<3){size_t j=std::mismatch(got.begin(),got.end(),expected.begin()).first-got.begin();printf("type=%x byte=%zu want=%u got=%u\n",type,j,expected[j],got[j]);}
    check(got==expected,"components and guards");
 }
 Bytes after(compressed.size()+8,0xa5);raw(target,0,after.data());ok("compressed re-read");
 check(!memcmp(after.data(),compressed.data(),compressed.size()),"source intact");
 raw(target,-1,after.data());check(glGetError()==GL_INVALID_VALUE,"negative level");
 glGetTexImage(target,-1,GL_RGBA,GL_FLOAT,after.data());check(glGetError()==GL_INVALID_VALUE,"ordinary level");
 bind(GL_PIXEL_PACK_BUFFER,buffer);set(GL_PIXEL_PACK_BUFFER,8,nullptr,GL_STREAM_READ);
 glGetTexImage(target,0,GL_RGBA,GL_FLOAT,nullptr);check(glGetError()==GL_INVALID_OPERATION,"capacity");
 bind(GL_PIXEL_PACK_BUFFER,0);drop(1,&buffer);glDeleteTextures(1,&tex);ok("cleanup");
 require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"restore");
 printf("read159 %s checks=%d missed=%d pixels=%d\n",argv[1],checks,missed,W*H*depth*8);
 require(checks&&!missed,"read159");printf("PASS read159 %s\n",argv[1]);
}
