#pragma once
// In gpu. A layer never shrinks with level, unlike the Z axis of a volume.
static U mipDepth76(const Image& im,U l){return im.target==GL_TEXTURE_3D?std::max(1u,im.depth>>l):im.depth;}
static U mipCount76(const Image& im){
    U size=std::max(im.w,im.h);
    if(im.target==GL_TEXTURE_3D)size=std::max(size,im.depth);
    U n=1;while(size>1){++n;size>>=1;}return n;
}
// Delay the extra memory until a higher level is actually defined. Rebind
// live render views only after resource creation and all view checks succeed.
static bool expandMip76(Image& im,U levels){
    if(im.levels==levels)return true;
    if(im.levels!=1||!im.srv||im.scaled||im.depthFormat72||im.compressed){fail();return false;}
    Ptr<ID3D11Resource> next;
    bool array=im.target==GL_TEXTURE_1D_ARRAY||im.target==GL_TEXTURE_2D_ARRAY;
    U flags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET;
    if(im.target==GL_TEXTURE_1D){
        D3D11_TEXTURE1D_DESC d={im.w,levels,1,im.fmt,D3D11_USAGE_DEFAULT,flags,0,0};
        Ptr<ID3D11Texture1D> x;if(!valid(c->dev->CreateTexture1D(&d,nullptr,&x)))return false;next=x;
    }else if(im.target==GL_TEXTURE_3D){
        D3D11_TEXTURE3D_DESC d={im.w,im.h,im.depth,levels,im.fmt,D3D11_USAGE_DEFAULT,flags,0,0};
        Ptr<ID3D11Texture3D> x;if(!valid(c->dev->CreateTexture3D(&d,nullptr,&x)))return false;next=x;
    }else{
        D3D11_TEXTURE2D_DESC d={im.w,im.h,levels,array?im.depth:1u,im.fmt,{1,0},D3D11_USAGE_DEFAULT,flags,0,0};
        Ptr<Tex> x;if(!valid(c->dev->CreateTexture2D(&d,nullptr,&x)))return false;next=x;
    }
    Ptr<ID3D11ShaderResourceView> srv;
    D3D11_SHADER_RESOURCE_VIEW_DESC sd={};sd.Format=im.fmt;sd.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
    sd.Texture2DArray.MipLevels=levels;sd.Texture2DArray.ArraySize=im.depth;
    if(!valid(c->dev->CreateShaderResourceView(next.Get(),array?&sd:nullptr,&srv)))return false;
    vector<std::pair<FB*,Ptr<View>>> replace;
    for(auto* peer:c->group->members)for(auto& entry:peer->fb){
        for(U j=0;j<8;j++){
            auto slot=entry.second.slot(j);if(!slot||!slot->view)continue;
            Ptr<ID3D11Resource> old;slot->view->GetResource(&old);if(old.Get()!=im.mem.Get())continue;
            D3D11_RENDER_TARGET_VIEW_DESC d{};slot->view->GetDesc(&d);
            Ptr<View> view;if(!valid(c->dev->CreateRenderTargetView(next.Get(),&d,&view)))return false;
            replace.emplace_back(slot,view);
        }
    }
    if(!replace.empty())c->io->OMSetRenderTargets(0,nullptr,nullptr);
    for(U k=0;k<(array?im.depth:1u);++k){
        c->io->CopySubresourceRegion(next.Get(),k*levels,0,0,0,im.mem.Get(),k,nullptr);++c->stat.copies;
    }
    im.mem=next;im.srv=srv;im.levels=levels;im.sampler.Reset();
    for(auto& entry:replace)entry.first->view=std::move(entry.second);
    for(auto peer:c->group->members)peer->dirty=peer->targetDirty=true;
    return true;
}
