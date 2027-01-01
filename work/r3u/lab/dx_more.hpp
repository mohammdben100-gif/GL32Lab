#pragma once
namespace gpu {
#include "dx_query91.hpp"
static void APIENTRY dGenQueries(I n,U* ids){
    if(seq(n))while(n--){*ids=c->id++;D3D11_QUERY_DESC d={D3D11_QUERY_OCCLUSION_PREDICATE,0};
        if(!valid(c->dev->CreatePredicate(&d,&c->predicates[*ids])))return;
        d.Query=D3D11_QUERY_OCCLUSION;
        if(!valid(c->dev->CreateQuery(&d,&c->countQueries[*ids])))return;
        ++ids;
    }
}
static void APIENTRY dDeleteQueries(I n,const U* ids){
    if(seq(n))while(n--){U id=*ids++;if(!id)continue;
        if(!id)continue;
        if(c->conditional==id||c->query==id||c->generated91==id||c->written91==id){fail();return;}
        c->results91.erase(id);c->queryTypes91.erase(id);
        c->countQueries.erase(id);c->predicates.erase(id);c->submitted.erase(id);}
}
static void APIENTRY dBeginQuery(E target,U id){
    auto slot=queryBinding91(target);
    if(!slot){fail(GL_INVALID_ENUM);return;}
    if(*slot||!id||id==c->conditional||!c->predicates.count(id)||
       (c->queryTypes91.count(id)&&c->queryTypes91.at(id)!=target)){fail();return;}
    c->queryTypes91[id]=target;c->submitted.erase(id);*slot=id;
    if(target!=GL_SAMPLES_PASSED){c->results91[id]={};return;}
    c->io->Begin(c->countQueries[id].Get());c->io->Begin(c->predicates[id].Get());
}
static void APIENTRY dEndQuery(E target){
    auto slot=queryBinding91(target);
    if(!slot){fail(GL_INVALID_ENUM);return;}
    if(!*slot){fail();return;}
    if(target==GL_SAMPLES_PASSED){c->io->End(c->predicates[*slot].Get());c->io->End(c->countQueries[*slot].Get());}
    c->submitted.insert(*slot);*slot=0;
}
static B APIENTRY dIsQuery(U id){return c->queryTypes91.count(id)!=0;}
static void APIENTRY dGetQueryiv(E target,E name,I* v){
    auto slot=queryBinding91(target);
    if(!slot){fail(GL_INVALID_ENUM);return;}
    if(name==GL_QUERY_COUNTER_BITS)*v=32;else if(name==GL_CURRENT_QUERY)*v=*slot;else fail(GL_INVALID_ENUM);
}
template<class T>static void getQuery(U id,E name,T* v){
    if(!c->submitted.count(id)){fail();return;}
    if(name!=GL_QUERY_RESULT&&name!=GL_QUERY_RESULT_AVAILABLE){fail(GL_INVALID_ENUM);return;}
    if(c->queryTypes91.at(id)!=GL_SAMPLES_PASSED){
        UINT64 count=0;bool ready=resolve91(id,name==GL_QUERY_RESULT,count);
        if(name==GL_QUERY_RESULT_AVAILABLE)*v=ready;
        else if(ready)*v=T(std::min<UINT64>(count,std::numeric_limits<T>::max()));
        return;
    }
    auto obj=c->countQueries.at(id);UINT64 samples=0;ULONGLONG start=GetTickCount64();
    for(;;){
        HRESULT hr=c->io->GetData(obj.Get(),&samples,sizeof samples,0);
        if(!valid(hr))return;
        if(name==GL_QUERY_RESULT_AVAILABLE){*v=hr==S_OK;return;}
        if(hr==S_OK){*v=T(std::min<UINT64>(samples,std::numeric_limits<T>::max()));return;}
        if(GetTickCount64()-start>15000){fail();return;}Sleep(1);
    }
}
static void APIENTRY dGetQueryObjectiv(U id,E p,I* v){getQuery(id,p,v);}
static void APIENTRY dGetQueryObjectuiv(U id,E p,U* v){getQuery(id,p,v);}
static void APIENTRY dBeginConditionalRender(U id,E mode){
    if(mode!=GL_QUERY_WAIT&&mode!=GL_QUERY_NO_WAIT&&mode!=GL_QUERY_BY_REGION_WAIT&&
       mode!=GL_QUERY_BY_REGION_NO_WAIT){fail(GL_INVALID_ENUM);return;}
    if(c->conditional){fail();return;}
    auto type=c->queryTypes91.find(id);
    if(type==c->queryTypes91.end()){fail(GL_INVALID_VALUE);return;}
    if(type->second!=GL_SAMPLES_PASSED||!c->submitted.count(id)){fail();return;}
    // Whole-query predication is valid for either region hint. NO_WAIT
    // permits waiting. The GPU consumes the result without a CPU poll.
    c->conditional=id;c->io->SetPredication(c->predicates.at(id).Get(),FALSE);
}
static void APIENTRY dEndConditionalRender(){
    if(!c->conditional){fail();return;}c->io->SetPredication(nullptr,FALSE);c->conditional=0;
}
static void APIENTRY dClampColor(E target,E mode){
    if(mode!=GL_TRUE&&mode!=GL_FALSE&&mode!=GL_FIXED_ONLY){fail(GL_INVALID_ENUM);return;}
    if(target==GL_CLAMP_READ_COLOR)c->clampRead=mode;
    else if(target==GL_CLAMP_FRAGMENT_COLOR&&c->testProfile!=1){c->clampFragment=mode;c->globals.mask[3]=mode==GL_TRUE;c->params=true;}
    else fail(GL_INVALID_ENUM);
}
static void APIENTRY raw140TexImage1D(E t,I level,I internal,I w,I border,E fmt,E type,const void* data){
    if(t!=GL_TEXTURE_1D){fail(GL_INVALID_ENUM);return;}
    texImage(t,level,internal,w,1,1,border,fmt,type,data);
}
static void APIENTRY dFramebufferTexture1D(E t,E a,E tt,U tex,I level){
    if(tt!=GL_TEXTURE_1D){fail(GL_INVALID_ENUM);return;}attach(t,a,tt,tex,level,0,false);
}
static void APIENTRY dGenerateMipmap(E t){
    if(t!=GL_TEXTURE_2D){fail(GL_INVALID_ENUM);return;}
    auto im=image(t);if(!im||!im->srv||im->fmt!=DXGI_FORMAT_R8G8B8A8_UNORM){fail();return;}
    c->io->OMSetRenderTargets(0,nullptr,nullptr);
    c->io->GenerateMips(im->srv.Get());c->dirty=true;
}
static void sampleQuery153(E t,I level,E p,I* out){
    if(level!=0){fail(GL_INVALID_VALUE);return;}
    Context::SampleLevel153 state;
    if(t==GL_PROXY_TEXTURE_2D_MULTISAMPLE||t==GL_PROXY_TEXTURE_2D_MULTISAMPLE_ARRAY){
        state=c->proxy153[t==GL_PROXY_TEXTURE_2D_MULTISAMPLE_ARRAY];
    }else{
        auto im=image(t);if(!im)return;
        if(im->mem)state={I(im->w),I(im->h),I(im->depth),I(im->scaled),
                          glStorageFormat(im->fmt),im->fixed!=0};
    }
    const bool depth=state.internal==GL_DEPTH24_STENCIL8;
    switch(p){
    case GL_TEXTURE_WIDTH:*out=state.w;return;
    case GL_TEXTURE_HEIGHT:*out=state.h;return;
    case GL_TEXTURE_DEPTH:*out=state.depth;return;
    case GL_TEXTURE_INTERNAL_FORMAT:*out=state.internal;return;
    case GL_TEXTURE_SAMPLES:*out=state.samples;return;
    case GL_TEXTURE_FIXED_SAMPLE_LOCATIONS:*out=state.fixed;return;
    case GL_TEXTURE_COMPRESSED:case GL_TEXTURE_SHARED_SIZE:*out=0;return;
    case GL_TEXTURE_COMPRESSED_IMAGE_SIZE:fail(GL_INVALID_OPERATION);return;
    case GL_TEXTURE_DEPTH_SIZE:*out=depth?24:0;return;
    case GL_TEXTURE_STENCIL_SIZE:*out=depth?8:0;return;
    case GL_TEXTURE_DEPTH_TYPE:*out=depth?GL_UNSIGNED_NORMALIZED:GL_NONE;return;
    }
    const auto fmt=bufferFormat146(state.internal);
    const E sizes[]={GL_TEXTURE_RED_SIZE,GL_TEXTURE_GREEN_SIZE,GL_TEXTURE_BLUE_SIZE,GL_TEXTURE_ALPHA_SIZE};
    const E types[]={GL_TEXTURE_RED_TYPE,GL_TEXTURE_GREEN_TYPE,GL_TEXTURE_BLUE_TYPE,GL_TEXTURE_ALPHA_TYPE};
    for(U i=0;i<4;i++){
        if(p==sizes[i]){*out=i<fmt.channels?8*fmt.bytes:0;return;}
        if(p==types[i]){*out=i<fmt.channels?fmt.type:GL_NONE;return;}
    }
    fail(GL_INVALID_ENUM);
}
static void APIENTRY dGetTexLevelParameteriv(E t,I level,E p,I* out){
    if(t==GL_TEXTURE_2D_MULTISAMPLE||t==GL_TEXTURE_2D_MULTISAMPLE_ARRAY||
       t==GL_PROXY_TEXTURE_2D_MULTISAMPLE||t==GL_PROXY_TEXTURE_2D_MULTISAMPLE_ARRAY)
        return sampleQuery153(t,level,p,out);
    bool cube=t>=GL_TEXTURE_CUBE_MAP_POSITIVE_X&&t<=GL_TEXTURE_CUBE_MAP_NEGATIVE_Z;
    auto im=image(cube?GL_TEXTURE_CUBE_MAP:t);if(!im)return;
    if(t==GL_TEXTURE_BUFFER&&!level){
        if(p==GL_TEXTURE_BUFFER_DATA_STORE_BINDING){*out=im->buf;return;}
        if(p==GL_TEXTURE_WIDTH){*out=im->w;return;}
        if(p==GL_TEXTURE_INTERNAL_FORMAT){*out=im->storage86?im->storage86:GL_RGBA8;return;}
        const auto format=bufferFormat146(im->storage86);
        E sizes[]={GL_TEXTURE_RED_SIZE,GL_TEXTURE_GREEN_SIZE,GL_TEXTURE_BLUE_SIZE,GL_TEXTURE_ALPHA_SIZE};
        E types[]={GL_TEXTURE_RED_TYPE,GL_TEXTURE_GREEN_TYPE,GL_TEXTURE_BLUE_TYPE,GL_TEXTURE_ALPHA_TYPE};
        for(U i=0;i<4;++i){
            if(p==sizes[i]){*out=i<format.channels?8*format.bytes:0;return;}
            if(p==types[i]){*out=i<format.channels?format.type:GL_NONE;return;}
        }
    }
    if(im->compressed&&level>=0&&level<=12&&!present160(*im,level,t)){
        if(p==GL_TEXTURE_COMPRESSED_IMAGE_SIZE){fail();return;}
        if(p==GL_TEXTURE_WIDTH||p==GL_TEXTURE_HEIGHT||p==GL_TEXTURE_DEPTH||p==GL_TEXTURE_COMPRESSED){
            *out=0;return;
        }
    }
    if(level<0||U(level)>=im->levels){fail(GL_INVALID_VALUE);return;}
    if(im->compressed){
        const bool signedRG=im->compressed==GL_COMPRESSED_SIGNED_RED_RGTC1||im->compressed==GL_COMPRESSED_SIGNED_RG_RGTC2;
        const bool green=blockBytes(im->compressed)==16;
        switch(p){
        case GL_TEXTURE_RED_TYPE:*out=signedRG?GL_SIGNED_NORMALIZED:GL_UNSIGNED_NORMALIZED;return;
        case GL_TEXTURE_GREEN_TYPE:*out=green?(signedRG?GL_SIGNED_NORMALIZED:GL_UNSIGNED_NORMALIZED):GL_NONE;return;
        case GL_TEXTURE_RED_SIZE:*out=8;return;
        case GL_TEXTURE_GREEN_SIZE:*out=green?8:0;return;
        case GL_TEXTURE_ALPHA_TYPE:case GL_TEXTURE_BLUE_TYPE:case GL_TEXTURE_DEPTH_TYPE:
        case GL_TEXTURE_DEPTH_SIZE:case GL_TEXTURE_STENCIL_SIZE:case GL_TEXTURE_SHARED_SIZE:
        case GL_TEXTURE_ALPHA_SIZE:case GL_TEXTURE_BLUE_SIZE:*out=0;return;
        }
    }
    if(auto st=logical86(*im)){
        if(p==GL_TEXTURE_INTERNAL_FORMAT){*out=st->gl;return;}
        const E sizes[]={GL_TEXTURE_RED_SIZE,GL_TEXTURE_GREEN_SIZE,GL_TEXTURE_BLUE_SIZE,GL_TEXTURE_ALPHA_SIZE};
        const E types[]={GL_TEXTURE_RED_TYPE,GL_TEXTURE_GREEN_TYPE,GL_TEXTURE_BLUE_TYPE,GL_TEXTURE_ALPHA_TYPE};
        for(U i=0;i<4;i++){
            if(p==sizes[i]){*out=i<st->channels?8*st->size:0;return;}
            if(p==types[i]){*out=i<st->channels?(st->sign?GL_INT:GL_UNSIGNED_INT):GL_NONE;return;}
        }
    }
    if(p==GL_TEXTURE_DEPTH_SIZE&&im->depthFormat72)*out=depthBits72(im->depthFormat72);
    else if(p==GL_TEXTURE_INTERNAL_FORMAT&&im->depthFormat72)*out=im->depthFormat72;
    else if(p==GL_TEXTURE_DEPTH&&cube)*out=1;
    else if(p==GL_TEXTURE_SAMPLES)*out=im->scaled;
    else if(p==GL_TEXTURE_FIXED_SAMPLE_LOCATIONS)*out=im->fixed;
    else if(p==GL_TEXTURE_DEPTH_SIZE&&im->scaled)*out=im->fmt==DXGI_FORMAT_R24G8_TYPELESS?24:0;
    else if(p==GL_TEXTURE_STENCIL_SIZE&&im->scaled)*out=im->fmt==DXGI_FORMAT_R24G8_TYPELESS?8:0;
    else if(p==GL_TEXTURE_INTERNAL_FORMAT&&(im->scaled||integer32RGBA67(im->fmt)))*out=glStorageFormat(im->fmt);
    else if(integer32RGBA67(im->fmt)&&(p==GL_TEXTURE_RED_SIZE||p==GL_TEXTURE_GREEN_SIZE||p==GL_TEXTURE_BLUE_SIZE||p==GL_TEXTURE_ALPHA_SIZE))*out=32;
    else if(integer32RGBA67(im->fmt)&&(p==GL_TEXTURE_RED_TYPE||p==GL_TEXTURE_GREEN_TYPE||p==GL_TEXTURE_BLUE_TYPE||p==GL_TEXTURE_ALPHA_TYPE))
        *out=componentClass(im->fmt)=='i'?GL_INT:GL_UNSIGNED_INT;
    else if(p==GL_TEXTURE_WIDTH)*out=std::max(1u,im->w>>level);
    else if(p==GL_TEXTURE_DEPTH)*out=t==GL_TEXTURE_1D_ARRAY?1:mipDepth76(*im,level);
    else if(p==GL_TEXTURE_COMPRESSED)*out=im->compressed!=0;
    else if(p==GL_TEXTURE_COMPRESSED_IMAGE_SIZE&&im->compressed)*out=compressedBytes158(*im,level);
    else if(p==GL_TEXTURE_COMPRESSED_IMAGE_SIZE)fail();
    else if(p==GL_TEXTURE_INTERNAL_FORMAT&&im->compressed)*out=im->compressed;
    else if(p==GL_TEXTURE_HEIGHT)*out=t==GL_TEXTURE_1D_ARRAY?im->depth:std::max(1u,im->h>>level);
    else fail(GL_INVALID_ENUM);
}
#include "dx_volume66.hpp"
// Preserve raw signed or unsigned texels. Only flip spatial rows, never
// layers. Read volumes in bounded slabs to keep staging storage modest.
static void readTyped70(Image& im,E target,U bytes,void* data,U level=0,Transfer86 tr={},Color132 color={}){
    const U w=std::max(1u,im.w>>level),h=std::max(1u,im.h>>level),depth=mipDepth76(im,level);
    const U row=w*bytes;
    const auto st=tr.stride()?logical86(im):nullptr;
    const size_t stride=((st?w*tr.stride():color.stride()?w*color.stride():row)+c->pack-1)&~size_t(c->pack-1);
    if(!h||!w||!depth||stride>SIZE_MAX/h/depth){fail(GL_OUT_OF_MEMORY);return;}
    Ptr<ID3D11Resource> staging;U step=1;
    if(target==GL_TEXTURE_1D){
        D3D11_TEXTURE1D_DESC d={w,1,1,im.fmt,D3D11_USAGE_STAGING,0,D3D11_CPU_ACCESS_READ,0};
        Ptr<ID3D11Texture1D> tex;if(!valid(c->dev->CreateTexture1D(&d,nullptr,&tex)))return;staging=tex;
    }else if(target==GL_TEXTURE_3D){
        step=std::min({depth,256u,std::max(1u,U((8u<<20)/row/h))});
        D3D11_TEXTURE3D_DESC d={w,h,step,1,im.fmt,D3D11_USAGE_STAGING,0,D3D11_CPU_ACCESS_READ,0};
        Ptr<ID3D11Texture3D> tex;if(!valid(c->dev->CreateTexture3D(&d,nullptr,&tex)))return;staging=tex;
    }else{
        D3D11_TEXTURE2D_DESC d={w,h,1,1,im.fmt,{1,0},D3D11_USAGE_STAGING,0,D3D11_CPU_ACCESS_READ,0};
        Ptr<Tex> tex;if(!valid(c->dev->CreateTexture2D(&d,nullptr,&tex)))return;staging=tex;
    }
    for(U base=0;base<depth;base+=step){
        U count=std::min(step,depth-base),z=target==GL_TEXTURE_3D?base:0;
        D3D11_BOX region={0,0,z,w,h,z+count};
        c->io->CopySubresourceRegion(staging.Get(),0,0,0,0,im.mem.Get(),level+(target==GL_TEXTURE_3D?0:base*im.levels),&region);
        D3D11_MAPPED_SUBRESOURCE m{};
        if(!valid(c->io->Map(staging.Get(),0,D3D11_MAP_READ,0,&m)))return;
        for(U k=0;k<count;k++)for(U y=0;y<h;y++){
            auto dst=(BYTE*)data+(size_t(base+k)*h+y)*stride;
            auto src=(BYTE*)m.pData+size_t(k)*m.DepthPitch+size_t(h-1-y)*m.RowPitch;
            if(st)pixels86(*st,tr,src,dst,w,false);
            else if(color.stride())colorRow132(color,src,dst,w,false);
            else memcpy(dst,src,row);
        }
        c->io->Unmap(staging.Get(),0);++c->stat.reads;++c->stat.copies;
    }
}
static void getTexRaw116(E t,I level,E fmt,E type,void* data){
    bool cube=t>=GL_TEXTURE_CUBE_MAP_POSITIVE_X&&t<=GL_TEXTURE_CUBE_MAP_NEGATIVE_Z;
    auto im=image(cube?GL_TEXTURE_CUBE_MAP:t);if(!im)return;
    if(im->compressed&&im->mem&&data){
        if(!present160(*im,level,t)){fail();return;}
        return unpackBlocks159(*im,t,level,fmt,type,data);
    }
    bool depth=im->depthFormat72&&fmt==GL_DEPTH_COMPONENT&&type==GL_FLOAT;
    Color132 color=im->fmt==DXGI_FORMAT_R8G8B8A8_UNORM?color132(fmt,type):Color132{};
    if(!cube&&t!=GL_TEXTURE_BUFFER&&U(level)<im->levels&&im->mem&&data&&!im->scaled){
        if(auto st=logical86(*im)){
            auto tr=channels86(fmt,type);
            if(!tr.stride()){fail();return;}
            return readTyped70(*im,t,st->bytes(),data,level,tr);
        }
    }
    if(!cube&&t!=GL_TEXTURE_BUFFER&&im->fmt==DXGI_FORMAT_R32G32B32A32_FLOAT&&fmt==GL_RGBA&&type==GL_FLOAT&&U(level)<im->levels&&im->mem&&data&&!im->scaled)
        return readTyped70(*im,t,16,data,level);
    if((t==GL_TEXTURE_1D||t==GL_TEXTURE_1D_ARRAY||t==GL_TEXTURE_2D_ARRAY||t==GL_TEXTURE_3D)&&U(level)<im->levels&&im->mem&&data){
        if(depth)return readTyped70(*im,t,4,data);
        if(integerPixels67(im->fmt,fmt,type))return readTyped70(*im,t,16,data,level);
        if(color.stride()&&(t!=GL_TEXTURE_3D||level||
              (im->depth<=512&&(fmt!=GL_RGBA||type!=GL_UNSIGNED_BYTE))))
            return readTyped70(*im,t,4,data,level,{},color);
    }
    if(t==GL_TEXTURE_3D&&!level&&im->mem&&im->fmt==DXGI_FORMAT_R8G8B8A8_UNORM&&fmt==GL_RGBA&&type==GL_UNSIGNED_BYTE&&data){
       if(im->depth>512)return readVolume66(*im,data);
       // Tall, narrow volumes sample correctly but mapping a staging texture
       // deeper than 512 aliases planes on the Intel ICD. Read bounded slabs.
       U slab=std::min(im->depth,std::max(1u,std::min(512u,(8u<<20)/(4u*im->w*im->h))));
       D3D11_TEXTURE3D_DESC shape={im->w,im->h,slab,1,im->fmt,D3D11_USAGE_STAGING,0,D3D11_CPU_ACCESS_READ,0};
       Ptr<ID3D11Texture3D> read;
       if(!valid(c->dev->CreateTexture3D(&shape,nullptr,&read)))return;
       size_t stride=(im->w*4+c->pack-1)&~(c->pack-1);
       for(U start=0;start<im->depth;start+=slab){
           U count=std::min(im->depth-start,slab);
           D3D11_BOX box={0,0,start,im->w,im->h,start+count};
           if(slab==im->depth)c->io->CopyResource(read.Get(),im->mem.Get());
           else c->io->CopySubresourceRegion(read.Get(),0,0,0,0,im->mem.Get(),0,&box);
           D3D11_MAPPED_SUBRESOURCE mapped={};
           if(!valid(c->io->Map(read.Get(),0,D3D11_MAP_READ,0,&mapped)))return;
           for(U z=0;z<count;z++)for(U y=0;y<im->h;y++)
               memcpy((BYTE*)data+((size_t(z)+start)*im->h+y)*stride,(BYTE*)mapped.pData+size_t(z)*mapped.DepthPitch+(im->h-1-y)*mapped.RowPitch,im->w*4);
           c->io->Unmap(read.Get(),0);++c->stat.reads;
       }
       return;
    }
    bool integer=integerPixels67(im->fmt,fmt,type);
    if((!cube&&t!=GL_TEXTURE_2D&&t!=GL_TEXTURE_RECTANGLE)||level<0||U(level)>=im->levels||!im->mem||!data||
       (!depth&&!integer&&!color.stride())){fail();return;}
    U w=std::max(1u,im->w>>level),h=std::max(1u,im->h>>level);
    D3D11_TEXTURE2D_DESC td={w,h,1,1,im->fmt,{1,0},D3D11_USAGE_STAGING,0,D3D11_CPU_ACCESS_READ,0};
    Ptr<Tex> read;if(!valid(c->dev->CreateTexture2D(&td,nullptr,&read)))return;
    U part=cube?(t-GL_TEXTURE_CUBE_MAP_POSITIVE_X)*im->levels+U(level):U(level);
    c->io->CopySubresourceRegion(read.Get(),0,0,0,0,im->mem.Get(),part,nullptr);
    D3D11_MAPPED_SUBRESOURCE m={};if(!valid(c->io->Map(read.Get(),0,D3D11_MAP_READ,0,&m)))return;
    U bytes=w*(integer?16:color.stride()?color.stride():4);
    for(U j=0;j<h;j++){
        auto dst=(BYTE*)data+size_t(j)*((bytes+c->pack-1)&~(c->pack-1));
        auto src=(BYTE*)m.pData+size_t(cube?j:h-1-j)*m.RowPitch;
        if(color.stride())colorRow132(color,src,dst,w,false);else memcpy(dst,src,bytes);
    }
    c->io->Unmap(read.Get(),0);++c->stat.reads;
}
static void APIENTRY dGetTexImage(E t,I level,E fmt,E type,void* data){
    bool face=t>=GL_TEXTURE_CUBE_MAP_POSITIVE_X&&t<=GL_TEXTURE_CUBE_MAP_NEGATIVE_Z;
    if(!face&&(t==GL_TEXTURE_CUBE_MAP||!parameterTarget155(t))){fail(GL_INVALID_ENUM);return;}
    if(level<0||level>12||(t==GL_TEXTURE_RECTANGLE&&level)){fail(GL_INVALID_VALUE);return;}
    if(fmt==GL_STENCIL_INDEX){fail(GL_INVALID_ENUM);return;}
    if(ordinaryPack116())return getTexRaw116(t,level,fmt,type,data);
    bool cube=face;
    auto im=image(cube?GL_TEXTURE_CUBE_MAP:t);if(!im)return;
    if(level<0||U(level)>=im->levels||!im->mem||im->scaled||t==GL_TEXTURE_BUFFER){fail();return;}
    bool images=t==GL_TEXTURE_3D||t==GL_TEXTURE_2D_ARRAY;
    U w=std::max(1u,im->w>>level),h=t==GL_TEXTURE_1D_ARRAY?im->depth:std::max(1u,im->h>>level);
    U d=images?mipDepth76(*im,U(level)):1u;
    packOutput116(data,w,h,d,pixelWidth116(fmt,type),componentBytes115(type),images,false,
        [&](void* dst){getTexRaw116(t,level,fmt,type,dst);});
}
}
