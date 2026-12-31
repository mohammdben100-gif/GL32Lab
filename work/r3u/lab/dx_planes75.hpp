#pragma once
// Included from dx_depth68.hpp inside gpu. Never copy from a depth array
// for single-layer rendering or sampling. The GL layer number stays in the
// FBO for queries, while each DSV refers to physical subresource zero.
static U physicalLayer75(const FB& f){
    return f.dsId&&!c->textures.at(f.dsId).planes75.empty()?0:f.dsLayer;
}
static U WINAPI physicalDepthPlanes75(U name){
    if(!c||!c->textures.count(name))return 0;
    auto& im=c->textures.at(name);
    if(im.planes75.size()!=im.depth||im.target!=GL_TEXTURE_2D_MULTISAMPLE_ARRAY)return 0;
    for(size_t i=0;i<im.planes75.size();i++){
        auto* plane=im.planes75[i].Get();if(!plane)return 0;
        D3D11_TEXTURE2D_DESC d{};plane->GetDesc(&d);
        if(d.ArraySize!=1||d.MipLevels!=1||d.SampleDesc.Count!=1||d.Format!=DXGI_FORMAT_R24G8_TYPELESS)return 0;
        for(size_t j=0;j<i;j++)if(im.planes75[j].Get()==plane)return 0;
    }
    for(auto* peer:c->group->members)for(auto& item:peer->fb){
        auto& f=item.second;if(f.dsId!=name)continue;
        if(!f.depth||f.dsLayer>=im.depth||f.dsLayered)return 0;
        D3D11_DEPTH_STENCIL_VIEW_DESC dd{};f.depth->GetDesc(&dd);
        Ptr<ID3D11Resource> res;f.depth->GetResource(&res);
        if(dd.ViewDimension!=D3D11_DSV_DIMENSION_TEXTURE2D||res.Get()!=im.planes75[f.dsLayer].Get())return 0;
    }
    return U(im.planes75.size());
}
// A full array is needed only for GLSL array sampling or truly layered
// drawing. Snapshot each 2D resource, preserving all packed words, and
// create a new view. Keep the individual planes for subsequent non-layered
// draws. Promote atomically if a layered FBO is explicitly requested.
static bool arrayDepth75(Image& im,bool layered){
    try{
        if(im.planes75.empty()||im.planes75.size()!=im.depth){fail();return false;}
        D3D11_TEXTURE2D_DESC d{};im.planes75[0]->GetDesc(&d);
        if(d.ArraySize!=1||d.MipLevels!=1||d.Format!=DXGI_FORMAT_R24G8_TYPELESS){fail();return false;}
        if(!d.Width||!d.Height||size_t(d.Width)>SIZE_MAX/4/d.Height/im.depth){fail(GL_OUT_OF_MEMORY);return false;}
        if(layered){
            c->io->OMSetRenderTargets(0,nullptr,nullptr);
            c->targetDirty=c->dirty=true;
        }
        vector<vector<uint32_t>> words(im.depth);
        vector<D3D11_SUBRESOURCE_DATA> init(im.depth);
        for(U k=0;k<im.depth;k++){
            PackedSnapshot68 snap;
            if(!snap.begin(im.planes75[k].Get(),d.Width,d.Height)||!snap.read(0,words[k]))return false;
            init[k]={words[k].data(),d.Width*4,d.Width*d.Height*4};
        }
        d.ArraySize=im.depth;
        if(!layered)d.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        Ptr<Tex> array;
        if(!valid(c->dev->CreateTexture2D(&d,init.data(),&array)))return false;
        D3D11_SHADER_RESOURCE_VIEW_DESC sd={};
        sd.Format=DXGI_FORMAT_R24_UNORM_X8_TYPELESS;sd.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
        sd.Texture2DArray.MipLevels=1;sd.Texture2DArray.ArraySize=im.depth;
        Ptr<ID3D11ShaderResourceView> sampled;
        if(!valid(c->dev->CreateShaderResourceView(array.Get(),&sd,&sampled)))return false;
        if(layered){
            vector<std::pair<FB*,Ptr<ID3D11DepthStencilView>>> views;
            for(auto* peer:c->group->members)for(auto& item:peer->fb){
                auto& f=item.second;
                if(!f.depth||f.dsLayer>=im.depth)continue;
                Ptr<ID3D11Resource> old;f.depth->GetResource(&old);
                if(old.Get()!=im.planes75[f.dsLayer].Get())continue;
                D3D11_DEPTH_STENCIL_VIEW_DESC dd={};
                dd.Format=DXGI_FORMAT_D24_UNORM_S8_UINT;dd.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2DARRAY;
                dd.Texture2DArray={0,f.dsLayer,1};
                Ptr<ID3D11DepthStencilView> next;
                if(!valid(c->dev->CreateDepthStencilView(array.Get(),&dd,&next)))return false;
                views.emplace_back(&f,next);
            }
            for(auto& x:views)x.first->depth=std::move(x.second);
            im.mem=array;im.planes75.clear();
            for(auto* peer:c->group->members)peer->targetDirty=peer->dirty=true;
        }
        im.srv=sampled;++c->stat.uploads;
        return true;
    }catch(const std::bad_alloc&){fail(GL_OUT_OF_MEMORY);return false;}
}
