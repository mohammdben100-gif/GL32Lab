#pragma once
// Included inside gpu. GL pack parameters are context state. Offsets into a
// bound pixel buffer are never interpreted as pointers, including offset 0.
static U* packParam116(E p){
    switch(p){
    case GL_UNPACK_ROW_LENGTH:return &c->unpack140.row;
    case GL_UNPACK_IMAGE_HEIGHT:return &c->unpack140.image;
    case GL_UNPACK_SKIP_ROWS:return &c->unpack140.rows;
    case GL_UNPACK_SKIP_PIXELS:return &c->unpack140.pixels;
    case GL_UNPACK_SKIP_IMAGES:return &c->unpack140.images;
    case GL_UNPACK_SWAP_BYTES:return &c->unpack140.swap;
    case GL_UNPACK_LSB_FIRST:return &c->unpack140.lsb;
    case GL_PACK_ROW_LENGTH:return &c->pack116.row;
    case GL_PACK_IMAGE_HEIGHT:return &c->pack116.image;
    case GL_PACK_SKIP_ROWS:return &c->pack116.rows;
    case GL_PACK_SKIP_PIXELS:return &c->pack116.pixels;
    case GL_PACK_SKIP_IMAGES:return &c->pack116.images;
    case GL_PACK_SWAP_BYTES:return &c->pack116.swap;
    case GL_PACK_LSB_FIRST:return &c->pack116.lsb;
    default:return nullptr;
    }
}
static bool ordinaryPack116(){
    const auto& p=c->pack116;
    return !p.row&&!p.image&&!p.rows&&!p.pixels&&!p.images&&!p.swap&&
           !bound(GL_PIXEL_PACK_BUFFER);
}
static U pixelWidth116(E fmt,E type){
    if(fmt==GL_DEPTH_STENCIL)return type==GL_FLOAT_32_UNSIGNED_INT_24_8_REV?8u:type==GL_UNSIGNED_INT_24_8?4u:0u;
    if(fmt==GL_STENCIL_INDEX||fmt==GL_DEPTH_COMPONENT)return componentBytes115(type);
    if(auto width=color132(fmt,type).stride())return width;
    return channels86(fmt,type).stride();
}
// Check the last byte before staging any output. Keep the original driver
// readback path for contiguous client arrays. Only scatter into user-selected
// slots. Padding and skipped bytes are never fetched from the destination.
template<class Read>
static void packOutput116(void* data,U w,U h,U layers,U bytes,U unit,bool images,bool compressed,Read read){
    if(!bytes||!unit){fail(GL_INVALID_ENUM);return;}
    if(!w||!h||!layers)return;
    const auto& p=c->pack116;
    U id=bound(GL_PIXEL_PACK_BUFFER);
    uintptr_t offset=reinterpret_cast<uintptr_t>(data);
    if(id){
        auto b=buffer(GL_PIXEL_PACK_BUFFER);
        if(!b)return;
        if(b->mapped||offset%unit||offset>b->bytes){fail();return;}
    }else if(!data){fail(GL_INVALID_VALUE);return;}
    size_t limit=id?size_t(c->buffers.at(id).bytes)-offset:SIZE_MAX-offset;
    const uint64_t row=uint64_t(w)*bytes;
    const U align=compressed?1:c->pack;
    const uint64_t pitch=compressed?row:((uint64_t(p.row?p.row:w)*bytes+align-1)&~uint64_t(align-1));
    const uint64_t height=images&&p.image?p.image:h;
    uint64_t start=compressed?0:uint64_t(p.pixels)*bytes;
    auto extend=[&](uint64_t count,uint64_t stride){
        if(start>limit||(count&&stride>(limit-start)/count))return false;
        start+=count*stride;return true;
    };
    if(!extend(compressed?0:p.rows,pitch)||height>SIZE_MAX/pitch){fail();return;}
    uint64_t plane=height*pitch;
    if(!extend(images?p.images:0,plane)){fail();return;}
    size_t skip=size_t(start);
    if(!extend(layers-1,plane)||!extend(h-1,pitch)||!extend(1,row)){fail();return;}
    bool swap=!compressed&&p.swap&&unit>1;
    if(!id&&!swap&&pitch==((row+c->pack-1)&~uint64_t(c->pack-1))&&
       (layers==1||height==h)){
        read(static_cast<BYTE*>(data)+skip);return;
    }
    if(row>SIZE_MAX/h/layers){fail(GL_OUT_OF_MEMORY);return;}
    const size_t total=size_t(row)*h*layers;
    vector<BYTE> tight;
    if(total>tight.max_size()){fail(GL_OUT_OF_MEMORY);return;}
    try{tight.resize(total);}catch(const std::bad_alloc&){fail(GL_OUT_OF_MEMORY);return;}
    // Preserve an older pending GL error, but do not publish a failed transfer.
    const U alignment=c->pack;const E prior=c->error;
    c->pack=1;c->error=0;
    read(tight.data());
    c->pack=alignment;
    E err=c->error;if(prior)c->error=prior;
    if(err)return;
    if(swap)for(size_t i=0;i<total;i+=unit)std::reverse(tight.data()+i,tight.data()+i+unit);
    if(id&&row==pitch&&(layers==1||height==h)){
        dBufferSubData(GL_PIXEL_PACK_BUFFER,GLintptr(offset+skip),GLsizeiptr(total),tight.data());return;
    }
    for(U z=0;z<layers;z++)for(U y=0;y<h;y++){
        size_t pos=skip+size_t(z*plane+y*pitch);
        auto ptr=tight.data()+size_t((uint64_t(z)*h+y)*row);
        if(id)dBufferSubData(GL_PIXEL_PACK_BUFFER,GLintptr(offset+pos),GLsizeiptr(row),ptr);
        else memcpy(static_cast<BYTE*>(data)+pos,ptr,size_t(row));
    }
}
