#pragma once
// Included inside namespace gpu. Depth-stencil resources cannot be copy
// destinations on FL10. Stage a complete source layer, merge exact packed
// words, create initialized storage, then publish new views as one operation.
// Never issue a copy from a nonzero array slice into a smaller staging
// allocation. The 4 Series driver can hang on that path. Snapshot once,
// using a matching resource layout for all subresources.
struct PackedSnapshot68{
    Ptr<Tex> stage;
    D3D11_TEXTURE2D_DESC desc{};
    bool begin(ID3D11Resource* resource,U width,U height){
        Ptr<Tex> tex;
        if(!resource||!valid(resource->QueryInterface(IID_PPV_ARGS(tex.GetAddressOf()))))return false;
        tex->GetDesc(&desc);
        if(!width||!height||height>SIZE_MAX/4/width||desc.Width!=width||desc.Height!=height||
           desc.MipLevels!=1||desc.SampleDesc.Count!=1){fail();return false;}
        desc.Usage=D3D11_USAGE_STAGING;desc.BindFlags=desc.MiscFlags=0;
        desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;desc.Format=DXGI_FORMAT_R24G8_TYPELESS;
        if(!valid(c->dev->CreateTexture2D(&desc,nullptr,&stage)))return false;
#ifdef GL32_VERIFY_UPLOAD
        printf("D24S8 snapshot %u x %u x %u\n",width,height,desc.ArraySize);fflush(stdout);
#endif
        c->io->CopyResource(stage.Get(),resource);++c->stat.copies;
        return true;
    }
    bool read(U layer,vector<uint32_t>& out){
    U width=desc.Width,height=desc.Height;
    if(layer>=desc.ArraySize||!stage){fail();return false;}
    out.resize(size_t(width)*height);
    D3D11_MAPPED_SUBRESOURCE data{};
#ifdef GL32_VERIFY_UPLOAD
    printf("D24S8 map layer=%u\n",layer);fflush(stdout);
#endif
    ULONGLONG start=GetTickCount64();
    for(bool submitted=false;;){
        HRESULT hr=c->io->Map(stage.Get(),layer,D3D11_MAP_READ,D3D11_MAP_FLAG_DO_NOT_WAIT,&data);
        if(hr!=DXGI_ERROR_WAS_STILL_DRAWING){if(!valid(hr))return false;break;}
        if(GetTickCount64()-start>=1500){fail();return false;}
        if(!submitted){c->io->Flush();submitted=true;}else Sleep(1);
    }
    bool ok=data.pData&&data.RowPitch>=width*4;
    if(ok)for(U i=0;i<height;i++)
        memcpy(out.data()+size_t(i)*width,(BYTE*)data.pData+size_t(i)*data.RowPitch,width*4);
    c->io->Unmap(stage.Get(),layer);++c->stat.reads;
    if(!ok)fail();return ok;
    }
};
#include "dx_planes75.hpp"
static bool blitPacked68(const FB& a,FB& b,U x,U y,U u,U v,U w,U h,U bits){
    try{
        const U srcSlice=physicalLayer75(a),dstSlice=physicalLayer75(b);
        const bool split=b.dsId&&!c->textures.at(b.dsId).planes75.empty();
        int sx=a.scaled?gridX(a.scaled):1,sy=a.scaled?gridY(a.scaled):1;
        U sw=a.width*sx,sh=a.height*sy,dw=b.width*sx,dh=b.height*sy;
        Ptr<ID3D11Resource> src,dst;
        a.depth->GetResource(&src);b.depth->GetResource(&dst);
        Ptr<Tex> old;
        if(!valid(dst.As(&old)))return false;
        D3D11_TEXTURE2D_DESC desc{};old->GetDesc(&desc);
        if(desc.Width!=dw||desc.Height!=dh||desc.MipLevels!=1||desc.SampleDesc.Count!=1||
           desc.ArraySize<=dstSlice||(desc.Format!=DXGI_FORMAT_D24_UNORM_S8_UINT&&desc.Format!=DXGI_FORMAT_R24G8_TYPELESS)){
            fail();return false;
        }
        c->io->OMSetRenderTargets(0,nullptr,nullptr);c->targetDirty=c->dirty=true;
        vector<uint32_t> input;
        PackedSnapshot68 source,targetData;
        bool same=src.Get()==dst.Get();
        if(!source.begin(src.Get(),sw,sh)||!source.read(srcSlice,input))return false;
        if(!same&&!targetData.begin(dst.Get(),dw,dh))return false;
        vector<vector<uint32_t>> planes(desc.ArraySize);
        vector<D3D11_SUBRESOURCE_DATA> init(desc.ArraySize);
        for(U i=0;i<desc.ArraySize;i++){
            auto& target=planes[i];
            if(same&&srcSlice==i)target=input;
            else if(!(same?source:targetData).read(i,target))return false;
            if(i==dstSlice){
                offline67::Plane from{input.data(),input.size(),sw,int(a.width),int(a.height),sx,sy};
                offline67::Plane to{target.data(),target.size(),dw,int(b.width),int(b.height),sx,sy};
                if(!offline67::copyPlane(from,to,{I(x),I(y),I(x+w),I(y+h)},{I(u),I(v),I(u+w),I(v+h)},
                   {0,0,I(b.width),I(b.height)},bits&GL_DEPTH_BUFFER_BIT,bits&GL_STENCIL_BUFFER_BIT)){
                    fail();return false;
                }
            }
            init[i]={target.data(),dw*4,dw*dh*4};
        }
        source.stage.Reset();targetData.stage.Reset();
        Ptr<Tex> replacement;
#ifdef GL32_VERIFY_UPLOAD
        puts("D24S8 create initialized replacement");fflush(stdout);
#endif
        if(!valid(c->dev->CreateTexture2D(&desc,init.data(),&replacement)))return false;
#if defined(_DEBUG) || defined(GL32_VERIFY_UPLOAD)
        vector<uint32_t> actual;
        PackedSnapshot68 verify;
        if(!verify.begin(replacement.Get(),dw,dh))return false;
        for(U i=0;i<desc.ArraySize;i++){
            if(!verify.read(i,actual))return false;
            if(actual!=planes[i]){fail();return false;}
#ifdef GL32_VERIFY_UPLOAD
            printf("D24S8 layer=%u/%u words=%zu exact source=%08x result=%08x\n",i,desc.ArraySize,actual.size(),input[0],actual[0]);
#endif
        }
#endif
        Ptr<ID3D11ShaderResourceView> sampled;
        if(!split&&b.dsId&&c->textures.at(b.dsId).srv){
            D3D11_SHADER_RESOURCE_VIEW_DESC sd{};
            c->textures.at(b.dsId).srv->GetDesc(&sd);
            if(!valid(c->dev->CreateShaderResourceView(replacement.Get(),&sd,&sampled)))return false;
        }
        using DSV=Ptr<ID3D11DepthStencilView>;
        vector<std::pair<FB*,DSV>> views;
        for(Context* peer:c->group->members)for(auto& entry:peer->fb){
            auto& frame=entry.second;
            if(!frame.depth)continue;
            Ptr<ID3D11Resource> backing;
            frame.depth->GetResource(&backing);
            if(backing.Get()!=dst.Get())continue;
            D3D11_DEPTH_STENCIL_VIEW_DESC dd{};frame.depth->GetDesc(&dd);
            DSV next;
            if(!valid(c->dev->CreateDepthStencilView(replacement.Get(),&dd,&next)))return false;
            views.emplace_back(&frame,next);
        }
        if(views.empty()){fail();return false;}
        if(split){
            auto& im=c->textures.at(b.dsId);
            im.planes75.at(b.dsLayer)=replacement;
            if(!b.dsLayer)im.mem=replacement;
            im.srv.Reset();
        }else if(b.dsId){
            auto& im=c->textures.at(b.dsId);im.mem=replacement;im.srv=sampled;
        }
        for(auto& view:views)view.first->depth=std::move(view.second);
        // A packed blit replaces the storage. Publish the new default
        // depth view to the HWND too, including observers outside this
        // GL share group. Named FBOs never replace the window backing.
        if(&b==&c->fb.at(0)&&c->drawable118)c->drawable118->depth=b.depth;
        for(Context* peer:c->group->members)peer->dirty=peer->targetDirty=true;
        return true;
    }catch(const std::bad_alloc&){fail(GL_OUT_OF_MEMORY);return false;}
}
