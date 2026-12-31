#pragma once
namespace gpu {
// Block-compressed textures preserve the application's block order. A 1D texture
// uses a single physical block row. This implementation accepts complete levels.
static DXGI_FORMAT compressedFormat(E f){
    switch(f){
    case GL_COMPRESSED_RED_RGTC1:return DXGI_FORMAT_BC4_UNORM;
    case GL_COMPRESSED_SIGNED_RED_RGTC1:return DXGI_FORMAT_BC4_SNORM;
    case GL_COMPRESSED_RG_RGTC2:return DXGI_FORMAT_BC5_UNORM;
    case GL_COMPRESSED_SIGNED_RG_RGTC2:return DXGI_FORMAT_BC5_SNORM;
    default:return DXGI_FORMAT_UNKNOWN;}
}
static U blockBytes(E f){return f==GL_COMPRESSED_RED_RGTC1||f==GL_COMPRESSED_SIGNED_RED_RGTC1?8:16;}
static void blockImage(E t,I level,E format,I w,I h,I dep,I border,I bytes,const void* data){
    auto im=image(t);if(!im)return;
    auto fmt=compressedFormat(format);if(fmt==DXGI_FORMAT_UNKNOWN){fail(GL_INVALID_ENUM);return;}
    if(level||border||w<=0||h<=0||dep<=0||w>4096||h>4096||dep>512||w%4||(t!=GL_TEXTURE_1D&&h%4)){fail(GL_INVALID_VALUE);return;}
    U pitch=w/4*blockBytes(format),slice=pitch*((h+3)/4);
    if(bytes<0||uint64_t(slice)*dep!=U(bytes)||bytes>134217728){fail(GL_INVALID_VALUE);return;}
    for(auto& [n,f]:c->fb)if(n&&f.tex==c->texture[t]){fail();return;}
    D3D11_TEXTURE2D_DESC d={U(w),U(std::max(h,4)),1,U(dep),fmt,{1,0},D3D11_USAGE_DEFAULT,D3D11_BIND_SHADER_RESOURCE,0,0};
    vector<D3D11_SUBRESOURCE_DATA> values(dep);
    if(data)for(I k=0;k<dep;k++)values[k]={(const BYTE*)data+k*slice,pitch,slice};
    Ptr<Tex> tex;Ptr<ID3D11ShaderResourceView> srv;
    if(!valid(c->dev->CreateTexture2D(&d,data?values.data():nullptr,&tex))||!valid(c->dev->CreateShaderResourceView(tex.Get(),nullptr,&srv)))return;
    im->mem=tex;im->srv=srv;im->fmt=fmt;im->compressed=format;im->w=w;im->h=h;im->depth=dep;im->levels=1;
    im->sampler.Reset();if(data)c->stat.uploads++;c->dirty=true;
}
static void updateBlocks(E t,I l,I x,I y,I z,I w,I h,I dep,E fmt,I bytes,const void* data){
    auto im=image(t);if(!im)return;
    if(!data||!im->compressed||im->compressed!=fmt||!im->mem){fail();return;}
    if(l||x<0||y<0||z<0||w<=0||h<=0||dep<=0||x%4||y%4||w%4||(t!=GL_TEXTURE_1D&&h%4)||
       uint64_t(x)+w>im->w||uint64_t(y)+h>im->h||uint64_t(z)+dep>im->depth){fail(GL_INVALID_VALUE);return;}
    U pitch=w/4*blockBytes(fmt),slice=pitch*((h+3)/4);
    if(bytes<0||uint64_t(slice)*dep!=U(bytes)){fail(GL_INVALID_VALUE);return;}
    D3D11_BOX box={U(x),U(y),0,U(x+w),U(y+std::max(h,4)),1};
    for(int j=0;j<dep;j++)c->io->UpdateSubresource(im->mem.Get(),z+j,&box,(const BYTE*)data+j*slice,pitch,slice);
    c->stat.uploads+=dep;
}
static void APIENTRY raw140CompressedTexImage1D(E t,I l,E f,I w,I b,I n,const void* p){
    if(t!=GL_TEXTURE_1D){fail(GL_INVALID_ENUM);return;}blockImage(t,l,f,w,1,1,b,n,p);
}
static void APIENTRY raw140CompressedTexImage2D(E t,I l,E f,I w,I h,I b,I n,const void* p){
    if(t!=GL_TEXTURE_2D){fail(GL_INVALID_ENUM);return;}blockImage(t,l,f,w,h,1,b,n,p);
}
static void APIENTRY raw140CompressedTexImage3D(E t,I l,E f,I w,I h,I d,I b,I n,const void* p){
    if(t!=GL_TEXTURE_2D_ARRAY){fail(GL_INVALID_ENUM);return;}blockImage(t,l,f,w,h,d,b,n,p);
}
static void APIENTRY raw140CompressedTexSubImage1D(E t,I l,I x,I w,E f,I n,const void* p){
    if(t!=GL_TEXTURE_1D){fail(GL_INVALID_ENUM);return;}updateBlocks(t,l,x,0,0,w,1,1,f,n,p);
}
static void APIENTRY raw140CompressedTexSubImage2D(E t,I l,I x,I y,I w,I h,E f,I n,const void* p){
    if(t!=GL_TEXTURE_2D){fail(GL_INVALID_ENUM);return;}updateBlocks(t,l,x,y,0,w,h,1,f,n,p);
}
static void APIENTRY raw140CompressedTexSubImage3D(E t,I l,I x,I y,I z,I w,I h,I d,E f,I n,const void* p){
    if(t!=GL_TEXTURE_2D_ARRAY){fail(GL_INVALID_ENUM);return;}updateBlocks(t,l,x,y,z,w,h,d,f,n,p);
}
static void compressedRaw116(E t,I l,void* data){
    auto im=image(t);if(!im)return;
    if(l||!im->compressed||!data){fail();return;}
    U pitch=im->w/4*blockBytes(im->compressed),rows=(im->h+3)/4;
    D3D11_TEXTURE2D_DESC desc={im->w,std::max(4u,im->h),1,im->depth,im->fmt,{1,0},D3D11_USAGE_STAGING,0,D3D11_CPU_ACCESS_READ,0};
    Ptr<Tex> stage;if(!valid(c->dev->CreateTexture2D(&desc,nullptr,&stage)))return;
    c->io->CopyResource(stage.Get(),im->mem.Get());
    for(U j=0;j<im->depth;j++){
        D3D11_MAPPED_SUBRESOURCE m={};if(!valid(c->io->Map(stage.Get(),j,D3D11_MAP_READ,0,&m)))return;
        for(U i=0;i<rows;i++)memcpy((BYTE*)data+(j*rows+i)*pitch,(BYTE*)m.pData+i*m.RowPitch,pitch);
        c->io->Unmap(stage.Get(),j);
    }
    ++c->stat.reads;
}
static void APIENTRY dGetCompressedTexImage(E t,I level,void* data){
    if(!bound(GL_PIXEL_PACK_BUFFER))return compressedRaw116(t,level,data);
    auto im=image(t);if(!im)return;
    if(level||!im->compressed){fail();return;}
    U pitch=im->w/4*blockBytes(im->compressed);
    packOutput116(data,pitch,(im->h+3)/4,im->depth,1,1,false,true,
        [&](void* dst){compressedRaw116(t,level,dst);});
}
}
