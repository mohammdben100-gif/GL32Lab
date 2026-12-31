#pragma once
namespace gpu {
static void APIENTRY dActiveTexture(E e){
    if(e<GL_TEXTURE0||e>=GL_TEXTURE0+textureUnits68){fail(GL_INVALID_ENUM);return;}
    U i=e-GL_TEXTURE0;
    if(c->unit==i)return;
    c->texture.swap(c->units[c->unit]);c->unit=i;c->texture.swap(c->units[i]);c->dirty=true;
}
static B APIENTRY dIsTexture(U id){return id&&!c->group->deletedTextures.count(id)&&c->textures.count(id)&&c->textures.at(id).target!=0&&c->textures.at(id).target!=GL_RENDERBUFFER;}
static void APIENTRY dPixelStorei(E p,I v){
    if(U* state=packParam116(p)){
        if(p==GL_PACK_SWAP_BYTES||p==GL_PACK_LSB_FIRST||p==GL_UNPACK_SWAP_BYTES||p==GL_UNPACK_LSB_FIRST){*state=v!=0;return;}
        if(v<0){fail(GL_INVALID_VALUE);return;}
        *state=U(v);return;
    }
    if(p!=GL_PACK_ALIGNMENT&&p!=GL_UNPACK_ALIGNMENT){fail(GL_INVALID_ENUM);return;}
    if(v!=1&&v!=2&&v!=4&&v!=8){fail(GL_INVALID_VALUE);return;}
    (p==GL_PACK_ALIGNMENT?c->pack:c->unpack)=v;
}
static void APIENTRY dPixelStoref(E p,F v){
    if(p==GL_PACK_SWAP_BYTES||p==GL_PACK_LSB_FIRST||p==GL_UNPACK_SWAP_BYTES||p==GL_UNPACK_LSB_FIRST){dPixelStorei(p,v!=0);return;}
    if(!(v>=0&&double(v)<=2147483647.0)){fail(GL_INVALID_VALUE);return;}
    dPixelStorei(p,I(std::round(v)));
}
static void APIENTRY dTexParameteri(E t,E p,I v){
    auto m=image(t);if(!m)return;
    if(t==GL_TEXTURE_RECTANGLE&&((p==GL_TEXTURE_MIN_FILTER&&v!=GL_LINEAR&&v!=GL_NEAREST)||
       ((p==GL_TEXTURE_WRAP_S||p==GL_TEXTURE_WRAP_T)&&(v==GL_REPEAT||v==GL_MIRRORED_REPEAT)))){fail(GL_INVALID_ENUM);return;}
    if(p==GL_TEXTURE_MIN_FILTER&&(v==GL_NEAREST||v==GL_LINEAR||(v>=GL_NEAREST_MIPMAP_NEAREST&&v<=GL_LINEAR_MIPMAP_LINEAR)))m->min=v;
    else if(p==GL_TEXTURE_MAG_FILTER&&(v==GL_NEAREST||v==GL_LINEAR))m->mag=v;
    else if(p==GL_TEXTURE_COMPARE_MODE&&(v==GL_NONE||v==GL_COMPARE_REF_TO_TEXTURE))m->compareMode72=v;
    else if(p==GL_TEXTURE_COMPARE_FUNC&&v>=GL_NEVER&&v<=GL_ALWAYS)m->compareFunc72=v;
    else if((p==GL_TEXTURE_WRAP_S||p==GL_TEXTURE_WRAP_T||p==GL_TEXTURE_WRAP_R)&&
            (v==GL_CLAMP_TO_EDGE||v==GL_REPEAT||v==GL_MIRRORED_REPEAT))
        m->wrap[p==GL_TEXTURE_WRAP_S?0:p==GL_TEXTURE_WRAP_T?1:2]=v;
    else{fail(GL_INVALID_ENUM);return;}
    c->dirty=true;m->sampler.Reset();
}
static void APIENTRY dTexParameterf(E t,E p,F v){if(!(v>=0&&v<=65535)){fail(GL_INVALID_VALUE);return;}dTexParameteri(t,p,I(v));}
static void APIENTRY dTexParameteriv(E t,E p,const I* v){dTexParameteri(t,p,*v);}
static void APIENTRY dTexParameterfv(E t,E p,const F* v){dTexParameterf(t,p,*v);}
static void APIENTRY dGetTexParameteriv(E t,E p,I* out){
    auto m=image(t);if(!m)return;
    if(p==GL_TEXTURE_MIN_FILTER)*out=m->min;
    else if(p==GL_TEXTURE_MAG_FILTER)*out=m->mag;
    else if(p==GL_TEXTURE_COMPARE_MODE)*out=m->compareMode72;
    else if(p==GL_TEXTURE_COMPARE_FUNC)*out=m->compareFunc72;
    else if(p==GL_TEXTURE_WRAP_S||p==GL_TEXTURE_WRAP_T||p==GL_TEXTURE_WRAP_R)*out=m->wrap[p==GL_TEXTURE_WRAP_S?0:p==GL_TEXTURE_WRAP_T?1:2];
    else fail(GL_INVALID_ENUM);
}
static void APIENTRY dGetTexParameterfv(E t,E p,F* out){if(p==GL_TEXTURE_PRIORITY){U id=c->texture[t];*out=c->compat.priorities.count(id)?c->compat.priorities[id]:1;return;}I v=0;dGetTexParameteriv(t,p,&v);*out=F(v);}
static void APIENTRY dGetTexLevelParameterfv(E t,I level,E p,F* out){I v=0;dGetTexLevelParameteriv(t,level,p,&v);*out=F(v);}
static bool sampleTextures(Program& prog){
    ID3D11ShaderResourceView* views[3][16]{};ID3D11SamplerState* states[3][16]{};
    E used[textureUnits68]{};
    for(int st=0;st<3;st++){
    U flipped=0,grids=0;
    for(auto& u:prog.uniforms)if(u.samplers68[st]>=0||!u.units85.empty())for(int elem=0;elem<u.elements();++elem){
        int i=u.binding85(st,elem);if(i<0)continue;
        auto j=prog.values[u.slot+elem][0];
        if(j>=textureUnits68||i>=16||(used[j]&&used[j]!=u.token)){fail();return false;}
        used[j]=u.token;
        E target=bufferSampler65(u.type)?GL_TEXTURE_BUFFER:u.type=="samplerCube"?GL_TEXTURE_CUBE_MAP:u.type=="sampler1D"?GL_TEXTURE_1D:u.type=="sampler3D"?GL_TEXTURE_3D:u.type=="sampler2DArray"?GL_TEXTURE_2D_ARRAY:twoDSampler67(u.type)?GL_TEXTURE_2D:u.type.find("Array")==string::npos?GL_TEXTURE_2D_MULTISAMPLE:GL_TEXTURE_2D_MULTISAMPLE_ARRAY;
        if(E typed=extraTarget70(u.type))target=typed;
        auto id=(j==c->unit?c->texture:c->units[j])[target];
        if(!id||c->fb[c->draw].uses(id)||!c->textures.count(id)){fail();return false;}
        auto& m=c->textures.at(id);
        if(m.cubeDirty108){
            for(U face=0;face<6;++face)if(m.cubeDirty108&(1u<<face)){
                c->io->CopySubresourceRegion(m.cubeSample108.Get(),face,0,0,0,m.mem.Get(),face,nullptr);
                ++c->stat.copies;
            }
            m.cubeDirty108=0;
        }
        if(!m.srv&&!m.planes75.empty()&&!arrayDepth75(m,false))return false;
        if(!m.srv||(target==GL_TEXTURE_CUBE_MAP&&m.cubeFaces!=63)){fail();return false;}
        if(componentClass(m.fmt)!=(u.type[0]=='i'?'i':u.type[0]=='u'?'u':'f')){fail();return false;}
        bool cmp=m.depthFormat72&&m.compareMode72==GL_COMPARE_REF_TO_TEXTURE;
        if(cmp!=shadow72(u.type)){fail();return false;}
        if(!m.sampler&&!m.scaled&&target!=GL_TEXTURE_BUFFER){
            D3D11_SAMPLER_DESC d={};
            int a=m.min==GL_LINEAR||m.min==GL_LINEAR_MIPMAP_LINEAR||m.min==GL_LINEAR_MIPMAP_NEAREST;
            int b=m.mag==GL_LINEAR,z=m.min==GL_LINEAR_MIPMAP_LINEAR||m.min==GL_NEAREST_MIPMAP_LINEAR;
            d.Filter=D3D11_FILTER((cmp?0x80:0)|(a<<4)|(b<<2)|z);
            auto address=[](E p){return p==GL_REPEAT?D3D11_TEXTURE_ADDRESS_WRAP:p==GL_MIRRORED_REPEAT?D3D11_TEXTURE_ADDRESS_MIRROR:D3D11_TEXTURE_ADDRESS_CLAMP;};
            d.AddressU=address(m.wrap[0]);d.AddressV=address(m.wrap[1]);d.AddressW=address(m.wrap[2]);
            d.MaxLOD=m.min==GL_LINEAR||m.min==GL_NEAREST?0.f:F(m.levels-1);d.MaxAnisotropy=1;d.ComparisonFunc=D3D11_COMPARISON_NEVER;
            if(cmp)d.ComparisonFunc=D3D11_COMPARISON_FUNC(1+m.compareFunc72-GL_NEVER);
            if(!valid(c->dev->CreateSamplerState(&d,&m.sampler)))return false;
        }
        if(m.compressed||target==GL_TEXTURE_CUBE_MAP)flipped|=1u<<i;
        if(m.scaled)grids|=U(m.scaled==8?3:m.scaled==4?2:m.scaled==2?1:0)<<(2*i);
        if(target==GL_TEXTURE_BUFFER&&c->globals.mip[st][i]!=m.w){
            c->globals.mip[st][i]=m.w;c->params=true;
        }
        if(extraTarget70(u.type)){
            auto wrap=[](E a)->U{return a==GL_REPEAT?0u:a==GL_CLAMP_TO_EDGE?1u:2u;};
            U config=wrap(m.wrap[0])|(wrap(m.wrap[1])<<2)|(wrap(m.wrap[2])<<4);
            if(cmp)config|=((m.compareFunc72-GL_NEVER)<<6)|((m.mag&1u)<<9)|((m.min&1u)<<10);
            else{
                if(m.min>=GL_NEAREST_MIPMAP_NEAREST)config|=64u|((m.levels-1)<<8)|((m.min&2u)<<6);
                if(u.type[0]=='s')config|=((m.mag&1u)<<16)|((m.min&1u)<<17);
            }
            if(c->globals.mip[st][i]!=config){c->globals.mip[st][i]=config;c->params=true;}
        }
        if(target==GL_TEXTURE_2D){
            auto wrap=[](E a)->U{return a==GL_REPEAT?0u:a==GL_CLAMP_TO_EDGE?1u:2u;};
            U config=wrap(m.wrap[0])|(wrap(m.wrap[1])<<2)|((m.mag==GL_LINEAR?1u:0u)<<4)
                |((m.min&1u)<<5)|((m.min>=GL_NEAREST_MIPMAP_NEAREST?1u:0u)<<6)
                |((m.min&2u)<<6)|((m.levels-1)<<8);
            if(c->globals.mip[st][i]!=config){c->globals.mip[st][i]=config;c->params=true;}
        }
        views[st][i]=m.srv.Get();states[st][i]=m.sampler.Get();
    }
    auto info=c->globals.imageFlags[st];
    if(info[0]!=flipped||info[1]!=grids){
        c->params=true;info[0]=flipped;info[1]=grids;
    }
    }
    int geometry=prog.wideVertex?0:2;
    c->io->VSSetShaderResources(1,16,views[0]);c->io->VSSetSamplers(0,16,states[0]);
    c->io->GSSetShaderResources(1,16,views[geometry]);c->io->GSSetSamplers(0,16,states[geometry]);
    c->io->PSSetShaderResources(1,16,views[1]);c->io->PSSetSamplers(0,16,states[1]);
    return true;
}
static bool pixelsValid(DXGI_FORMAT f,E fmt,E type){
    if(integerPixels67(f,fmt,type))return true;
    return (fmt==GL_RGBA&&((f==DXGI_FORMAT_R8G8B8A8_UNORM&&type==GL_UNSIGNED_BYTE)||(f==DXGI_FORMAT_R32G32B32A32_FLOAT&&type==GL_FLOAT)))||
        (fmt==GL_RGBA_INTEGER&&((f==DXGI_FORMAT_R8G8B8A8_UINT&&type==GL_UNSIGNED_BYTE)||(f==DXGI_FORMAT_R8G8B8A8_SINT&&type==GL_BYTE)));
}
static void uploadPixels(E t,I level,I x,I y,I z,I w,I h,I d,E fmt,E type,const void* data){
    auto im=image(t);if(!im)return;
    auto st86=logical86(*im);auto tr86=channels86(fmt,type);
    if(!im->mem||!(im->depthFormat72?fmt==GL_DEPTH_COMPONENT&&depthBytes72(type):st86?bool(tr86.stride()):pixelsValid(im->fmt,fmt,type))||!data){fail();return;}
    if(level<0||U(level)>=im->levels||x<0||y<0||z<0||w<0||h<0||d<0){fail(GL_INVALID_VALUE);return;}
    U W=std::max(1u,im->w>>level),H=std::max(1u,im->h>>level);
    U D=mipDepth76(*im,level);
    if(uint64_t(x)+w>W||uint64_t(y)+h>H||uint64_t(z)+d>D){fail(GL_INVALID_VALUE);return;}
    if(!w||!h||!d)return;
    if(im->depthFormat72)return uploadDepth72(*im,x,y,z,w,h,d,type,data);
    U bytes=w*(st86?st86->bytes():type==GL_FLOAT?16u:4u);
    U pitch=((st86?w*tr86.stride():bytes)+c->unpack-1)&~(c->unpack-1);
    bool convert86=st86&&(st86->channels==3||st86->channels!=tr86.lanes||st86->type()!=type||tr86.bgr);
    auto copyRow=[&](BYTE* dst,const BYTE* src){
        if(convert86)pixels86(*st86,tr86,src,dst,w,true);
        else memcpy(dst,src,bytes);
    };
    if(t==GL_TEXTURE_3D){
        // UpdateSubresource with a nonzero front incorrectly writes plane 0
        // on the legacy Intel runtime. Use one boxed copy with explicit Z.
        // Batch contiguous slices so a large volume needs no per-plane calls.
        size_t span=size_t(h)*bytes;
        U chunk=h==1&&!convert86?U(d):std::max(1u,U((4u<<20)/span));
        vector<BYTE> flipped(h==1&&!convert86?0:span*std::min(chunk,U(d)));
        for(U start=0;start<U(d);start+=chunk){
            U slices=std::min(chunk,U(d)-start);
            auto src=(const BYTE*)data+size_t(start)*pitch*h;
            if(h>1||convert86){
                for(U layer=0;layer<slices;++layer)for(I j=0;j<h;++j)
                    copyRow(flipped.data()+layer*span+size_t(h-1-j)*bytes,src+(size_t(layer)*h+j)*pitch);
                src=flipped.data();
            }
            U depthPitch=h>1||convert86?U(span):pitch;
            if(!x&&!y&&!z&&W==U(w)&&H==U(h)&&slices==D){
                c->io->UpdateSubresource(im->mem.Get(),level,nullptr,src,bytes,depthPitch);
            }else if(!z&&!start&&D<=512){
                // A partial copy from a tiny temporary volume can silently
                // leave the previous texel on Intel Gen4. A boxed update
                // avoids the temporary when Front is zero. Nonzero Front
                // has a different driver defect and still needs a copy.
                D3D11_BOX box={U(x),H-y-h,0,U(x+w),H-y,slices};
                c->io->UpdateSubresource(im->mem.Get(),level,&box,src,bytes,depthPitch);
            }else if(!level&&im->depth>512&&im->fmt==DXGI_FORMAT_R8G8B8A8_UNORM){
                for(U k=0;k<slices;k++)writePlane66(*im,z+start+k,x,H-y-h,w,h,src+size_t(k)*depthPitch,bytes);
                continue;
            }else{
                D3D11_TEXTURE3D_DESC desc={U(w),U(h),slices,1,im->fmt,D3D11_USAGE_DEFAULT,0,0,0};
                D3D11_SUBRESOURCE_DATA initial={src,bytes,depthPitch};Ptr<ID3D11Texture3D> transfer;
                if(!valid(c->dev->CreateTexture3D(&desc,&initial,&transfer)))return;
                c->io->CopySubresourceRegion(im->mem.Get(),level,x,H-y-h,z+start,transfer.Get(),0,nullptr);++c->stat.copies;
            }
            ++c->stat.uploads;
        }
        return;
    }
    // D3D framebuffer row zero is the top. Reverse only rows explicitly supplied by the client.
    vector<BYTE> rows(h==1&&!convert86?0:size_t(h)*bytes);
    for(int k=0;k<d;k++){
        const BYTE* src=(const BYTE*)data+size_t(k)*pitch*h;
        if(h>1||convert86){for(int j=0;j<h;j++)copyRow(rows.data()+size_t(h-j-1)*bytes,src+size_t(j)*pitch);src=rows.data();}
        U layer=(t==GL_TEXTURE_2D_ARRAY||t==GL_TEXTURE_1D_ARRAY)?z+k:0,front=t==GL_TEXTURE_3D?z+k:0;
        D3D11_BOX dst={(U)x,H-y-h,front,(U)(x+w),H-y,front+1};
        c->io->UpdateSubresource(im->mem.Get(),level+layer*im->levels,&dst,src,bytes,bytes*h);++c->stat.uploads;
    }
}
static void APIENTRY raw140TexSubImage1D(E t,I l,I x,I w,E f,E k,const void* p){
    if(t!=GL_TEXTURE_1D){fail(GL_INVALID_ENUM);return;}uploadPixels(t,l,x,0,0,w,1,1,f,k,p);
}
static void APIENTRY raw140TexSubImage2D(E t,I l,I x,I y,I w,I h,E f,E k,const void* p){
    if(t>=GL_TEXTURE_CUBE_MAP_POSITIVE_X&&t<=GL_TEXTURE_CUBE_MAP_NEGATIVE_Z){
        auto m=image(GL_TEXTURE_CUBE_MAP);if(!m)return;
        U face=t-GL_TEXTURE_CUBE_MAP_POSITIVE_X;
        if(l||x<0||y<0||w<0||h<0||uint64_t(x)+w>m->w||uint64_t(y)+h>m->h){fail(GL_INVALID_VALUE);return;}
        if(!(m->cubeFaces&(1u<<face))||!m->mem||!p){fail();return;}
        if(!w||!h)return;
        if(m->depthFormat72){
            if(f!=GL_DEPTH_COMPONENT){fail();return;}
            return uploadDepth72(*m,x,y,face,w,h,1,k,p);
        }
        if(!pixelsValid(m->fmt,f,k)){fail();return;}
        U pitch=(U(w)*(integer32RGBA67(m->fmt)?16:4)+c->unpack-1)&~(c->unpack-1);
        D3D11_BOX box={U(x),U(y),0,U(x+w),U(y+h),1};
        if(m->cubeSample108)m->cubeDirty108|=1u<<face;
        c->io->UpdateSubresource(m->mem.Get(),face,&box,p,pitch,0);++c->stat.uploads;c->dirty=true;return;
    }
    if(t==GL_TEXTURE_1D_ARRAY){uploadPixels(t,l,x,0,y,w,1,h,f,k,p);return;}
    if(t!=GL_TEXTURE_2D&&t!=GL_TEXTURE_RECTANGLE){fail(GL_INVALID_ENUM);return;}uploadPixels(t,l,x,y,0,w,h,1,f,k,p);
}
static void APIENTRY raw140TexSubImage3D(E t,I l,I x,I y,I z,I w,I h,I d,E f,E k,const void* p){
    if(t!=GL_TEXTURE_3D&&t!=GL_TEXTURE_2D_ARRAY){fail(GL_INVALID_ENUM);return;}uploadPixels(t,l,x,y,z,w,h,d,f,k,p);
}
static void copyPixels(E t,I l,I u,I v,I layer,I x,I y,I w,I h){
    auto im=image(t);if(!im)return;auto& f=c->fb[c->read];
    if(!im->mem||!f.view||f.scaled||f.layered||!f.readable||c->texture[t]==f.tex||fbFormat(f)!=im->fmt){fail();return;}
    if(l<0||U(l)>=im->levels||x<0||y<0||u<0||v<0||layer<0||w<0||h<0||U(layer)>=im->depth){fail(GL_INVALID_VALUE);return;}
    U W=std::max(1u,im->w>>l),H=std::max(1u,im->h>>l);
    if(uint64_t(u)+w>W||uint64_t(v)+h>H||uint64_t(x)+w>f.width||uint64_t(y)+h>f.height){fail(GL_INVALID_VALUE);return;}
    if(!w||!h)return;
    if((t==GL_TEXTURE_2D||t==GL_TEXTURE_2D_ARRAY)&&(!f.tex||c->textures[f.tex].target==GL_TEXTURE_2D||c->textures[f.tex].target==GL_TEXTURE_2D_ARRAY)){
        Ptr<ID3D11Resource> src;f.view->GetResource(&src);
        D3D11_BOX box={U(x),f.height-y-h,0,U(x+w),f.height-y,1};
        c->io->CopySubresourceRegion(im->mem.Get(),l+layer*im->levels,u,H-v-h,0,src.Get(),sub(f),&box);++c->stat.copies;return;
    }
    if(im->fmt!=DXGI_FORMAT_R8G8B8A8_UNORM){fail();return;}
    vector<BYTE> pixels(size_t(w)*h*4);int pack=c->pack,unpack=c->unpack;c->pack=c->unpack=4;
    readPixelsRaw116(x,y,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
    if(!c->error)uploadPixels(t,l,u,v,layer,w,h,1,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
    c->pack=pack;c->unpack=unpack;
}
static void APIENTRY dCopyTexSubImage1D(E t,I l,I u,I x,I y,I w){if(t!=GL_TEXTURE_1D){fail(GL_INVALID_ENUM);return;}copyPixels(t,l,u,0,0,x,y,w,1);}
static void APIENTRY dCopyTexSubImage2D(E t,I l,I u,I v,I x,I y,I w,I h){if(t!=GL_TEXTURE_2D){fail(GL_INVALID_ENUM);return;}copyPixels(t,l,u,v,0,x,y,w,h);}
static void APIENTRY dCopyTexSubImage3D(E t,I l,I u,I v,I z,I x,I y,I w,I h){if(t!=GL_TEXTURE_3D&&t!=GL_TEXTURE_2D_ARRAY){fail(GL_INVALID_ENUM);return;}copyPixels(t,l,u,v,z,x,y,w,h);}
static void APIENTRY dCopyTexImage2D(E t,I l,E f,I x,I y,I w,I h,I b){
    if(t!=GL_TEXTURE_2D){fail(GL_INVALID_ENUM);return;}
    if(f==GL_RGBA32UI||f==GL_RGBA32I)raw140TexImage2D(t,l,f,w,h,b,GL_RGBA_INTEGER,f==GL_RGBA32UI?GL_UNSIGNED_INT:GL_INT,nullptr);
    else raw140TexImage2D(t,l,f,w,h,b,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    if(!c->error)copyPixels(t,l,0,0,0,x,y,w,h);
}
static void APIENTRY dCopyTexImage1D(E t,I l,E f,I x,I y,I w,I b){
    if(t!=GL_TEXTURE_1D){fail(GL_INVALID_ENUM);return;}raw140TexImage1D(t,l,f,w,b,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    if(!c->error)copyPixels(t,l,0,0,0,x,y,w,1);
}
}
