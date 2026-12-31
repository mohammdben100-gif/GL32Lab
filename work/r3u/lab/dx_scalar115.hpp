#pragma once
// Inside gpu. D24 is normalized, but S8 is always an index. GL 3.2,
// tables 4.8 and 4.9. Write bytes via memcpy for unaligned client rows.
static U componentBytes115(E type){
    switch(type){
    case GL_UNSIGNED_BYTE:case GL_BYTE:return 1;
    case GL_UNSIGNED_SHORT:case GL_SHORT:case GL_HALF_FLOAT:return 2;
    case GL_UNSIGNED_INT:case GL_INT:case GL_FLOAT:return 4;
    default:return 0;
    }
}
static U halfDepth115(U n){
    // n / (2^24 - 1). The smallest half unit is 2^-24.
    // The extra n/(2^24-1) in units of 2^-24 breaks exact midpoints
    // upward but never crosses the next integer. Avoid double rounding.
    if(n<2048)return n;
    U shift=21u-U(__builtin_clz(n));
    return (shift<<10)+((n+(1u<<(shift-1)))>>shift);
}
static U halfIndex115(U n){
    if(!n)return 0;
    U power=31u-U(__builtin_clz(n));
    return ((power+14u)<<10)+(n<<(10u-power));
}
static void convertRow115(const BYTE* src,BYTE* dst,I width,E fmt,E type,U unit){
    const bool depth=fmt==GL_DEPTH_COMPONENT;
    const bool signedOut=type==GL_BYTE||type==GL_SHORT||type==GL_INT;
    const U mask=unit==1?255u:unit==2?65535u:0xffffffffu;
    for(I k=0;k<width;k++,src+=4,dst+=unit){
        U raw;memcpy(&raw,src,4);
        U z=raw&0xffffffu,s=raw>>24;
        if(fmt==GL_DEPTH_STENCIL){
            if(type==GL_UNSIGNED_INT_24_8){
                U pair=(z<<8)|s;memcpy(dst,&pair,4);
            }else{
                F f=F(double(z)/16777215.0);memcpy(dst,&f,4);memcpy(dst+4,&s,4);
            }
        }else if(type==GL_FLOAT){
            F f=depth?F(double(z)/16777215.0):F(s);memcpy(dst,&f,4);
        }else if(type==GL_HALF_FLOAT){
            U h=depth?halfDepth115(z):halfIndex115(s);memcpy(dst,&h,2);
        }else{
            U val;
            if(!depth)val=s&(signedOut?mask>>1:mask);
            else{
                // round(((2^b-1)*f-1)/2) to nearest, ties toward +infinity.
                uint64_t v=uint64_t(z)*mask;
                val=signedOut?U(v/33554430u):U((v+8388607u)/16777215u);
            }
            memcpy(dst,&val,unit);
        }
    }
}
