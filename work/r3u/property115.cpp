#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cmath>
using U=uint32_t;using E=U;using I=int;using BYTE=uint8_t;using F=float;
enum : E {GL_BYTE=0x1400,GL_UNSIGNED_BYTE,GL_SHORT,GL_UNSIGNED_SHORT,GL_INT,GL_UNSIGNED_INT,GL_FLOAT,
 GL_HALF_FLOAT=0x140b,GL_DEPTH_COMPONENT=0x1902,GL_DEPTH_STENCIL=0x84f9,GL_UNSIGNED_INT_24_8=0x84fa};
#include "lab/dx_scalar115.hpp"
static double halfValue(U k){
    return k<1024?std::ldexp(double(k),-24):std::ldexp(double(1024+(k&1023)),int(k>>10)-25);
}
int main(){
    U half=0;double edge=0.5/16777216.0;
    for(U n=0;n<=0xffffff;n++){
        const double f=double(n)/16777215.0;
        if(f>edge||(f==edge&&(half&1))){
            ++half;edge=(halfValue(half)+halfValue(half+1))*0.5;
        }
        if(halfDepth115(n)!=half){printf("D24 n=%u got=%u expected=%u\n",n,halfDepth115(n),half);return 1;}
    }
    for(U i=0;i<256;i++)if(halfValue(halfIndex115(i))!=i)return 2;
    printf("PASS binary16 depth=16777216 stencil=256\n");
}
