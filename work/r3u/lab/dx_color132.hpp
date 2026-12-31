#pragma once
// Scalar readback of normalized RGBA8. The same channel order and element
// sizes drive client memory, PBO bounds, and texture image row pitches.
struct Color132 {
    U lanes=0,unit=0;
    BYTE order[4]={0,1,2,3};
    E type=0;
    U stride()const{return lanes*unit;}
};
static Color132 color132(E fmt,E type){
    Color132 row;
    row.unit=componentBytes115(type);row.type=type;
    switch(fmt){
    case GL_RED:case GL_GREEN:case GL_BLUE:case GL_ALPHA:
        row.lanes=1;row.order[0]=BYTE(fmt-GL_RED);break;
    case GL_RG:row.lanes=2;break;
    case GL_RGB:case GL_BGR:row.lanes=3;break;
    case GL_RGBA:case GL_BGRA:row.lanes=4;break;
    }
    if(fmt==GL_BGR||fmt==GL_BGRA)std::swap(row.order[0],row.order[2]);
    return row;
}
static void colorRow132(const Color132& row,const BYTE* src,BYTE* dst,U w,bool transfer){
    if(row.type==GL_UNSIGNED_BYTE&&row.lanes==4&&!row.order[0]){
        memcpy(dst,src,size_t(w)*4);
        if(transfer)for(U x=0;x<w;++x)dPixelTransfer4(dst+x*4);
        return;
    }
    const bool signedOut=row.type==GL_BYTE||row.type==GL_SHORT||row.type==GL_INT;
    const U repeat=row.unit==1?1:row.unit==2?0x101u:0x1010101u;
    for(U x=0;x<w;++x,src+=4){
        BYTE pixel[4];auto rgba=src;
        if(transfer){memcpy(pixel,src,4);dPixelTransfer4(pixel);rgba=pixel;}
        for(U j=0;j<row.lanes;++j,dst+=row.unit){
            const U v=rgba[row.order[j]];
            if(row.type==GL_FLOAT){
                F f=F(v)/255.f;memcpy(dst,&f,4);
            }else{
                // 255 divides both 2^16-1 and 2^32-1. Signed conversion
                // rounds (f*(2^b-1)-1)/2 to nearest with ties upward.
                U raw=row.type==GL_HALF_FLOAT?halfDepth115(v*0x10101u):(v*repeat)>>signedOut;
                memcpy(dst,&raw,row.unit);
            }
        }
    }
}
