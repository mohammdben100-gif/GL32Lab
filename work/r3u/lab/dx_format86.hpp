#pragma once
// Included inside gpu. Logical RGB needs four physical lanes on feature level 10.
// Never feed integral texels through a floating point intermediate.
struct Storage86 {
    E gl;
    DXGI_FORMAT dx;
    U channels,size;
    bool sign;
    U bytes()const{return size*(channels==3?4:channels);}
    E type()const{return size==1?(sign?GL_BYTE:GL_UNSIGNED_BYTE):size==2?(sign?GL_SHORT:GL_UNSIGNED_SHORT):(sign?GL_INT:GL_UNSIGNED_INT);}
};
#define TEX86(n,t,s,sg) \
 {GL_R##n##t,DXGI_FORMAT_R##n##_##s,1,n/8,sg}, \
 {GL_RG##n##t,DXGI_FORMAT_R##n##G##n##_##s,2,n/8,sg}, \
 {GL_RGBA##n##t,DXGI_FORMAT_R##n##G##n##B##n##A##n##_##s,4,n/8,sg}, \
 {GL_RGB##n##t,DXGI_FORMAT_R##n##G##n##B##n##A##n##_##s,3,n/8,sg}
static constexpr Storage86 formats86[]={
 TEX86(8,I,SINT,true),TEX86(8,UI,UINT,false),TEX86(16,I,SINT,true),TEX86(16,UI,UINT,false),
 TEX86(32,I,SINT,true),TEX86(32,UI,UINT,false)
};
#undef TEX86
static const Storage86* storage86(E gl){
    for(auto& f:formats86)if(f.gl==gl)return &f;return nullptr;
}
static const Storage86* physical86(DXGI_FORMAT dx){
    for(auto& f:formats86)if(f.dx==dx)return &f;return nullptr;
}
static const Storage86* logical86(const Image& im){
    auto f=im.storage86?storage86(im.storage86):nullptr;
    return f&&f->dx==im.fmt?f:physical86(im.fmt);
}
struct Transfer86{
    U lanes,bytes;bool sign,bgr;
    U stride()const{return lanes*bytes;}
};
static Transfer86 channels86(E fmt,E t){
    U n=fmt==GL_RED_INTEGER?1:fmt==GL_RG_INTEGER?2:(fmt==GL_RGB_INTEGER||fmt==GL_BGR_INTEGER)?3:
              (fmt==GL_RGBA_INTEGER||fmt==GL_BGRA_INTEGER)?4:0;
    U b=t==GL_BYTE||t==GL_UNSIGNED_BYTE?1:t==GL_SHORT||t==GL_UNSIGNED_SHORT?2:t==GL_INT||t==GL_UNSIGNED_INT?4:0;
    return {n,b,t==GL_BYTE||t==GL_SHORT||t==GL_INT,fmt==GL_BGRA_INTEGER||fmt==GL_BGR_INTEGER};
}
static int64_t scalar86(const BYTE* p,U bytes,bool sign){
    U v=0;memcpy(&v,p,bytes);
    if(!sign)return v;
    return bytes==1?int8_t(v):bytes==2?int16_t(v):int32_t(v);
}
static U clamp86(int64_t v,U bytes,bool sign){
    int64_t limit=int64_t(1)<<(bytes*8-U(sign));
    return U(std::clamp(v,sign?-limit:int64_t(0),limit-1));
}
static void pixels86(const Storage86& st,Transfer86 tr,const BYTE* src,BYTE* dst,U count,bool upload){
    if(st.channels!=3&&st.channels==tr.lanes&&st.size==tr.bytes&&st.sign==tr.sign&&!tr.bgr){
        memcpy(dst,src,size_t(count)*st.bytes());return;
    }
    U os=upload?st.size:tr.bytes,is=upload?tr.bytes:st.size;
    for(U i=0;i<count;i++){
        for(U j=0;j<(upload?st.bytes()/st.size:tr.lanes);j++){
            U k=tr.bgr&&j<3?2-j:j;
            int64_t v=k<(upload?tr.lanes:st.channels)&&(!upload||j<st.channels)?
                scalar86(src+k*is,is,upload?tr.sign:st.sign):int64_t(j==3);
            U x=clamp86(v,os,upload?st.sign:tr.sign);memcpy(dst+j*os,&x,os);
        }
        src+=upload?tr.stride():st.bytes();dst+=upload?st.bytes():tr.stride();
    }
}
