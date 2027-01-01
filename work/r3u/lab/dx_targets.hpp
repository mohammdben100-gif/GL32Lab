#pragma once
namespace gpu {
static void APIENTRY dGenTextures(I n,U* ids){if(seq(n))while(n--){*ids=c->id++;c->textures[*ids++];}}
static void APIENTRY dBindTexture(E t,U id){
    if(t!=GL_TEXTURE_RECTANGLE&&t!=GL_TEXTURE_1D&&t!=GL_TEXTURE_CUBE_MAP&&t!=GL_TEXTURE_2D&&t!=GL_TEXTURE_3D&&t!=GL_TEXTURE_2D_ARRAY&&t!=GL_TEXTURE_1D_ARRAY&&t!=GL_TEXTURE_BUFFER&&
       !(ssaa&&(t==GL_TEXTURE_2D_MULTISAMPLE||t==GL_TEXTURE_2D_MULTISAMPLE_ARRAY))){fail(GL_INVALID_ENUM);return;}
    if(id&&c->group->deletedTextures.count(id)){fail();return;}
    if(id){auto& img=c->textures[id];if(img.target&&img.target!=t){fail();return;}if(!img.target&&t==GL_TEXTURE_RECTANGLE){img.min=GL_LINEAR;img.wrap[0]=img.wrap[1]=img.wrap[2]=GL_CLAMP_TO_EDGE;}img.target=t;}
    c->texture[t]=id;c->dirty=true;
    if(!c->group->deletedTextures.empty())c->group->collect();
}
static void APIENTRY dDeleteTextures(I n,const U* ids){
    if(seq(n))while(n--){U id=*ids++;if(!id||c->renderbuffers.count(id)||!c->textures.count(id)||c->group->deletedTextures.count(id))continue;
        for(auto& bank:c->units)for(auto& [t,b]:bank)if(b==id)b=0;
        for(auto& [t,b]:c->texture)if(b==id)b=0;
        for(auto& [k,f]:c->fb)if(k&&(k==c->read||k==c->draw)){
            for(auto& target:f.extra)if(target&&target->tex==id)target.reset();
            if(f.dsId==id){f.depth.Reset();f.dsId=0;}
            if(f.tex==id){f.tex=0;f.scaled=0;f.view.Reset();f.source.Reset();}
        }
        c->group->deletedTextures.insert(id);c->group->collect();c->dirty=true;}
}
static Image* image(E target){
    U id=c->texture[target];if(!id){fail();return nullptr;}return &c->textures[id];
}
#include "dx_depthtex72.hpp"
#include "dx_mip76.hpp"
#include "dx_format86.hpp"
static DXGI_FORMAT format(E internal){
    if(auto info=storage86(internal))return info->dx;
    switch(internal){case GL_RGBA:case GL_RGBA8:return DXGI_FORMAT_R8G8B8A8_UNORM;
    case GL_RGBA8UI:return DXGI_FORMAT_R8G8B8A8_UINT;case GL_RGBA8I:return DXGI_FORMAT_R8G8B8A8_SINT;
    case GL_RGBA32UI:return DXGI_FORMAT_R32G32B32A32_UINT;
    case GL_RGBA32I:return DXGI_FORMAT_R32G32B32A32_SINT;
    case GL_RGBA32F:return DXGI_FORMAT_R32G32B32A32_FLOAT;
    case GL_R32UI:return DXGI_FORMAT_R32_UINT;default:return DXGI_FORMAT_UNKNOWN;}
}
static bool integer32RGBA67(DXGI_FORMAT f){
    return f==DXGI_FORMAT_R32G32B32A32_UINT||f==DXGI_FORMAT_R32G32B32A32_SINT;
}
static bool integerPixels67(DXGI_FORMAT f,E fmt,E type){
    return fmt==GL_RGBA_INTEGER&&((f==DXGI_FORMAT_R32G32B32A32_UINT&&type==GL_UNSIGNED_INT)||
        (f==DXGI_FORMAT_R32G32B32A32_SINT&&type==GL_INT));
}
static bool pixelsValid(DXGI_FORMAT,E,E);
static void uploadPixels(E,I,I,I,I,I,I,I,E,E,const void*);
static void texImage(E t,I level,I internal,I w,I h,I dep,I border,E fmt,E type,const void* data){
    if(depthBits72(internal))return depthImage72(t,level,internal,w,h,dep,border,fmt,type,data);
    auto im=image(t);if(!im)return;
    auto f=format(internal);
    if(level>0&&im->mem&&(t==GL_TEXTURE_1D||t==GL_TEXTURE_2D||t==GL_TEXTURE_3D||t==GL_TEXTURE_1D_ARRAY||t==GL_TEXTURE_2D_ARRAY)){
        U count=mipCount76(*im);
        if(border||U(level)>=count||w!=I(std::max(1u,im->w>>level))||h!=I(std::max(1u,im->h>>level))||U(dep)!=mipDepth76(*im,level)){
            fail(GL_INVALID_VALUE);return;
        }
        if(f!=im->fmt||(im->storage86?E(internal)!=im->storage86||!channels86(fmt,type).stride():!pixelsValid(f,fmt,type))){fail();return;}
        if(!expandMip76(*im,count))return;
        if(data)uploadPixels(t,level,0,0,0,w,h,dep,fmt,type,data);
        return;
    }
    if(level||border||w<1||h<1||dep<1||
       (t==GL_TEXTURE_3D?(U(w)>maxVolume66||U(h)>maxVolume66||U(dep)>maxVolume66):(w>4096||h>4096||dep>512))){fail(GL_INVALID_VALUE);return;}
    if(storage86(internal)){
        if((t!=GL_TEXTURE_RECTANGLE&&t!=GL_TEXTURE_1D&&t!=GL_TEXTURE_2D&&t!=GL_TEXTURE_3D&&t!=GL_TEXTURE_2D_ARRAY&&t!=GL_TEXTURE_1D_ARRAY)||!channels86(fmt,type).stride()){fail();return;}
    }else if((t!=GL_TEXTURE_RECTANGLE&&t!=GL_TEXTURE_2D&&t!=GL_TEXTURE_2D_ARRAY&&t!=GL_TEXTURE_1D_ARRAY&&t!=GL_TEXTURE_3D&&t!=GL_TEXTURE_1D)||f==DXGI_FORMAT_UNKNOWN||f==DXGI_FORMAT_R32_UINT||(data&&!pixelsValid(f,fmt,type))||
       (fmt!=GL_RGBA&&fmt!=GL_RGBA_INTEGER)||(type!=GL_UNSIGNED_BYTE&&type!=GL_BYTE&&type!=GL_FLOAT)){fail();return;}
    for(auto& [k,b]:c->fb)if(k&&b.uses(c->texture[t])){fail();return;}
    Ptr<ID3D11Resource> res;
    im->levels=1;im->compressed=0;im->srv.Reset();
    if(t==GL_TEXTURE_1D){
        D3D11_TEXTURE1D_DESC d={(U)w,1,1,f,D3D11_USAGE_DEFAULT,D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE,0,0};
        Ptr<ID3D11Texture1D> x;if(!valid(c->dev->CreateTexture1D(&d,nullptr,&x)))return;res=x;
    }else if(t==GL_TEXTURE_3D){
        D3D11_TEXTURE3D_DESC d={(U)w,(U)h,(U)dep,1,f,D3D11_USAGE_DEFAULT,D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE,0,0};
        Ptr<ID3D11Texture3D> x;if(!valid(c->dev->CreateTexture3D(&d,nullptr,&x)))return;res=x;
    }else{
        D3D11_TEXTURE2D_DESC d={(U)w,(U)h,1,(U)dep,f,{1,0},D3D11_USAGE_DEFAULT,D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE,0,0};
        if(t==GL_TEXTURE_2D&&f==DXGI_FORMAT_R8G8B8A8_UNORM){d.MipLevels=0;d.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;}
        Ptr<Tex> x;if(!valid(c->dev->CreateTexture2D(&d,nullptr,&x)))return;res=x;
        x->GetDesc(&d);im->levels=d.MipLevels;
        if(d.MiscFlags&D3D11_RESOURCE_MISC_GENERATE_MIPS)if(!valid(c->dev->CreateShaderResourceView(x.Get(),nullptr,&im->srv)))return;
    }
    if(!im->srv&&(f==DXGI_FORMAT_R8G8B8A8_UNORM||f==DXGI_FORMAT_R32G32B32A32_FLOAT||storage86(internal)||
       f==DXGI_FORMAT_R8G8B8A8_UINT||f==DXGI_FORMAT_R8G8B8A8_SINT)){
        if(t==GL_TEXTURE_2D_ARRAY||t==GL_TEXTURE_1D_ARRAY){
            D3D11_SHADER_RESOURCE_VIEW_DESC sd{};sd.Format=f;sd.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
            sd.Texture2DArray.MipLevels=im->levels;sd.Texture2DArray.ArraySize=dep;
            if(!valid(c->dev->CreateShaderResourceView(res.Get(),&sd,&im->srv)))return;
        }else if(!valid(c->dev->CreateShaderResourceView(res.Get(),nullptr,&im->srv)))return;
    }
    im->storage86=storage86(internal)?E(internal):0;
    im->depthFormat72=0;im->mem=res;im->w=w;im->h=h;im->depth=dep;im->fmt=f;c->dirty=true;im->sampler.Reset();
    if(data)uploadPixels(t,level,0,0,0,w,h,dep,fmt,type,data);
}
static void APIENTRY raw140TexImage2D(E t,I level,I internal,I w,I h,I border,E fmt,E type,const void* data){
    if(t==GL_TEXTURE_1D_ARRAY){texImage(t,level,internal,w,1,h,border,fmt,type,data);return;}
    if(t<GL_TEXTURE_CUBE_MAP_POSITIVE_X||t>GL_TEXTURE_CUBE_MAP_NEGATIVE_Z){texImage(t,level,internal,w,h,1,border,fmt,type,data);return;}
    if(depthBits72(internal))return depthImage72(t,level,internal,w,h,1,border,fmt,type,data);
    auto im=image(GL_TEXTURE_CUBE_MAP);if(!im)return;
    if(level||border||w<=0||w!=h||w>4096){fail(GL_INVALID_VALUE);return;}
    auto storage=format(internal);bool typed=integerPixels67(storage,fmt,type);
    if(!typed&&((internal!=GL_RGBA8&&internal!=GL_RGBA)||fmt!=GL_RGBA||type!=GL_UNSIGNED_BYTE)){fail(GL_INVALID_ENUM);return;}
    if(im->mem&&(im->w!=U(w)||im->fmt!=storage)){fail();return;}
    if(!im->mem){
        D3D11_TEXTURE2D_DESC desc={U(w),U(h),1,6,storage,{1,0},D3D11_USAGE_DEFAULT,
            D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET,0,0};
        Ptr<Tex> tex;Ptr<ID3D11ShaderResourceView> view;
        if(!valid(c->dev->CreateTexture2D(&desc,nullptr,&tex))||!valid(c->dev->CreateShaderResourceView(tex.Get(),nullptr,&view)))return;
        im->mem=tex;im->srv=view;im->w=w;im->h=h;im->depth=6;im->levels=1;im->fmt=desc.Format;
    }
    U face=t-GL_TEXTURE_CUBE_MAP_POSITIVE_X;
    if(data){
        U pitch=(U(w)*(typed?16:4)+c->unpack-1)&~(c->unpack-1);
        c->io->UpdateSubresource(im->mem.Get(),face,nullptr,data,pitch,0);++c->stat.uploads;
    }
    if(data&&im->cubeSample108)im->cubeDirty108|=1u<<face;
    im->cubeFaces|=1u<<face;c->dirty=true;
}
static void APIENTRY raw140TexImage3D(E t,I level,I internal,I w,I h,I d,I border,E fmt,E type,const void* data){texImage(t,level,internal,w,h,d,border,fmt,type,data);}
// GL 3.2 table 3.15. Use native typed FL10 buffer views. RGB and
// three-component integer texture formats do not exist for this target.
struct BufferFormat146 {
    E gl;DXGI_FORMAT dx;U channels,bytes;E type;
};
static BufferFormat146 bufferFormat146(E internal){
    if(auto i=storage86(internal);i&&i->channels!=3)
        return {internal,i->dx,i->channels,i->size,E(i->sign?GL_INT:GL_UNSIGNED_INT)};
#define BUFFER146(n,k,f,t) \
    {GL_R##n##k,DXGI_FORMAT_R##n##_##f,1,n/8,t}, \
    {GL_RG##n##k,DXGI_FORMAT_R##n##G##n##_##f,2,n/8,t}, \
    {GL_RGBA##n##k,DXGI_FORMAT_R##n##G##n##B##n##A##n##_##f,4,n/8,t}
    static constexpr BufferFormat146 formats[]={
        BUFFER146(8,,UNORM,GL_UNSIGNED_NORMALIZED),
        BUFFER146(16,,UNORM,GL_UNSIGNED_NORMALIZED),
        BUFFER146(16,F,FLOAT,GL_FLOAT),
        BUFFER146(32,F,FLOAT,GL_FLOAT)
    };
#undef BUFFER146
    for(auto& f:formats)if(f.gl==internal)return f;
    return {};
}
static void APIENTRY dTexBuffer(E t,E internal,U id){
    const auto fmt=bufferFormat146(internal);
    if(t!=GL_TEXTURE_BUFFER||!fmt.gl){fail(GL_INVALID_ENUM);return;}
    auto im=image(t);if(!im)return;
    U width=0,stride=fmt.channels*fmt.bytes;
    Ptr<ID3D11ShaderResourceView> view;
    if(id){
        auto it=c->buffers.find(id);
        if(it==c->buffers.end()||!it->second.alive||c->group->deletedBuffers.count(id)){fail();return;}
        auto& b=it->second;
        width=texelCount146(b.bytes,stride);
        if(b.bytes){
            if(!bufferRole134(b,id,D3D11_BIND_SHADER_RESOURCE))return;
        }else b.flags|=D3D11_BIND_SHADER_RESOURCE;
        if(width){
            D3D11_SHADER_RESOURCE_VIEW_DESC d={};d.Format=fmt.dx;
            d.ViewDimension=D3D11_SRV_DIMENSION_BUFFER;d.Buffer.NumElements=width;
            if(!valid(c->dev->CreateShaderResourceView(b.mem.Get(),&d,&view)))return;
        }
    }
    im->srv=std::move(view);im->buf=id;im->w=width;im->fmt=fmt.dx;
    im->storage86=internal;im->texel146=stride;
    for(auto peer:c->group->members)peer->dirty=true;
    if(!c->group->deletedBuffers.empty())c->group->collect();
}
static bool parameterTarget155(E t){
    return t==GL_TEXTURE_RECTANGLE||t==GL_TEXTURE_1D||t==GL_TEXTURE_2D||t==GL_TEXTURE_3D||
           t==GL_TEXTURE_CUBE_MAP||t==GL_TEXTURE_2D_ARRAY||t==GL_TEXTURE_1D_ARRAY;
}
static void borderColor(E t,void* data,bool set){
    if(!parameterTarget155(t)){fail(GL_INVALID_ENUM);return;}
    auto im=image(t);if(!im)return;
    if(set){
        if(memcmp(im->border,data,16)){memcpy(im->border,data,16);im->sampler.Reset();c->dirty=true;}
    }else memcpy(data,im->border,16);
}
// The I variants preserve all four integer lanes for the border. Other
// parameter names use the same scalar state and validation as the iv API.
static void APIENTRY dTexParameteri(E,E,I);
template<class T>static void scalarQuery155(E,E,T*);
static void APIENTRY dTexParameterIiv(E t,E p,const I* v){
    if(p==GL_TEXTURE_BORDER_COLOR)return borderColor(t,(void*)v,true);
    dTexParameteri(t,p,*v);
}
static void APIENTRY dTexParameterIuiv(E t,E p,const U* v){
    if(p==GL_TEXTURE_BORDER_COLOR)return borderColor(t,(void*)v,true);
    dTexParameteri(t,p,I(*v));
}
static void APIENTRY dGetTexParameterIiv(E t,E p,I* v){
    if(p==GL_TEXTURE_BORDER_COLOR)return borderColor(t,v,false);
    scalarQuery155(t,p,v);
}
static void APIENTRY dGetTexParameterIuiv(E t,E p,U* v){
    if(p==GL_TEXTURE_BORDER_COLOR)return borderColor(t,v,false);
    scalarQuery155(t,p,v);
}
static void APIENTRY dGenFramebuffers(I n,U* ids){if(seq(n))while(n--){*ids=c->id++;c->fb[*ids++];}}
static void APIENTRY dBindFramebuffer(E t,U id){
    if(!c->fb.count(id)){fail();return;}
    if(t==GL_FRAMEBUFFER||t==GL_DRAW_FRAMEBUFFER)c->draw=id;
    if(t==GL_FRAMEBUFFER||t==GL_READ_FRAMEBUFFER)c->read=id;
    if(t!=GL_FRAMEBUFFER&&t!=GL_READ_FRAMEBUFFER&&t!=GL_DRAW_FRAMEBUFFER){fail(GL_INVALID_ENUM);return;}
    if(id)c->initializedFbo.insert(id);
    if(t!=GL_READ_FRAMEBUFFER)c->targetDirty=true;
}
static B APIENTRY dIsFramebuffer(U id){return c->initializedFbo.count(id)!=0;}
static void APIENTRY dDeleteFramebuffers(I n,const U* ids){
    if(seq(n))while(n--){U id=*ids++;if(!id)continue;if(c->draw==id)c->draw=0;if(c->read==id)c->read=0;c->fb.erase(id);c->initializedFbo.erase(id);c->dirty=true;}
}
static bool arrayDepth75(Image& im,bool layered);
static void depthWrite75(const FB& f){
    if(!f.dsId||!c->textures.count(f.dsId))return;
    auto& im=c->textures.at(f.dsId);
    if(!im.planes75.empty()&&im.srv){
        im.srv.Reset();
        for(auto* peer:c->group->members)peer->dirty=true;
    }
}
// On Intel 8.15.10.2057 a per-face RTV on a TEXTURECUBE can clear face zero
// regardless of FirstArraySlice. Keep the original cube SRV for filtering,
// and allocate an ordinary array only for cubes used as render targets.
static bool renderCube108(Image& im){
    if(im.cubeSample108||logical86(im))return true;
    if(im.depthFormat72||im.compressed||im.levels!=1){fail();return false;}
    if(im.srv){
        D3D11_SHADER_RESOURCE_VIEW_DESC view={};im.srv->GetDesc(&view);
        if(view.ViewDimension==D3D11_SRV_DIMENSION_TEXTURE2DARRAY)return true;
    }
    D3D11_TEXTURE2D_DESC d={im.w,im.h,1,6,im.fmt,{1,0},D3D11_USAGE_DEFAULT,D3D11_BIND_RENDER_TARGET,0,0};
    Ptr<Tex> t;if(!valid(c->dev->CreateTexture2D(&d,nullptr,&t)))return false;
    c->io->CopyResource(t.Get(),im.mem.Get());++c->stat.copies;
    im.cubeSample108=im.mem;im.mem=t;return true;
}
static void writeCube108(const FB& f){
    if(!f.cube108||!f.tex)return;
    auto& im=c->textures.at(f.tex);
    if(im.cubeSample108)im.cubeDirty108|=f.layered?63u:1u<<f.layer;
}
static void attach(E target,E att,E type,U tex,I level,I slice,bool all){
    bool ds=att==GL_DEPTH_STENCIL_ATTACHMENT;
    if((target!=GL_FRAMEBUFFER&&target!=GL_DRAW_FRAMEBUFFER&&target!=GL_READ_FRAMEBUFFER)||(!ds&&(att<GL_COLOR_ATTACHMENT0||att>GL_COLOR_ATTACHMENT7))){fail(GL_INVALID_ENUM);return;}
    U id=target==GL_READ_FRAMEBUFFER?c->read:c->draw;
    if(!id){fail();return;}
    U destination=att-GL_COLOR_ATTACHMENT0;
    auto& parent=c->fb[id];
    if(!tex){
        if(ds){parent.dsId=parent.dsLayer=0;parent.dsLayered=false;parent.depth.Reset();}
        else if(destination)parent.extra[destination-1].reset();
        else{parent.view.Reset();parent.source.Reset();parent.tex=0;parent.scaled=0;}
        c->dirty=true;return;
    }
    if(!c->textures.count(tex)){fail();return;}
    auto& im=c->textures.at(tex);
    // Attach the GL object even while its store is empty. A later storage
    // call rebuilds these views through replaceSurface, including unbound FBOs.
    if(type==GL_RENDERBUFFER&&im.target==GL_RENDERBUFFER&&!im.mem&&!ds){
        FB* slot=&parent;
        if(destination){
            auto& extra=parent.extra[destination-1];
            extra=std::make_shared<FB>();slot=extra.get();
        }
        slot->view.Reset();slot->source.Reset();slot->tex=tex;slot->width=im.w;slot->height=im.h;
        slot->scaled=im.scaled;slot->cube108=slot->layered=false;slot->layer=slot->level76=0;
        c->dirty=c->targetDirty=true;return;
    }
    if(!im.mem||(type&&im.target!=type)){fail();return;}
    if(level<0||U(level)>=im.levels||slice<0||(U)slice>=mipDepth76(im,level)){fail(GL_INVALID_VALUE);return;}
    if(ds){
        if(im.fmt!=DXGI_FORMAT_R24G8_TYPELESS){fail();return;}
        D3D11_DEPTH_STENCIL_VIEW_DESC desc={};desc.Format=DXGI_FORMAT_D24_UNORM_S8_UINT;
        if(all&&!im.planes75.empty()&&!arrayDepth75(im,true))return;
        if(im.target==GL_TEXTURE_2D_MULTISAMPLE_ARRAY&&im.planes75.empty()){
            desc.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2DARRAY;
            desc.Texture2DArray={0,U(slice),all?im.depth:1u};
        }else desc.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2D;
        Ptr<ID3D11DepthStencilView> view;
        ID3D11Resource* storage=im.planes75.empty()?im.mem.Get():im.planes75[slice].Get();
        if(!valid(c->dev->CreateDepthStencilView(storage,&desc,&view)))return;
        parent.dsId=tex;parent.dsLayer=slice;parent.dsLayered=all&&im.depth>1;parent.depth=std::move(view);
        c->dirty=true;return;
    }
    if(im.fmt==DXGI_FORMAT_R24G8_TYPELESS){fail();return;}
    if(im.target==GL_TEXTURE_CUBE_MAP&&!renderCube108(im))return;
    D3D11_RENDER_TARGET_VIEW_DESC d={};d.Format=im.fmt;
    if(im.target==GL_TEXTURE_1D){
        d.ViewDimension=D3D11_RTV_DIMENSION_TEXTURE1D;d.Texture1D.MipSlice=level;
    }else if(im.target==GL_TEXTURE_3D){
        d.ViewDimension=D3D11_RTV_DIMENSION_TEXTURE3D;d.Texture3D={U(level),(U)slice,all?mipDepth76(im,level):1u};
    }else if(im.target==GL_TEXTURE_CUBE_MAP||im.target==GL_TEXTURE_1D_ARRAY||im.target==GL_TEXTURE_2D_ARRAY||im.target==GL_TEXTURE_2D_MULTISAMPLE_ARRAY){
        d.ViewDimension=D3D11_RTV_DIMENSION_TEXTURE2DARRAY;d.Texture2DArray={U(level),(U)slice,all?im.depth:1u};
    }else{d.ViewDimension=D3D11_RTV_DIMENSION_TEXTURE2D;d.Texture2D.MipSlice=level;}
    FB f;f.cube108=im.target==GL_TEXTURE_CUBE_MAP;f.tex=tex;f.layer=slice;f.level76=level;f.width=std::max(1u,im.w>>level);f.height=std::max(1u,im.h>>level);f.layered=all&&mipDepth76(im,level)>1;
    f.scaled=im.scaled;
    if(f.scaled){
        D3D11_SHADER_RESOURCE_VIEW_DESC sd={};sd.Format=im.fmt;
        if(im.target==GL_TEXTURE_2D_MULTISAMPLE_ARRAY){
            sd.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2DARRAY;sd.Texture2DArray={0,1,(U)slice,1};
        }else{sd.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;sd.Texture2D={0,1};}
        if(!valid(c->dev->CreateShaderResourceView(im.mem.Get(),&sd,&f.source)))return;
    }
    if(!valid(c->dev->CreateRenderTargetView(im.mem.Get(),&d,&f.view)))return;
    if(destination)parent.extra[destination-1]=std::make_shared<FB>(std::move(f));
    else{
        f.depth=parent.depth;f.dsId=parent.dsId;f.dsLayer=parent.dsLayer;f.dsLayered=parent.dsLayered;f.extra=std::move(parent.extra);
        f.readIndex=parent.readIndex;f.routes=parent.routes;f.readable=parent.readable;f.writable=parent.writable;
        parent=std::move(f);
    }
    c->dirty=true;
}
static void APIENTRY dFramebufferTexture2D(E t,E a,E tt,U name,I level){
    if(tt>=GL_TEXTURE_CUBE_MAP_POSITIVE_X&&tt<=GL_TEXTURE_CUBE_MAP_NEGATIVE_Z){
        attach(t,a,GL_TEXTURE_CUBE_MAP,name,level,tt-GL_TEXTURE_CUBE_MAP_POSITIVE_X,false);return;
    }
    if(tt!=GL_TEXTURE_2D&&tt!=GL_TEXTURE_RECTANGLE&&!(ssaa&&tt==GL_TEXTURE_2D_MULTISAMPLE)){fail(GL_INVALID_ENUM);return;}
    attach(t,a,tt,name,level,0,false);
}
static void APIENTRY dFramebufferTexture3D(E t,E a,E tt,U name,I level,I slice){if(tt!=GL_TEXTURE_3D){fail(GL_INVALID_ENUM);return;}attach(t,a,tt,name,level,slice,false);}
static void APIENTRY dFramebufferTextureLayer(E t,E a,U name,I level,I slice){if(name&&c->textures.count(name)){
        E kind=c->textures.at(name).target;
        if(kind!=GL_TEXTURE_3D&&kind!=GL_TEXTURE_1D_ARRAY&&kind!=GL_TEXTURE_2D_ARRAY&&kind!=GL_TEXTURE_2D_MULTISAMPLE_ARRAY){fail();return;}
    }
    attach(t,a,0,name,level,slice,false);}
static void APIENTRY dFramebufferTexture(E t,E a,U name,I level){attach(t,a,0,name,level,0,true);}
static E frameStatus(const FB& f){
    if((f.tex&&!f.view)||(f.dsId&&!f.depth))return GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT;
    for(auto& a:f.extra)if(a&&!a->view)return GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT;
    if(!f.view)return GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT;
    for(auto& attachment:f.extra)if(attachment){
        if(attachment->scaled!=f.scaled)return GL_FRAMEBUFFER_INCOMPLETE_MULTISAMPLE;
        if(f.scaled&&c->textures.at(attachment->tex).fixed!=c->textures.at(f.tex).fixed)return GL_FRAMEBUFFER_INCOMPLETE_MULTISAMPLE;
        if(attachment->layered!=f.layered)return GL_FRAMEBUFFER_INCOMPLETE_LAYER_TARGETS;
        if(attachment->width!=f.width||attachment->height!=f.height)return GL_FRAMEBUFFER_UNSUPPORTED;
    }
    for(int i:f.routes)if(i>0&&!f.extra[i-1])return GL_FRAMEBUFFER_INCOMPLETE_DRAW_BUFFER;
    if(f.readable&&f.readIndex&&!f.extra[f.readIndex-1])return GL_FRAMEBUFFER_INCOMPLETE_READ_BUFFER;
    if(f.dsId){
        const auto& ds=c->textures.at(f.dsId);
        if(ds.scaled!=f.scaled||(f.scaled&&c->textures.at(f.tex).fixed!=ds.fixed))return GL_FRAMEBUFFER_INCOMPLETE_MULTISAMPLE;
        if(f.layered!=f.dsLayered)return GL_FRAMEBUFFER_INCOMPLETE_LAYER_TARGETS;
        if(f.width!=ds.w||f.height!=ds.h||(f.layered&&ds.depth!=c->textures.at(f.tex).depth))return GL_FRAMEBUFFER_UNSUPPORTED;
    }
    return GL_FRAMEBUFFER_COMPLETE;
}
static E APIENTRY dCheckFramebufferStatus(E t){
    if(t!=GL_FRAMEBUFFER&&t!=GL_READ_FRAMEBUFFER&&t!=GL_DRAW_FRAMEBUFFER){fail(GL_INVALID_ENUM);return 0;}
    return frameStatus(c->fb[t==GL_READ_FRAMEBUFFER?c->read:c->draw]);
}
static DXGI_FORMAT fbFormat(const FB& f){return f.tex?c->textures.at(f.tex).fmt:DXGI_FORMAT_R8G8B8A8_UNORM;}
static char componentClass(DXGI_FORMAT f){
    if(auto info=physical86(f))return info->sign?'i':'u';
    if(f==DXGI_FORMAT_R32_UINT||f==DXGI_FORMAT_R32G32B32A32_UINT)return 'u';
    if(f==DXGI_FORMAT_R32_SINT||f==DXGI_FORMAT_R32G32B32A32_SINT)return 'i';
    return f==DXGI_FORMAT_R8G8B8A8_SINT?'i':f==DXGI_FORMAT_R8G8B8A8_UINT?'u':'f';
}
static E glStorageFormat(DXGI_FORMAT f){
    if(auto info=physical86(f))return info->gl;
    switch(f){
    case DXGI_FORMAT_R8G8B8A8_UINT:return GL_RGBA8UI;
    case DXGI_FORMAT_R8G8B8A8_SINT:return GL_RGBA8I;
    case DXGI_FORMAT_R32G32B32A32_UINT:return GL_RGBA32UI;
    case DXGI_FORMAT_R32G32B32A32_SINT:return GL_RGBA32I;
    case DXGI_FORMAT_D24_UNORM_S8_UINT:case DXGI_FORMAT_R24G8_TYPELESS:return GL_DEPTH24_STENCIL8;
    case DXGI_FORMAT_R32G32B32A32_FLOAT:return GL_RGBA32F;
    default:return GL_RGBA8;
    }
}
static Ptr<Blob> compile(const string&,const char*,string&);
#include "dx_clear70.hpp"
#include "dx_integer67.hpp"
#include "dx_clear86.hpp"
static void maskedClear65(FB&,const F*,U);
static void colorClear(I index,const F* v,DXGI_FORMAT expected){
    auto& state=c->fb[c->draw];
    if(frameStatus(state)!=GL_FRAMEBUFFER_COMPLETE){fail(GL_INVALID_FRAMEBUFFER_OPERATION);return;}
    if(index<0||index>7){fail(GL_INVALID_VALUE);return;}
    FB* draw=state.output(index);if(!draw)return;
    auto& f=*draw;
    if(fbFormat(f)!=expected&&!(expected==DXGI_FORMAT_R8G8B8A8_UNORM&&fbFormat(f)==DXGI_FORMAT_R32G32B32A32_FLOAT)){fail();return;}
    if(!c->colorMasks[index])return;
    writeCube108(f);
    if(c->colorMasks[index]!=15||clippedClear70(f)){
        if(expected!=DXGI_FORMAT_R8G8B8A8_UNORM||f.layered||c->feedback){fail();return;}
        return maskedClear65(f,v,c->colorMasks[index]);
    }
    c->io->ClearRenderTargetView(f.view.Get(),v);
}
static void clearDS(U flags,float depth,int stencil){
    auto& f=c->fb[c->draw];if(!f.depth)return;
    depthWrite75(f);
    if(!c->writeDepth)flags&=~D3D11_CLEAR_DEPTH;
    BYTE writeMask=BYTE(c->st[0].write);
    if(!writeMask)flags&=~D3D11_CLEAR_STENCIL;
    if(!flags)return;
    if(clippedClear70(f)||((flags&D3D11_CLEAR_STENCIL)&&writeMask!=255))
        return clearDepthRect70(f,flags,depth,stencil,writeMask);
    c->io->ClearDepthStencilView(f.depth.Get(),flags,std::clamp(depth,0.f,1.f),(BYTE)stencil);
}
static void APIENTRY dClearColor(F x,F y,F z,F a){F v[]={x,y,z,a};memcpy(c->color,v,16);}
static void APIENTRY dClearDepth(GLdouble z){c->clearDepth=(F)z;}
static void APIENTRY dClearStencil(I v){c->clearStencil=v;}
static void APIENTRY dClear(GLbitfield mask){
    if(frameStatus(c->fb[c->draw])!=GL_FRAMEBUFFER_COMPLETE){fail(GL_INVALID_FRAMEBUFFER_OPERATION);return;}
    if(mask&GL_ACCUM_BUFFER_BIT){clearAccum4();mask&=~GL_ACCUM_BUFFER_BIT;}
    if(mask&~(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT)){fail(GL_INVALID_VALUE);return;}
    if(!c->writeDepth)mask&=~GL_DEPTH_BUFFER_BIT;
    if(mask&GL_COLOR_BUFFER_BIT)for(I i=0;i<8;i++)if(c->fb[c->draw].output(i))colorClear(i,c->color,DXGI_FORMAT_R8G8B8A8_UNORM);
    if(mask&(GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT))clearDS(((mask&GL_DEPTH_BUFFER_BIT)?1:0)|((mask&GL_STENCIL_BUFFER_BIT)?2:0),c->clearDepth,c->clearStencil);
}
static bool clearTarget176(E target,I index,E allowed){
    if(target!=allowed){fail(GL_INVALID_ENUM);return false;}
    if(index<0||index>(target==GL_COLOR?7:0)){fail(GL_INVALID_VALUE);return false;}
    if(frameStatus(c->fb[c->draw])!=GL_FRAMEBUFFER_COMPLETE){fail(GL_INVALID_FRAMEBUFFER_OPERATION);return false;}
    return true;
}
static void APIENTRY dClearBufferfv(E b,I i,const F* v){
    if(b==GL_COLOR)colorClear(i,v,DXGI_FORMAT_R8G8B8A8_UNORM);
    else if(clearTarget176(b,i,GL_DEPTH))clearDS(1,*v,0);
}
static void APIENTRY dClearBufferiv(E b,I i,const I* v){
    if(b!=GL_COLOR){if(clearTarget176(b,i,GL_STENCIL))clearDS(2,0,*v);return;}
    if(!clearTarget176(b,i,GL_COLOR))return;
    if(gpuClear86(i,v,true)||clearInteger67(i,v,DXGI_FORMAT_R32G32B32A32_SINT))return;
    F f[4];for(int k=0;k<4;k++)f[k]=(F)std::clamp(v[k],-128,127);
    colorClear(i,f,DXGI_FORMAT_R8G8B8A8_SINT);
}
static void APIENTRY dClearBufferuiv(E b,I i,const U* v){
    if(!clearTarget176(b,i,GL_COLOR))return;
    if(gpuClear86(i,v,false)||clearInteger67(i,v,DXGI_FORMAT_R32G32B32A32_UINT))return;
    F f[4];for(int k=0;k<4;k++)f[k]=(F)std::min(255u,v[k]);
    colorClear(i,f,DXGI_FORMAT_R8G8B8A8_UINT);
}
static void APIENTRY dClearBufferfi(E b,I i,F z,I s){if(clearTarget176(b,i,GL_DEPTH_STENCIL))clearDS(3,z,s);}
static UINT sub(const FB& f){
    if(!f.tex)return 0;auto& im=c->textures.at(f.tex);
    bool array=im.target==GL_TEXTURE_CUBE_MAP||im.target==GL_TEXTURE_1D_ARRAY||im.target==GL_TEXTURE_2D_ARRAY||im.target==GL_TEXTURE_2D_MULTISAMPLE_ARRAY;
    return f.level76+(array?f.layer*im.levels:0);
}
static UINT slice(const FB& f){return f.tex&&c->textures[f.tex].target==GL_TEXTURE_3D?f.layer:0;}
static void resolve(FB& a,FB& b,I x,I y,I u,I v,I w,I h);
#include "dx_depth68.hpp"
static void APIENTRY dBlitFramebuffer(I x,I y,I right,I top,I u,I v,I ur,I vt,GLbitfield mask,E filter){
    if(filter!=GL_NEAREST&&filter!=GL_LINEAR){fail(GL_INVALID_ENUM);return;}
    if(mask&~(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT)){fail(GL_INVALID_VALUE);return;}
    auto& input=c->fb[c->read];auto& output=c->fb[c->draw];
    if(frameStatus(input)!=GL_FRAMEBUFFER_COMPLETE||frameStatus(output)!=GL_FRAMEBUFFER_COMPLETE){fail(GL_INVALID_FRAMEBUFFER_OPERATION);return;}
    if(!mask)return;
    bool color=(mask&GL_COLOR_BUFFER_BIT)!=0;
    U packed=mask&(GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
    if(packed&&(filter!=GL_NEAREST||input.scaled!=output.scaled||input.dsLayered||output.dsLayered)){fail();return;}
    if(packed&&(!input.depth||!output.depth))packed=0;
    if(color&&(!input.readable||!output.output(0)||std::any_of(output.routes.begin()+1,output.routes.end(),[](int i){return i>=0;}))){fail();return;}
    auto& a=color?*input.slot(input.readIndex):input;auto& b=color?*output.output(0):output;
    if(frameStatus(a)!=GL_FRAMEBUFFER_COMPLETE||frameStatus(b)!=GL_FRAMEBUFFER_COMPLETE){fail(GL_INVALID_FRAMEBUFFER_OPERATION);return;}
    if(color&&(!a.view||!b.view||a.layered||b.layered||a.tex==b.tex||fbFormat(a)!=fbFormat(b)||
       (filter==GL_LINEAR&&fbFormat(a)!=DXGI_FORMAT_R8G8B8A8_UNORM&&fbFormat(a)!=DXGI_FORMAT_R32G32B32A32_FLOAT)||
       (a.tex&&c->textures[a.tex].target==GL_TEXTURE_3D)!=(b.tex&&c->textures[b.tex].target==GL_TEXTURE_3D))){fail();return;}
    if(int64_t(ur)-u!=int64_t(right)-x||int64_t(vt)-v!=int64_t(top)-y){fail();return;}
    if(a.scaled&&b.scaled&&a.scaled!=b.scaled){fail();return;}
    if(right<x||top<y){fail();return;}
    // Clip source and destination together in GL's lower-left coordinate system.
    auto clip=[&](I& lo,I& hi,I& dst,I& end,U from,U to,int axis){
        int64_t delta=int64_t(lo)-dst;
        int64_t l=std::max<int64_t>({dst,0,-delta}),h=std::min<int64_t>({end,to,int64_t(from)-delta});
        if(c->scissor){
            l=std::max(l,int64_t(c->box[axis]));
            h=std::min(h,int64_t(c->box[axis])+c->box[axis+2]);
        }
        if(l>=h)return false;
        lo=I(l+delta);hi=I(h+delta);dst=I(l);end=I(h);return true;
    };
    if(!clip(x,right,u,ur,a.width,b.width,0)||!clip(y,top,v,vt,a.height,b.height,1))return;
    if(color&&(a.scaled||b.scaled)&&(!a.readable||!b.writable)){fail();return;}
    if(packed&&!blitPacked68(input,output,x,y,u,v,right-x,top-y,packed))return;
    if(!color)return;
    if(a.scaled||b.scaled){
        if(!a.scaled||!b.scaled){resolve(a,b,x,a.height-top,u,b.height-vt,right-x,top-y);return;}
        U sx=gridX(a.scaled),sy=gridY(a.scaled);
        Ptr<ID3D11Resource> source,dest;a.view->GetResource(&source);b.view->GetResource(&dest);
        D3D11_BOX box={U(x)*sx,(a.height-top)*sy,0,U(right)*sx,(a.height-y)*sy,1};
        c->io->CopySubresourceRegion(dest.Get(),sub(b),U(u)*sx,(b.height-vt)*sy,0,source.Get(),sub(a),&box);
        ++c->stat.copies;return;
    }
    Ptr<ID3D11Resource> src,dst;a.view->GetResource(&src);b.view->GetResource(&dst);
    D3D11_BOX box={(U)x,a.height-top,slice(a),(U)right,a.height-y,slice(a)+1};
    writeCube108(b);
    c->io->CopySubresourceRegion(dst.Get(),sub(b),u,b.height-vt,slice(b),src.Get(),sub(a),&box);++c->stat.copies;
}
#include "dx_scalar115.hpp"
#include "dx_color132.hpp"
#include "dx_pack116.hpp"
static void readPixelsRaw116(I x,I y,I w,I h,E fmt,E type,void* data){
    auto& input=c->fb[c->read];
    if(frameStatus(input)!=GL_FRAMEBUFFER_COMPLETE){fail(GL_INVALID_FRAMEBUFFER_OPERATION);return;}
    // ReadBuffer selects only color. Depth and stencil come from the
    // framebuffer even with GL_NONE or an integer color attachment.
    const bool scalar113=fmt==GL_DEPTH_COMPONENT||fmt==GL_STENCIL_INDEX;
    const bool ds=scalar113||fmt==GL_DEPTH_STENCIL;
    if(!input.readable&&!ds){fail();return;}
    auto& f=ds?input:*input.slot(input.readIndex);
    if(!f.view||!data||x<0||y<0||w<1||h<1||uint64_t(x)+w>f.width||uint64_t(y)+h>f.height){fail(GL_INVALID_VALUE);return;}
    if(f.scaled||(!f.readable&&!ds)){fail();return;}
    auto format=fbFormat(f);
    const U unit115=scalar113?componentBytes115(type):
        type==GL_FLOAT_32_UNSIGNED_INT_24_8_REV?8u:type==GL_UNSIGNED_INT_24_8?4u:0u;
    if(ds&&!unit115){fail(GL_INVALID_ENUM);return;}
    if(ds&&f.dsLayered){fail();return;}
    bool fp=fmt==GL_RGBA&&type==GL_FLOAT&&format==DXGI_FORMAT_R32G32B32A32_FLOAT;
    auto st86=!ds&&f.tex?logical86(c->textures.at(f.tex)):nullptr;
    auto tr86=channels86(fmt,type);
    bool integer=st86&&tr86.stride();
    if(st86&&!integer){fail();return;}
    if(ds&&!f.depth){fail();return;}
    auto row132=format==DXGI_FORMAT_R8G8B8A8_UNORM&&!ds?color132(fmt,type):Color132{};
    if(!ds&&!fp&&!integer&&!(row132.stride()||
       (fmt==GL_RGBA_INTEGER&&((type==GL_BYTE&&format==DXGI_FORMAT_R8G8B8A8_SINT)||(type==GL_UNSIGNED_BYTE&&format==DXGI_FORMAT_R8G8B8A8_UINT))))){fail(GL_INVALID_ENUM);return;}
    Ptr<ID3D11Resource> source,stage;
    if(ds)f.depth->GetResource(&source);else f.view->GetResource(&source);
    bool volume=!ds&&f.tex&&c->textures[f.tex].target==GL_TEXTURE_3D;
    if(!ds&&f.tex&&c->textures[f.tex].target==GL_TEXTURE_1D){
        D3D11_TEXTURE1D_DESC d={(U)w,1,1,format,D3D11_USAGE_STAGING,0,D3D11_CPU_ACCESS_READ,0};
        Ptr<ID3D11Texture1D> tmp;if(!valid(c->dev->CreateTexture1D(&d,nullptr,&tmp)))return;stage=tmp;
    }else if(volume){
        D3D11_TEXTURE3D_DESC d={(U)w,(U)h,1,1,format,D3D11_USAGE_STAGING,0,D3D11_CPU_ACCESS_READ,0};
        Ptr<ID3D11Texture3D> tmp;if(!valid(c->dev->CreateTexture3D(&d,nullptr,&tmp)))return;stage=tmp;
    }else{
        D3D11_TEXTURE2D_DESC d={ds?f.width:(U)w,ds?f.height:(U)h,1,1,ds?DXGI_FORMAT_R24G8_TYPELESS:format,{1,0},D3D11_USAGE_STAGING,0,D3D11_CPU_ACCESS_READ,0};
        Ptr<Tex> tmp;if(!valid(c->dev->CreateTexture2D(&d,nullptr,&tmp)))return;stage=tmp;
    }
    D3D11_BOX box={(U)x,f.height-y-h,slice(f),(U)(x+w),f.height-y,slice(f)+1};
    if(ds)c->io->CopyResource(stage.Get(),source.Get());else c->io->CopySubresourceRegion(stage.Get(),0,0,0,0,source.Get(),sub(f),&box);
    D3D11_MAPPED_SUBRESOURCE m={};if(!valid(c->io->Map(stage.Get(),0,D3D11_MAP_READ,0,&m)))return;
    for(I j=0;j<h;j++){
        auto ptr=(BYTE*)m.pData+(ds?f.height-1-y-j:h-1-j)*m.RowPitch;
        auto dst=(BYTE*)data+size_t(j)*((w*(ds?unit115:integer?tr86.stride():fp?16:row132.stride()?row132.stride():4)+c->pack-1)&~(c->pack-1));
        if(integer)pixels86(*st86,tr86,ptr,dst,w,false);
        else if(fp){
            memcpy(dst,ptr,w*16);
            if(c->clampRead==GL_TRUE)for(int k=0;k<w*4;k++){F v;memcpy(&v,dst+4*k,4);v=std::clamp(v,0.f,1.f);memcpy(dst+4*k,&v,4);}
        }else if(ds)convertRow115(ptr+size_t(x)*4,dst,w,fmt,type,unit115);
        else if(row132.stride()){
            auto& o=c->compat.old;
            colorRow132(row132,ptr,dst,w,o.mapColor||o.scale!=Four{1,1,1,1}||o.bias!=Four{});
        }else memcpy(dst,ptr,w*4);
    }
    c->io->Unmap(stage.Get(),0);++c->stat.reads;
}
static void APIENTRY dReadPixels(I x,I y,I w,I h,E fmt,E type,void* data){
    if(w<0||h<0){fail(GL_INVALID_VALUE);return;}
    if(!w||!h)return;
    if(ordinaryPack116())return readPixelsRaw116(x,y,w,h,fmt,type,data);
    auto& f=c->fb.at(c->read);
    if(frameStatus(f)!=GL_FRAMEBUFFER_COMPLETE){fail(GL_INVALID_FRAMEBUFFER_OPERATION);return;}
    if(x<0||y<0||uint64_t(x)+w>f.width||uint64_t(y)+h>f.height){fail(GL_INVALID_VALUE);return;}
    U bytes=pixelWidth116(fmt,type),unit=fmt==GL_DEPTH_STENCIL?4:componentBytes115(type);
    packOutput116(data,w,h,1,bytes,unit,false,false,[&](void* dst){readPixelsRaw116(x,y,w,h,fmt,type,dst);});
}
}
