#define GL32_APP_TEST
#include "lab/probe5.cpp"
#undef main
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
using Create115=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
// Independent binary16 oracle, nearest of neighboring exact dyadics.
static double halfValue115(U h){
    return h<1024?std::ldexp(double(h),-24):std::ldexp(double(1024+(h&1023)),int(h>>10)-25);
}
static U halfBits115(double x){
    U lo=0,hi=0x7bff;
    while(lo+1<hi){U k=(lo+hi)/2;if(halfValue115(k)<=x)lo=k;else hi=k;}
    double mid=(halfValue115(lo)+halfValue115(hi))*0.5;
    return x>mid||(x==mid&&(lo&1))?hi:lo;
}
int main(int argc,char**argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;
 require(argc==2&&wglMakeCurrent(w.dc,w.rc),"bootstrap");
 require(strstr((const char*)glGetString(GL_VENDOR),"Intel")!=nullptr,"Intel");
 auto create=(Create115)wglGetProcAddress("gl32LabCreateEngineContext");
 int attributes[]={0x2091,3,0x2092,2,0x9126,!strcmp(argv[1],"core")?1:2,0};
 require(create&&wglMakeCurrent(nullptr,nullptr),"release bootstrap");
 auto rc=create(w.dc,nullptr,attributes);require(rc&&wglMakeCurrent(w.dc,rc),"profile");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx&&counters5().vendor==0x8086,"physical adapter");
 unsigned checks=0,errors=0,reads=0;
 auto check=[&](bool pass,E fmt,E type,U index,U got,U want){
    ++checks;if(!pass&&errors++<10)printf("fmt=%04x type=%04x i=%u got=%08x want=%08x\n",fmt,type,index,got,want);
 };
 U values[]={0,1,2,511,1023,1024,1025,32767,0x00ffff,0x123456,0x7fffff,0x800000,0x800fff,0xfffffe,0xffffff};
 U indices[]={0,1,127,128,129,254,255,85,171,31,63,90,143,211,253};
 U reference[15]={};
 glEnable(GL_SCISSOR_TEST);
 for(U i=0;i<15;++i){
    glScissor(3+i%5,2+i/5,1,1);
    glClearDepth(double(values[i])/16777215.0);glClearStencil(indices[i]);glClear(GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
 }
 glDisable(GL_SCISSOR_TEST);glReadBuffer(GL_NONE);glPixelStorei(GL_PACK_ALIGNMENT,4);
 glReadPixels(3,2,5,3,GL_DEPTH_STENCIL,GL_UNSIGNED_INT_24_8,reference);ok("packed control");
 for(U i=0;i<15;i++)require((reference[i]&255)==indices[i]&&std::abs(int(reference[i]>>8)-int(values[i]))<=1,"D24S8 reference");
 for(E type:{GL_BYTE,GL_SHORT,GL_INT,GL_HALF_FLOAT,GL_FLOAT_32_UNSIGNED_INT_24_8_REV})
 for(E fmt:{GL_DEPTH_COMPONENT,GL_STENCIL_INDEX,GL_DEPTH_STENCIL}){
    bool pair=type==GL_FLOAT_32_UNSIGNED_INT_24_8_REV;
    if(pair!=(fmt==GL_DEPTH_STENCIL))continue;
    U width=pair?8:type==GL_BYTE?1:type==GL_INT?4:2;
    for(U align:{1,2,4,8}){
       alignas(8) unsigned char storage[144],expected[144];memset(storage,0x6d,sizeof storage);memcpy(expected,storage,sizeof storage);
       glPixelStorei(GL_PACK_ALIGNMENT,align);glReadPixels(3,2,5,3,fmt,type,storage+8);
       E error=glGetError();++reads;check(!error,fmt,type,99,error,0);if(error)continue;
       U pitch=(width*5+align-1)&~(align-1);
       for(U i=0;i<15;++i){
          U offset=8+pitch*(i/5)+width*(i%5);double z=double(reference[i]>>8)/16777215.0;
          U mask=width==1?127:width==2?32767:2147483647;
          U want=0,got=0;
          if(pair){
             float depth=float(z);memcpy(&want,&depth,4);
             memcpy(&got,storage+offset+4,4);check((got&255)==indices[i],fmt,type,i,got&255,indices[i]);
             memcpy(expected+offset+4,&got,4);
          }else if(type==GL_HALF_FLOAT)want=halfBits115(fmt==GL_DEPTH_COMPONENT?z:double(indices[i]));
          else if(fmt==GL_STENCIL_INDEX)want=indices[i]&mask;
          else want=U(std::floor(((2.0*mask+1.0)*z-1.0)*0.5+0.5));
          got=0;memcpy(&got,storage+offset,pair?4:width);memcpy(expected+offset,&want,pair?4:width);
          check(got==want,fmt,type,i,got,want);
       }
       check(!memcmp(expected,storage,sizeof storage),fmt,type,100,0,0);
    }
 }
 U untouched=0xface0123;
 glReadPixels(3,2,1,1,GL_DEPTH_STENCIL,GL_HALF_FLOAT,&untouched);
 E err=glGetError();check(err==GL_INVALID_ENUM&&untouched==0xface0123,GL_DEPTH_STENCIL,GL_HALF_FLOAT,101,err,GL_INVALID_ENUM);
 printf("scalar115 reads=%u checks=%u errors=%u\n",reads,checks,errors);
 require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 require(!errors&&reads==36&&checks==673,"depth/stencil conversions");
 printf("PASS scalar115 %s\n",argv[1]);
}
