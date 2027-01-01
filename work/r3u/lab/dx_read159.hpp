#pragma once
// Included inside gpu. Only an explicit uncompressed download needs this
// conversion. The GPU keeps the original BC blocks for sampling and updates.
// Decode each palette once per block, before selecting the 3-bit indices.
static U component159(int num,U den,E type,U unit){
    if(type==GL_FLOAT){
        F f=F(num)/den;U bits;memcpy(&bits,&f,sizeof bits);return bits;
    }
    if(type==GL_HALF_FLOAT){
        if(!num)return 0;
        // Nonzero RGTC rationals have |x| >= 1/(7*255), all normal in
        // binary16. Denominators are odd, so there are no midpoint ties.
        U v=U(num<0?-num:num),exp=15;
        while(v<den){v*=2;--exp;}
        return (num<0?0x8000u:0u)+((exp-1)<<10)+(v*1024+den/2)/den;
    }
    const U top=unit==1?255u:unit==2?65535u:0xffffffffu;
    const int64_t scaled=int64_t(num)*top;
    if(type==GL_BYTE||type==GL_SHORT||type==GL_INT){
        // round((v*(2^b-1)-1)/2) with ties toward positive infinity.
        const int64_t div=2*den;
        return U((scaled-(scaled<0?div-1:0))/div);
    }
    return scaled<=0?0:U((scaled+den/2)/den);
}
struct Palette159 {
    U values[8];
    uint64_t codes;
    void decode(const BYTE* block,bool snorm,const Color132& row){
        const int den=snorm?127:255;
        auto endpoint=[&](int x){return !snorm||x<128?x:std::max(-127,x-256);};
        int r=endpoint(block[0]),s=endpoint(block[1]);
        auto encode=[&](int n,int d=1){return component159(n,den*d,row.type,row.unit);};
        values[0]=encode(r);values[1]=encode(s);
        const int k=r>s?7:5;
        for(int i=1;i<k;i++)values[i+1]=encode((k-i)*r+i*s,k);
        if(k==5){values[6]=encode(snorm?-den:0);values[7]=encode(den);}
        memcpy(&codes,block,8);codes>>=16;
    }
    U at(U x,U y)const{return values[(codes>>(3*(4*y+x)))&7u];}
};
static void unpackBlocks159(const Image& im,E target,U l,E format,E type,void* output){
    const auto row=color132(format,type);
    if(!row.stride()){fail(componentBytes115(type)?GL_INVALID_OPERATION:GL_INVALID_ENUM);return;}
    const U bytes=blockBytes(im.compressed);
    const bool snorm=im.compressed==GL_COMPRESSED_SIGNED_RED_RGTC1||im.compressed==GL_COMPRESSED_SIGNED_RG_RGTC2;
    U w=logical160(im.w,l),h=logical160(im.h,l);
    const size_t stride=(size_t(w)*row.stride()+c->pack-1)&~size_t(c->pack-1);
    if(stride>SIZE_MAX/h/readDepth161(im)){fail(GL_OUT_OF_MEMORY);return;}
    const U alpha=component159(1,1,type,row.unit);
    mappedBlocks159(im,target,l,[&](U slice,U by,const BYTE* src,U){
        for(U bx=0;bx<blocks158(w);++bx,src+=bytes){
            Palette159 rg[2];rg[0].decode(src,snorm,row);
            if(bytes==16)rg[1].decode(src+8,snorm,row);
            for(U y=0;y<4&&4*by+y<h;++y){
                auto dest=static_cast<BYTE*>(output)+stride*(size_t(slice)*h+by*4+y)+bx*4*row.stride();
                for(U x=0;x<4&&4*bx+x<w;++x){
                    const U rgba[]={rg[0].at(x,y),bytes==16?rg[1].at(x,y):0,0,alpha};
                    for(U k=0;k<row.lanes;k++,dest+=row.unit)memcpy(dest,&rgba[row.order[k]],row.unit);
                }
            }
        }
    });
}
