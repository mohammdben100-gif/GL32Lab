#pragma once
namespace gpu {
// Store the original BC4/BC5 blocks on the GPU. D3D level zero uses complete
// blocks, while the image and GL queries retain the logical texel extents.
static DXGI_FORMAT compressedFormat(E f){
    switch(f){
    case GL_COMPRESSED_RED_RGTC1:return DXGI_FORMAT_BC4_UNORM;
    case GL_COMPRESSED_SIGNED_RED_RGTC1:return DXGI_FORMAT_BC4_SNORM;
    case GL_COMPRESSED_RG_RGTC2:return DXGI_FORMAT_BC5_UNORM;
    case GL_COMPRESSED_SIGNED_RG_RGTC2:return DXGI_FORMAT_BC5_SNORM;
    default:return DXGI_FORMAT_UNKNOWN;}
}
static U blockBytes(E f){return f==GL_COMPRESSED_RED_RGTC1||f==GL_COMPRESSED_SIGNED_RED_RGTC1?8:16;}
static U blocks158(U n){return (n+3)/4;}
static U logical160(U n,U level){return std::max(1u,n>>level);}
static U physical160(U n,U level){return logical160(4*blocks158(n),level);}
static bool cubeFace161(E target){
    return target>=GL_TEXTURE_CUBE_MAP_POSITIVE_X&&target<=GL_TEXTURE_CUBE_MAP_NEGATIVE_Z;
}
static E storageTarget161(E target){return cubeFace161(target)?GL_TEXTURE_CUBE_MAP:target;}
static U slice161(E target){return cubeFace161(target)?target-GL_TEXTURE_CUBE_MAP_POSITIVE_X:0;}
static U readDepth161(const Image& im){return im.target==GL_TEXTURE_CUBE_MAP?1u:im.depth;}
static bool present160(const Image& im,I l,E target){
    if(!im.compressed||l<0||U(l)>=im.levels||!(im.blockLevels160&(1u<<l)))return false;
    return im.target!=GL_TEXTURE_CUBE_MAP||(cubeFace161(target)&&(im.blockFaces161[l]&(1u<<slice161(target))));
}
static U compressedBytes158(const Image& im,U level){
    return blocks158(logical160(im.w,level))*blocks158(logical160(im.h,level))*readDepth161(im)*blockBytes(im.compressed);
}
// Allocate lower levels only when first used. The base image remains resident
// and is copied once per array layer, never downloaded or recompressed.
static bool expand160(Image& im){
    if(im.levels>1)return true;
    U count=mipCount76(im);
    D3D11_TEXTURE2D_DESC d={physical160(im.w,0),physical160(im.h,0),count,im.depth,im.fmt,{1,0},
        D3D11_USAGE_DEFAULT,D3D11_BIND_SHADER_RESOURCE,0,0};
    Ptr<Tex> tex;Ptr<ID3D11ShaderResourceView> srv;
    if(!valid(c->dev->CreateTexture2D(&d,nullptr,&tex)))return false;
    D3D11_SHADER_RESOURCE_VIEW_DESC sd={};sd.Format=im.fmt;
    if(im.target==GL_TEXTURE_2D_ARRAY||im.target==GL_TEXTURE_CUBE_MAP){
        sd.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
        sd.Texture2DArray.MipLevels=count;sd.Texture2DArray.ArraySize=im.depth;
    }else{sd.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;sd.Texture2D.MipLevels=count;}
    if(!valid(c->dev->CreateShaderResourceView(tex.Get(),&sd,&srv)))return false;
    for(U j=0;j<im.depth;++j){
        c->io->CopySubresourceRegion(tex.Get(),j*count,0,0,0,im.mem.Get(),j,nullptr);
        ++c->stat.copies;
    }
    im.levels=count;im.mem=tex;im.srv=srv;im.sampler.Reset();im.cubeArray161.Reset();
    for(auto peer:c->group->members)peer->dirty=true;
    return true;
}
// BC updates cover whole blocks including their non-addressable padding.
// The last hardware mip can have a virtual extent smaller than one block.
static bool write160(Image& im,U l,U x,U y,U z,U w,U h,U depth,U pitch,U slice,const void* data){
    U pw=physical160(im.w,l),ph=physical160(im.h,l);
    D3D11_BOX box={x,y,0,std::min(pw,x+4*blocks158(w)),std::min(ph,y+4*blocks158(h)),1};
    bool whole=!x&&!y&&box.right==pw&&box.bottom==ph;
    // Gen4 leaves an edge block unchanged for partial BC boxes ending
    // at an unaligned virtual mip boundary. Preserve the untouched blocks
    // using a matching single-slice staging resource and full-subresource
    // copies. Never submit a box outside the virtual extent.
    if(!whole&&((box.right|box.bottom)&3u)){
        D3D11_TEXTURE2D_DESC d={physical160(im.w,0),physical160(im.h,0),l+1,1,im.fmt,{1,0},
            D3D11_USAGE_STAGING,0,D3D11_CPU_ACCESS_READ|D3D11_CPU_ACCESS_WRITE,0};
        Ptr<Tex> stage;if(!valid(c->dev->CreateTexture2D(&d,nullptr,&stage)))return false;
        for(U j=0;j<depth;j++){
            U part=l+(z+j)*im.levels;
            c->io->CopySubresourceRegion(stage.Get(),l,0,0,0,im.mem.Get(),part,nullptr);
            ++c->stat.copies;
            D3D11_MAPPED_SUBRESOURCE m={};
            if(!valid(c->io->Map(stage.Get(),l,D3D11_MAP_READ_WRITE,0,&m)))return false;
            ++c->stat.reads;
            auto dst=static_cast<BYTE*>(m.pData)+size_t(y/4)*m.RowPitch+(x/4)*blockBytes(im.compressed);
            auto src=static_cast<const BYTE*>(data)+j*slice;
            for(U row=0;row<blocks158(h);++row)
                memcpy(dst+size_t(row)*m.RowPitch,src+row*pitch,pitch);
            c->io->Unmap(stage.Get(),l);
            c->io->CopySubresourceRegion(im.mem.Get(),part,0,0,0,stage.Get(),l,nullptr);
            ++c->stat.copies;++c->stat.uploads;
        }
        return true;
    }
    for(U j=0;j<depth;j++)
        c->io->UpdateSubresource(im.mem.Get(),l+(z+j)*im.levels,whole?nullptr:&box,
                                 static_cast<const BYTE*>(data)+j*slice,pitch,slice);
    c->stat.uploads+=depth;return true;
}
static void blockImage(E t,I level,E format,I w,I h,I dep,I border,I bytes,const void* data){
    auto fmt=compressedFormat(format);if(fmt==DXGI_FORMAT_UNKNOWN){fail(GL_INVALID_ENUM);return;}
    if(border||t==GL_TEXTURE_RECTANGLE||t==GL_TEXTURE_3D){fail();return;}
    if(level<0||level>12||w<=0||h<=0||dep<=0||w>(4096>>level)||h>(4096>>level)||dep>512){fail(GL_INVALID_VALUE);return;}
    U pitch=blocks158(w)*blockBytes(format),slice=pitch*blocks158(h);
    if(bytes<0||uint64_t(slice)*dep!=U(bytes)){fail(GL_INVALID_VALUE);return;}
    bool cube=cubeFace161(t);U face=slice161(t),slices=cube?6u:U(dep);
    if(cube&&w!=h){fail(GL_INVALID_VALUE);return;}
    auto im=image(storageTarget161(t));if(!im)return;
    for(auto& [n,f]:c->fb)if(n&&f.uses(c->texture[storageTarget161(t)])){fail();return;}
    if(level||(im->compressed==format&&im->w==U(w)&&im->h==U(h)&&im->depth==slices)){
        if(!im->mem||im->compressed!=format||U(level)>=mipCount76(*im)||
           U(w)!=logical160(im->w,level)||U(h)!=logical160(im->h,level)||im->depth!=slices){fail();return;}
        if(level&&!expand160(*im))return;
        if(data&&!write160(*im,level,0,0,face,w,h,dep,pitch,slice,data))return;
        im->blockLevels160|=1u<<level;
        if(cube){
            im->blockFaces161[level]|=BYTE(1u<<face);
            if(!level)im->cubeFaces=im->blockFaces161[0];
        }
        return;
    }
    D3D11_TEXTURE2D_DESC d={4*blocks158(w),4*blocks158(h),1,slices,fmt,{1,0},D3D11_USAGE_DEFAULT,D3D11_BIND_SHADER_RESOURCE,0,0};
    vector<D3D11_SUBRESOURCE_DATA> values(dep);
    if(data)for(I k=0;k<dep;k++)values[k]={(const BYTE*)data+k*slice,pitch,slice};
    Ptr<Tex> tex;Ptr<ID3D11ShaderResourceView> srv;
    D3D11_SHADER_RESOURCE_VIEW_DESC view={};view.Format=fmt;
    if(t==GL_TEXTURE_2D_ARRAY||cube){
        view.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
        view.Texture2DArray.MipLevels=1;view.Texture2DArray.ArraySize=slices;
    }else{view.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;view.Texture2D.MipLevels=1;}
    if(!valid(c->dev->CreateTexture2D(&d,data&&!cube?values.data():nullptr,&tex))||!valid(c->dev->CreateShaderResourceView(tex.Get(),&view,&srv)))return;
    if(cube){
        if(data)c->io->UpdateSubresource(tex.Get(),face,nullptr,data,pitch,slice);
        im->cubeSample108.Reset();im->cubeDirty108=0;im->cubeArray161.Reset();
        std::fill_n(im->blockFaces161,13,BYTE(0));im->cubeFaces=im->blockFaces161[0]=BYTE(1u<<face);
    }
    im->storage86=im->depthFormat72=0;im->blockLevels160=1;
    im->mem=tex;im->srv=srv;im->fmt=fmt;im->compressed=format;im->w=w;im->h=h;im->depth=slices;im->levels=1;
    im->sampler.Reset();if(data)c->stat.uploads++;
    for(auto peer:c->group->members)peer->dirty=true;
}
static void updateBlocks(E t,I l,I x,I y,I z,I w,I h,I dep,E fmt,I bytes,const void* data){
    auto im=image(storageTarget161(t));if(!im)return;
    if(cubeFace161(t))z=I(slice161(t));
    if(l<0||l>12){fail(GL_INVALID_VALUE);return;}
    if(!present160(*im,l,t)||im->compressed!=fmt||!im->mem){fail();return;}
    U width=logical160(im->w,l),height=logical160(im->h,l);
    if(x<0||y<0||z<0||w<0||h<0||dep<0||
       uint64_t(x)+w>width||uint64_t(y)+h>height||uint64_t(z)+dep>im->depth){fail(GL_INVALID_VALUE);return;}
    if(x%4||y%4||(w%4&&U(x+w)!=width)||(h%4&&U(y+h)!=height)){fail();return;}
    U pitch=blocks158(w)*blockBytes(fmt),slice=pitch*blocks158(h);
    if(bytes<0||uint64_t(slice)*dep!=U(bytes)){fail(GL_INVALID_VALUE);return;}
    if(!bytes)return;
    if(!data){fail();return;}
    write160(*im,l,x,y,z,w,h,dep,pitch,slice,data);
}
static void APIENTRY raw140CompressedTexImage1D(E t,I l,E f,I w,I b,I n,const void* p){
    // GL 3.2 section 3.8.3 disallows all four RGTC formats on 1D.
    fail(GL_INVALID_ENUM);
}
static void APIENTRY raw140CompressedTexImage2D(E t,I l,E f,I w,I h,I b,I n,const void* p){
    if(t!=GL_TEXTURE_2D&&t!=GL_TEXTURE_RECTANGLE&&!cubeFace161(t)){fail(GL_INVALID_ENUM);return;}blockImage(t,l,f,w,h,1,b,n,p);
}
static void APIENTRY raw140CompressedTexImage3D(E t,I l,E f,I w,I h,I d,I b,I n,const void* p){
    if(t!=GL_TEXTURE_2D_ARRAY&&t!=GL_TEXTURE_3D){fail(GL_INVALID_ENUM);return;}blockImage(t,l,f,w,h,d,b,n,p);
}
static void APIENTRY raw140CompressedTexSubImage1D(E t,I l,I x,I w,E f,I n,const void* p){
    fail(GL_INVALID_ENUM);
}
static void APIENTRY raw140CompressedTexSubImage2D(E t,I l,I x,I y,I w,I h,E f,I n,const void* p){
    if(t!=GL_TEXTURE_2D&&!cubeFace161(t)){fail(GL_INVALID_ENUM);return;}updateBlocks(t,l,x,y,0,w,h,1,f,n,p);
}
static void APIENTRY raw140CompressedTexSubImage3D(E t,I l,I x,I y,I z,I w,I h,I d,E f,I n,const void* p){
    if(t==GL_TEXTURE_3D&&compressedFormat(f)!=DXGI_FORMAT_UNKNOWN){fail();return;}
    if(t!=GL_TEXTURE_2D_ARRAY){fail(GL_INVALID_ENUM);return;}updateBlocks(t,l,x,y,z,w,h,d,f,n,p);
}
template<class Visit>static void mappedBlocks159(const Image& texture,E target,U l,Visit visit){
    const auto im=&texture;
    U pitch=blocks158(logical160(im->w,l))*blockBytes(im->compressed),rows=blocks158(logical160(im->h,l));
    // For a chain, stage just the selected mip, reusing one slice across
    // the array. Keep identical virtual extents on both sides of the copy.
    const bool whole=im->levels==1&&!cubeFace161(target);
    D3D11_TEXTURE2D_DESC desc={physical160(im->w,0),physical160(im->h,0),l+1,whole?im->depth:1u,
        im->fmt,{1,0},D3D11_USAGE_STAGING,0,D3D11_CPU_ACCESS_READ,0};
    Ptr<Tex> stage;if(!valid(c->dev->CreateTexture2D(&desc,nullptr,&stage)))return;
    if(whole){c->io->CopyResource(stage.Get(),im->mem.Get());++c->stat.copies;}
    for(U j=0;j<readDepth161(*im);j++){
        if(!whole){
            c->io->CopySubresourceRegion(stage.Get(),l,0,0,0,im->mem.Get(),l+(slice161(target)+j)*im->levels,nullptr);
            ++c->stat.copies;
        }
        U part=whole?j:l;
        D3D11_MAPPED_SUBRESOURCE m={};if(!valid(c->io->Map(stage.Get(),part,D3D11_MAP_READ,0,&m)))return;
        for(U i=0;i<rows;i++)visit(j,i,static_cast<const BYTE*>(m.pData)+size_t(i)*m.RowPitch,pitch);
        c->io->Unmap(stage.Get(),part);
    }
    ++c->stat.reads;
}
#include "dx_read159.hpp"
static void compressedRaw116(E t,I l,void* data){
    auto im=image(storageTarget161(t));if(!im)return;
    if(!present160(*im,l,t)||!data){fail();return;}
    mappedBlocks159(*im,t,l,[&](U slice,U row,const BYTE* source,U pitch){
        memcpy(static_cast<BYTE*>(data)+(size_t(slice)*blocks158(logical160(im->h,l))+row)*pitch,source,pitch);
    });
}
static void APIENTRY dGetCompressedTexImage(E t,I level,void* data){
    if(!cubeFace161(t)&&(t==GL_TEXTURE_CUBE_MAP||!parameterTarget155(t))){fail(GL_INVALID_ENUM);return;}
    if(level<0||level>12){fail(GL_INVALID_VALUE);return;}
    if(!bound(GL_PIXEL_PACK_BUFFER))return compressedRaw116(t,level,data);
    auto im=image(storageTarget161(t));if(!im)return;
    if(!present160(*im,level,t)){fail();return;}
    U pitch=blocks158(logical160(im->w,level))*blockBytes(im->compressed);
    packOutput116(data,pitch,blocks158(logical160(im->h,level)),readDepth161(*im),1,1,false,true,
        [&](void* dst){compressedRaw116(t,level,dst);});
}
}
