#pragma once
// Included inside gpu after image(). Plain sampled depth, independent of
// the packed multisample depth/stencil copy path.
static int depthBits72(E f){
    switch(f){
    case GL_DEPTH_COMPONENT16:return 16;
    case GL_DEPTH_COMPONENT:case GL_DEPTH_COMPONENT24:return 24;
    case GL_DEPTH_COMPONENT32:case GL_DEPTH_COMPONENT32F:return 32;
    default:return 0;
    }
}
static U depthBytes72(E type){
    return type==GL_FLOAT||type==GL_UNSIGNED_INT?4:type==GL_UNSIGNED_SHORT?2:type==GL_UNSIGNED_BYTE?1:0;
}
static void uploadDepth72(Image& m,U x,U y,U z,U w,U h,U d,E type,const void* data){
    U bytes=depthBytes72(type);
    if(!bytes||!data){fail(GL_INVALID_ENUM);return;}
    if(!w||!h||!d)return;
    const size_t pitch=(w*bytes+c->unpack-1)&~(c->unpack-1);
    if(pitch>SIZE_MAX/h/d){fail(GL_OUT_OF_MEMORY);return;}
    const bool cube=m.target==GL_TEXTURE_CUBE_MAP;
    // One bounded conversion slab, no per-pixel GPU calls or readback.
    U rows=std::min(h,std::max(1u,(1u<<20)/w));
    vector<float> tmp(size_t(rows)*w);
    int bits=depthBits72(m.depthFormat72);
    double scale=bits==16?65535.0:bits==24?16777215.0:4294967295.0;
    for(U k=0;k<d;k++)for(U start=0;start<h;start+=rows){
        U count=std::min(rows,h-start);
        for(U j=0;j<count;++j){
            const BYTE* src=(const BYTE*)data+(size_t(k)*h+start+j)*pitch;
            float* dst=tmp.data()+size_t(cube?j:count-1-j)*w;
            for(U i=0;i<w;i++){
                double v;
                if(type==GL_FLOAT){float f;memcpy(&f,src+i*4,4);v=std::max(0.,std::min(1.,double(f)));}
                else {U q=0;memcpy(&q,src+i*bytes,bytes);v=q/(bytes==1?255.:bytes==2?65535.:4294967295.);}
                dst[i]=float(m.depthFormat72==GL_DEPTH_COMPONENT32F?v:std::floor(v*scale+0.5)/scale);
            }
        }
        U top=cube?y+start:m.h-y-start-count;
        D3D11_BOX box={x,top,0,x+w,top+count,1};
        c->io->UpdateSubresource(m.mem.Get(),z+k,&box,tmp.data(),w*4,0);
        if(m.target==GL_TEXTURE_CUBE_MAP){
            m.cubeArray161.Reset();
            for(auto peer:c->group->members)peer->dirty=true;
        }
        ++c->stat.uploads;
    }
    c->dirty=true;
}
static void depthImage72(E t,I level,E internal,I w,I h,I depth,I border,E fmt,E type,const void* data){
    bool cube=t>=GL_TEXTURE_CUBE_MAP_POSITIVE_X&&t<=GL_TEXTURE_CUBE_MAP_NEGATIVE_Z;
    E target=cube?GL_TEXTURE_CUBE_MAP:t;
    bool array=t==GL_TEXTURE_2D_ARRAY||t==GL_TEXTURE_1D_ARRAY;
    if(!cube&&!array&&t!=GL_TEXTURE_1D&&t!=GL_TEXTURE_2D&&t!=GL_TEXTURE_RECTANGLE){fail(GL_INVALID_ENUM);return;}
    auto im=image(target);if(!im)return;
    if(level||border||w<1||h<1||w>4096||h>4096||depth<1||depth>512||(cube&&w!=h)){fail(GL_INVALID_VALUE);return;}
    if(fmt!=GL_DEPTH_COMPONENT||!depthBytes72(type)){fail();return;}
    for(auto& [k,b]:c->fb)if(k&&b.uses(c->texture[target])){fail();return;}
    if(cube&&im->mem&&(im->w!=U(w)||im->depthFormat72!=internal)){fail();return;}
    if(!cube||!im->mem){
        Ptr<ID3D11Resource> resource;Ptr<ID3D11ShaderResourceView> srv;
        const auto f=DXGI_FORMAT_R32_FLOAT;
        if(t==GL_TEXTURE_1D){
            D3D11_TEXTURE1D_DESC desc={U(w),1,1,f,D3D11_USAGE_DEFAULT,D3D11_BIND_SHADER_RESOURCE,0,0};
            Ptr<ID3D11Texture1D> tex;if(!valid(c->dev->CreateTexture1D(&desc,nullptr,&tex)))return;resource=tex;
        }else{
            D3D11_TEXTURE2D_DESC desc={U(w),U(h),1,cube?6u:U(depth),f,{1,0},D3D11_USAGE_DEFAULT,D3D11_BIND_SHADER_RESOURCE,0,cube?U(D3D11_RESOURCE_MISC_TEXTURECUBE):0u};
            Ptr<Tex> tex;if(!valid(c->dev->CreateTexture2D(&desc,nullptr,&tex)))return;resource=tex;
        }
        D3D11_SHADER_RESOURCE_VIEW_DESC sd{};sd.Format=f;sd.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
        sd.Texture2DArray.MipLevels=1;sd.Texture2DArray.ArraySize=depth;
        if(!valid(c->dev->CreateShaderResourceView(resource.Get(),array?&sd:nullptr,&srv)))return;
        im->mem=resource;im->srv=srv;im->fmt=f;im->levels=1;im->depthFormat72=internal;
        im->w=w;im->h=h;im->depth=cube?6:depth;im->compressed=0;im->sampler.Reset();
    }
    U face=cube?t-GL_TEXTURE_CUBE_MAP_POSITIVE_X:0;
    if(data)uploadDepth72(*im,0,0,face,w,h,depth,type,data);
    if(cube)im->cubeFaces|=1u<<face;
    c->dirty=true;
}
