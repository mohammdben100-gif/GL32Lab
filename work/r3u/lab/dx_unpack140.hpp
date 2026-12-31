#pragma once
namespace gpu {
// Keep the D3D staging resource alive only for the duration of the upload.
// Validate all strided accesses before mapping or changing texture storage.
struct Unpack140 {
    const void* input;
    const BYTE* data=nullptr;
    size_t limit=0;
    Buffer* store=nullptr;
    U alignment=c->unpack;
    Ptr<Buf> staging;
    vector<BYTE> tight;
    bool mapped=false;
    explicit Unpack140(const void* src):input(src){}
    ~Unpack140(){
        if(mapped)c->io->Unmap(staging.Get(),0);
        c->unpack=alignment;
    }
    bool begin(U unit){
        uintptr_t offset=uintptr_t(input);
        if(bound(GL_PIXEL_UNPACK_BUFFER)){
            store=buffer(GL_PIXEL_UNPACK_BUFFER);
            if(!store)return false;
            if(store->mapped||offset>store->bytes||offset%unit){fail();return false;}
            limit=store->bytes-offset;
        }else limit=SIZE_MAX-offset;
        return true;
    }
    bool span(size_t first,size_t n){
        if(first>limit||n>limit-first){fail();return false;}
        if(!store){
            data=input?static_cast<const BYTE*>(input)+first:nullptr;return true;
        }
        if(!n)return true;
        U off=U(uintptr_t(input)+first);
        if(!store->constants.empty()){data=store->constants.data()+off;return true;}
        if(!store->mem){fail();return false;}
        staging=makeBuffer(U(n),0,nullptr,true);if(!staging)return false;
        D3D11_BOX box={off,0,0,U(off+n),1,1};
        c->io->CopySubresourceRegion(staging.Get(),0,0,0,0,store->mem.Get(),0,&box);
        ++c->stat.copies;
        D3D11_MAPPED_SUBRESOURCE m{};
        if(!valid(c->io->Map(staging.Get(),0,D3D11_MAP_READ,0,&m)))return false;
        ++c->stat.reads;mapped=true;data=static_cast<const BYTE*>(m.pData);return true;
    }
    bool raw(I n,U unit=1){
        if(n<0){fail(GL_INVALID_VALUE);return false;}
        return begin(unit)&&span(0,size_t(n)*unit);
    }
    bool image(I w,I h,I d,E fmt,E type,bool volume=false,bool bits=false){
        if(w<0||h<0||d<0||w>4096||h>4096||d>2048){fail(GL_INVALID_VALUE);return false;}
        auto& p=c->unpack140;
        if(!bound(GL_PIXEL_UNPACK_BUFFER)&&(!input||(!p.row&&!p.rows&&!p.pixels&&
            (!volume||(!p.image&&!p.images))&&!(bits?p.lsb:p.swap)))){
            data=static_cast<const BYTE*>(input);return true;
        }
        U bytes=bits?1:pixelWidth116(fmt,type),unit=bits?1:componentBytes115(type);
        if(!bytes||!unit){fail(GL_INVALID_ENUM);return false;}
        if(!begin(unit))return false;
        if(!w||!h||!d)return true;
        auto width=[&](uint64_t n){return bits?(n+7)/8:n*bytes;};
        uint64_t pitch=(width(p.row?p.row:U(w))+alignment-1)&~uint64_t(alignment-1);
        uint64_t row=width(w),height=volume&&p.image?p.image:U(h);
        uint64_t start=bits?p.pixels/8:uint64_t(p.pixels)*bytes;
        U shift=bits?p.pixels%8:0;
        const uint64_t rowEnd=width(w+shift);
        auto advance=[&](uint64_t count,uint64_t stride){
            if(start>limit||(count&&stride>(limit-start)/count))return false;
            start+=count*stride;return true;
        };
        if(!advance(p.rows,pitch)){fail();return false;}
        const bool planes=volume&&(d>1||p.images);
        if(planes&&pitch>SIZE_MAX/height){fail();return false;}
        uint64_t plane=planes?height*pitch:0;
        if(volume&&!advance(p.images,plane)){fail();return false;}
        auto skip=start;
        if(!advance(d-1,plane)||!advance(h-1,pitch)||!advance(1,rowEnd)){fail();return false;}
        if(!span(size_t(skip),size_t(start-skip)))return false;
        bool swap=!bits&&p.swap&&unit>1;
        if(!swap&&!shift&&!(bits&&p.lsb)&&pitch==((row+alignment-1)&~uint64_t(alignment-1))&&
           (d==1||height==U(h)))return true;
        uint64_t total=row*U(h)*U(d);
        if(total>tight.max_size()){fail(GL_OUT_OF_MEMORY);return false;}
        try{tight.resize(size_t(total));}catch(const std::bad_alloc&){fail(GL_OUT_OF_MEMORY);return false;}
        for(int z=0;z<d;z++)for(int y=0;y<h;y++){
            auto src=data+size_t(z*plane+y*pitch);
            auto dst=tight.data()+size_t((uint64_t(z)*h+y)*row);
            if(bits&&(shift||p.lsb)){
                for(U x=0;x<U(w);++x){
                    U bit=x+shift;
                    if(src[bit/8]&(p.lsb?1u<<(bit%8):128u>>(bit%8)))dst[x/8]|=BYTE(128u>>(x%8));
                }
            }else{
                memcpy(dst,src,size_t(row));
                if(swap)for(U i=0;i<row;i+=unit)std::reverse(dst+i,dst+i+unit);
            }
        }
        c->unpack=1;data=tight.data();return true;
    }
};
static void APIENTRY dCompressedTexImage1D(E t,I l,E f,I w,I b,I n,const void* p){
    Unpack140 src(p);if(!src.raw(n))return;
    raw140CompressedTexImage1D(t,l,f,w,b,n,src.data);
}
static void APIENTRY dCompressedTexImage2D(E t,I l,E f,I w,I h,I b,I n,const void* p){
    Unpack140 src(p);if(!src.raw(n))return;
    raw140CompressedTexImage2D(t,l,f,w,h,b,n,src.data);
}
static void APIENTRY dCompressedTexImage3D(E t,I l,E f,I w,I h,I d,I b,I n,const void* p){
    Unpack140 src(p);if(!src.raw(n))return;
    raw140CompressedTexImage3D(t,l,f,w,h,d,b,n,src.data);
}
static void APIENTRY dCompressedTexSubImage1D(E t,I l,I x,I w,E f,I n,const void* p){
    Unpack140 src(p);if(!src.raw(n))return;
    raw140CompressedTexSubImage1D(t,l,x,w,f,n,src.data);
}
static void APIENTRY dCompressedTexSubImage2D(E t,I l,I x,I y,I w,I h,E f,I n,const void* p){
    Unpack140 src(p);if(!src.raw(n))return;
    raw140CompressedTexSubImage2D(t,l,x,y,w,h,f,n,src.data);
}
static void APIENTRY dCompressedTexSubImage3D(E t,I l,I x,I y,I z,I w,I h,I d,E f,I n,const void* p){
    Unpack140 src(p);if(!src.raw(n))return;
    raw140CompressedTexSubImage3D(t,l,x,y,z,w,h,d,f,n,src.data);
}
static void APIENTRY dTexImage2D(E t,I level,I internal,I w,I h,I border,E fmt,E type,const void* data){
    Unpack140 src(data);if(!src.image(w,h,1,fmt,type))return;
    raw140TexImage2D(t,level,internal,w,h,border,fmt,type,src.data);
}
static void APIENTRY dTexImage3D(E t,I level,I internal,I w,I h,I d,I border,E fmt,E type,const void* data){
    Unpack140 src(data);if(!src.image(w,h,d,fmt,type,true))return;
    raw140TexImage3D(t,level,internal,w,h,d,border,fmt,type,src.data);
}
static void APIENTRY dTexImage1D(E t,I level,I internal,I w,I border,E fmt,E type,const void* data){
    Unpack140 src(data);if(!src.image(w,1,1,fmt,type))return;
    raw140TexImage1D(t,level,internal,w,border,fmt,type,src.data);
}
static void APIENTRY dTexSubImage1D(E t,I l,I x,I w,E f,E k,const void* p){
    Unpack140 src(p);if(!src.image(w,1,1,f,k))return;
    raw140TexSubImage1D(t,l,x,w,f,k,src.data);
}
static void APIENTRY dTexSubImage2D(E t,I l,I x,I y,I w,I h,E f,E k,const void* p){
    Unpack140 src(p);if(!src.image(w,h,1,f,k))return;
    raw140TexSubImage2D(t,l,x,y,w,h,f,k,src.data);
}
static void APIENTRY dTexSubImage3D(E t,I l,I x,I y,I z,I w,I h,I d,E f,E k,const void* p){
    Unpack140 src(p);if(!src.image(w,h,d,f,k,true))return;
    raw140TexSubImage3D(t,l,x,y,z,w,h,d,f,k,src.data);
}
static void APIENTRY dPolygonStipple(const GLubyte* p){
    Unpack140 src(p);if(!src.image(32,32,1,0,0,false,true))return;
    raw140PolygonStipple(reinterpret_cast<const GLubyte*>(src.data));
}
static void APIENTRY dPixelMapfv(E p,I n,const F* v){
    if(n<1||n>4096){fail(GL_INVALID_VALUE);return;}
    Unpack140 src(v);if(!src.raw(n,sizeof(*v)))return;
    raw140PixelMapfv(p,n,reinterpret_cast<const F*>(src.data));
}
static void APIENTRY dPixelMapuiv(E p,I n,const U* v){
    if(n<1||n>4096){fail(GL_INVALID_VALUE);return;}
    Unpack140 src(v);if(!src.raw(n,sizeof(*v)))return;
    raw140PixelMapuiv(p,n,reinterpret_cast<const U*>(src.data));
}
static void APIENTRY dPixelMapusv(E p,I n,const GLushort* v){
    if(n<1||n>4096){fail(GL_INVALID_VALUE);return;}
    Unpack140 src(v);if(!src.raw(n,sizeof(*v)))return;
    raw140PixelMapusv(p,n,reinterpret_cast<const GLushort*>(src.data));
}
static void APIENTRY dDrawPixels(I w,I h,E fmt,E type,const void* data){
    Unpack140 src(data);if(!src.image(w,h,1,fmt,type))return;
    raw140DrawPixels(w,h,fmt,type,src.data);
}
static void APIENTRY dBitmap(I w,I h,F bx,F by,F dx,F dy,const GLubyte* data){
    Unpack140 src(data);if(!src.image(w,h,1,0,0,false,true))return;
    raw140Bitmap(w,h,bx,by,dx,dy,reinterpret_cast<const GLubyte*>(src.data));
}
}
