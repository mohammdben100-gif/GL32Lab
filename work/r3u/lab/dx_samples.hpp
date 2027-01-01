#pragma once
// Experimental multi-rate color and depth sampling on a physical texture grid.
namespace gpu {
static void APIENTRY dFramebufferRenderbuffer(E,E,E,U);
// Rebuild dependent D3D views as a transaction. Keep the old COM references
// until all replacements have been created, including non-current FBOs.
static void replaceSurface(U id,Image replacement){
    auto& current=c->textures.at(id);
    vector<std::pair<U,FB>> saved;
    for(auto& [key,f]:c->fb)if(key&&f.uses(id))saved.emplace_back(key,f);
    std::swap(current,replacement);
    auto previous=c->draw;E previousError=c->error;c->error=0;
    for(auto& [key,original]:saved){
        c->draw=key;
        for(U index=0;index<8&&!c->error;index++){
            auto* slot=original.slot(index);
            if(!slot||slot->tex!=id)continue;
            attach(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0+index,current.target,id,0,slot->layer,slot->layered);
        }
        if(!c->error&&original.dsId==id){
            if(current.target==GL_RENDERBUFFER)
                dFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,id);
            else attach(GL_DRAW_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,current.target,id,0,original.dsLayer,original.dsLayered);
        }
        if(c->error)break;
    }
    c->draw=previous;
    if(c->error){
        std::swap(current,replacement);
        for(auto& [key,original]:saved)c->fb.at(key)=std::move(original);
    }
    if(previousError)c->error=previousError;
    c->dirty=c->targetDirty=true;
}
static I sampleCount153(I n){return n>4?8:n>2?4:n;}
static bool sampleExtent153(I w,I h,I layers,I n){
    return w>0&&h>0&&layers>0&&layers<=512&&w<=4096&&h<=4096&&
           U(w)<=8192/gridX(n)&&U(h)<=8192/gridY(n);
}
static bool sampleFormat153(E fmt){
    if(auto st=storage86(fmt))return st->channels!=3;
    return fmt==GL_DEPTH24_STENCIL8||fmt==GL_RGBA8||fmt==GL_RGBA32F;
}
static void sampleProxy153(bool array,I count,E fmt,I w,I h,I layers,B fixed){
    if(count<=0||w<0||h<0||layers<0){fail(GL_INVALID_VALUE);return;}
    if(!sampleFormat153(fmt)&&!bufferFormat146(fmt).gl&&!storage86(fmt)){
        fail(GL_INVALID_ENUM);return;
    }
    auto& level=c->proxy153[array];
    level={};
    if(!ssaa||count>8||!sampleFormat153(fmt))return;
    count=sampleCount153(count);
    if(!sampleExtent153(w,h,layers,count))return;
    // This path only inspects device capabilities. Do not allocate a grid
    // or touch the active texture, render targets or shared resources.
    auto supports=[](DXGI_FORMAT dx,U needed){
        U mask=0;
        return SUCCEEDED(c->dev->CheckFormatSupport(dx,&mask))&&(mask&needed)==needed;
    };
    if(fmt==GL_DEPTH24_STENCIL8){
        if(!supports(DXGI_FORMAT_R24G8_TYPELESS,D3D11_FORMAT_SUPPORT_TEXTURE2D)||
           !supports(DXGI_FORMAT_D24_UNORM_S8_UINT,D3D11_FORMAT_SUPPORT_DEPTH_STENCIL)||
           !supports(DXGI_FORMAT_R24_UNORM_X8_TYPELESS,D3D11_FORMAT_SUPPORT_SHADER_LOAD))return;
    }else if(!supports(gpu::format(fmt),D3D11_FORMAT_SUPPORT_TEXTURE2D|
                       D3D11_FORMAT_SUPPORT_RENDER_TARGET|D3D11_FORMAT_SUPPORT_SHADER_LOAD))return;
    level={w,h,layers,count,fmt,fixed!=0};
}
static void surface(U id,I count,E fmt,I w,I h,I layers,B fixed){
    if(!id||!c->textures.count(id)){fail();return;}
    if(count<0||w<0||h<0||layers<1||layers>512){fail(GL_INVALID_VALUE);return;}
    if(count>8){fail(GL_INVALID_VALUE);return;}
    if(count&&!ssaa){fail(GL_INVALID_OPERATION);return;}
    count=sampleCount153(count);
    bool depth=fmt==GL_DEPTH24_STENCIL8;
    // The ordered grid is a single-sample typed texture in D3D. Preserve
    // storage width and signedness through sampling, clearing and resolve.
    // RGB integer textures need a separate alpha rule for their fourth lane.
    const auto* integer=storage86(fmt);
    if(!sampleFormat153(fmt)){
        fail(GL_INVALID_ENUM);return;
    }
    U sx=gridX(count),sy=gridY(count);
    if((!w||!h)&&c->textures.at(id).target==GL_RENDERBUFFER){
        if(!sampleExtent153(std::max(1,w),std::max(1,h),layers,count)){fail(GL_INVALID_VALUE);return;}
        Image empty;empty.target=GL_RENDERBUFFER;empty.w=w;empty.h=h;empty.depth=1;
        empty.fmt=depth?DXGI_FORMAT_D24_UNORM_S8_UINT:gpu::format(fmt);
        empty.storage86=integer?fmt:0;empty.scaled=count;empty.fixed=true;
        replaceSurface(id,std::move(empty));return;
    }
    // Preserve the logical size limit. A 1920-wide 8x framebuffer needs a
    // private backing width of 7680 texels, valid on feature level 10.
    if(!sampleExtent153(w,h,layers,count)){fail(GL_INVALID_VALUE);return;}
    DXGI_FORMAT format=depth?DXGI_FORMAT_D24_UNORM_S8_UINT:gpu::format(fmt);
    bool depthImage=depth&&c->textures.at(id).target!=GL_RENDERBUFFER;
    if(depthImage)format=DXGI_FORMAT_R24G8_TYPELESS;
    U flags=depth?U(D3D11_BIND_DEPTH_STENCIL|(depthImage?D3D11_BIND_SHADER_RESOURCE:0)):U(D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE);
    bool split=depthImage&&c->textures.at(id).target==GL_TEXTURE_2D_MULTISAMPLE_ARRAY;
    D3D11_TEXTURE2D_DESC d={U(w)*sx,U(h)*sy,1,split?1u:U(layers),format,{1,0},D3D11_USAGE_DEFAULT,flags,0,0};
    Ptr<Tex> t;if(!valid(c->dev->CreateTexture2D(&d,nullptr,&t)))return;
    Image im=c->textures.at(id);im.srv.Reset();im.sampler.Reset();
    im.storage86=integer?fmt:0;
    im.planes75.clear();
    if(split){
        im.planes75.resize(layers);im.planes75[0]=t;
        for(int i=1;i<layers;i++)if(!valid(c->dev->CreateTexture2D(&d,nullptr,&im.planes75[i])))return;
    }else if(count&&im.target!=GL_RENDERBUFFER){
        D3D11_SHADER_RESOURCE_VIEW_DESC v={};v.Format=depthImage?DXGI_FORMAT_R24_UNORM_X8_TYPELESS:d.Format;
        if(im.target==GL_TEXTURE_2D_MULTISAMPLE_ARRAY){v.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2DARRAY;v.Texture2DArray.ArraySize=layers;v.Texture2DArray.MipLevels=1;}
        else{v.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;v.Texture2D.MipLevels=1;}
        Ptr<ID3D11ShaderResourceView> view;
        if(!valid(c->dev->CreateShaderResourceView(t.Get(),&v,&view)))return;
        im.srv=std::move(view);
    }
    c->dirty=true;im.mem=t;im.w=w;im.h=h;im.depth=layers;im.fmt=d.Format;im.scaled=count;im.fixed=fixed!=0;
    replaceSurface(id,std::move(im));
}
static void APIENTRY dGenRenderbuffers(I n,U* out){
    if(seq(n))while(n--){*out=c->id++;c->renderbuffers.insert(*out++);}
}
static void APIENTRY dBindRenderbuffer(E target,U id){
    if(target!=GL_RENDERBUFFER){fail(GL_INVALID_ENUM);return;}
    if(id&&!c->renderbuffers.count(id)){fail();return;}
    if(id)c->textures[id].target=GL_RENDERBUFFER;c->rb=id;
}
static B APIENTRY dIsRenderbuffer(U id){return id&&c->renderbuffers.count(id)&&c->textures.count(id);}
static void APIENTRY dDeleteRenderbuffers(I n,const U* ids){
    if(seq(n))while(n--){U id=*ids++;if(!c->renderbuffers.erase(id))continue;if(c->rb==id)c->rb=0;dDeleteTextures(1,&id);}
}
static void APIENTRY dRenderbufferStorage(E t,E fmt,I w,I h){if(t!=GL_RENDERBUFFER){fail(GL_INVALID_ENUM);return;}surface(c->rb,0,fmt,w,h,1,1);}
static void APIENTRY dRenderbufferStorageMultisample(E t,I samples,E fmt,I w,I h){
    if(t!=GL_RENDERBUFFER){fail(GL_INVALID_ENUM);return;}surface(c->rb,samples,fmt,w,h,1,1);
}
static void APIENTRY dTexImage2DMultisample(E t,I samples,E fmt,I w,I h,B fixed){
    if(t==GL_PROXY_TEXTURE_2D_MULTISAMPLE)return sampleProxy153(false,samples,fmt,w,h,1,fixed);
    if(t!=GL_TEXTURE_2D_MULTISAMPLE){fail(GL_INVALID_ENUM);return;}if(samples<=0){fail(GL_INVALID_VALUE);return;}
    surface(c->texture[t],samples,fmt,w,h,1,fixed);
}
static void APIENTRY dTexImage3DMultisample(E t,I samples,E fmt,I w,I h,I depth,B fixed){
    if(t==GL_PROXY_TEXTURE_2D_MULTISAMPLE_ARRAY)return sampleProxy153(true,samples,fmt,w,h,depth,fixed);
    if(t!=GL_TEXTURE_2D_MULTISAMPLE_ARRAY){fail(GL_INVALID_ENUM);return;}if(samples<=0){fail(GL_INVALID_VALUE);return;}
    surface(c->texture[t],samples,fmt,w,h,depth,fixed);
}
static void APIENTRY dGetRenderbufferParameteriv(E t,E name,I* p){
    if(t!=GL_RENDERBUFFER){fail(GL_INVALID_ENUM);return;}
    if(!c->rb){fail();return;}
    auto& im=c->textures[c->rb];switch(name){
    case GL_RENDERBUFFER_WIDTH:*p=im.w;return;case GL_RENDERBUFFER_HEIGHT:*p=im.h;return;
    case GL_RENDERBUFFER_SAMPLES:*p=im.scaled;return;
    case GL_RENDERBUFFER_DEPTH_SIZE:case GL_RENDERBUFFER_STENCIL_SIZE:
    case GL_RENDERBUFFER_RED_SIZE:case GL_RENDERBUFFER_GREEN_SIZE:case GL_RENDERBUFFER_BLUE_SIZE:case GL_RENDERBUFFER_ALPHA_SIZE:
        *p=describe107(im).bits[name-GL_RENDERBUFFER_RED_SIZE];return;
    case GL_RENDERBUFFER_INTERNAL_FORMAT:*p=im.fmt==DXGI_FORMAT_UNKNOWN?GL_RGBA:im.storage86?im.storage86:glStorageFormat(im.fmt);return;default:fail(GL_INVALID_ENUM);}
}
static void APIENTRY dFramebufferRenderbuffer(E t,E a,E target,U id){
    if(target!=GL_RENDERBUFFER||(t!=GL_FRAMEBUFFER&&t!=GL_DRAW_FRAMEBUFFER&&t!=GL_READ_FRAMEBUFFER)){fail(GL_INVALID_ENUM);return;}
    U name=t==GL_READ_FRAMEBUFFER?c->read:c->draw;
    if(!name||(id&&!dIsRenderbuffer(id))){fail();return;}
    auto& f=c->fb.at(name);
    if(a==GL_DEPTH_STENCIL_ATTACHMENT){
        if(!id){f.dsId=f.dsLayer=0;f.dsLayered=false;f.depth.Reset();c->dirty=true;return;}
        auto& im=c->textures.at(id);
        if(!im.mem){f.dsId=id;f.dsLayer=0;f.dsLayered=false;f.depth.Reset();c->dirty=true;return;}
        if(im.fmt!=DXGI_FORMAT_D24_UNORM_S8_UINT){fail();return;}
        Ptr<ID3D11DepthStencilView> view;
        if(!valid(c->dev->CreateDepthStencilView(im.mem.Get(),nullptr,&view)))return;
        f.dsId=id;f.dsLayer=0;f.dsLayered=false;f.depth=view;c->dirty=true;return;
    }
    if(id&&c->textures.at(id).fmt==DXGI_FORMAT_D24_UNORM_S8_UINT){fail();return;}
    attach(t,a,GL_RENDERBUFFER,id,0,0,false);
}
static void APIENTRY dGetMultisamplefv(E p,U i,F* value){
    if(p!=GL_SAMPLE_POSITION){fail(GL_INVALID_ENUM);return;}
    U n=c->fb[c->draw].scaled;
    if(i>=n){fail(GL_INVALID_VALUE);return;}
    value[0]=((i%gridX(n))+.5f)/gridX(n);value[1]=((i/gridX(n))+.5f)/gridY(n);
}
static void APIENTRY dSampleMaski(U i,GLbitfield bits){if(i){fail(GL_INVALID_VALUE);return;}c->sampleBits=bits;c->dirty=true;}
static void maskedClear65(FB& f,const F* values,U mask){
    D3D11_VIEWPORT vp{};
    if(!clearViewport70(f,vp)||!clearTriangle70())return;
    string log;
    if(!c->maskedClear){
       auto blob=compile("cbuffer Clear:register(b0){float4 color;};float4 main():SV_Target0{return color;}","ps_4_0",log);
       if(!blob){fail();return;}
       if(!valid(c->dev->CreatePixelShader(blob->GetBufferPointer(),blob->GetBufferSize(),nullptr,&c->maskedClear)))return;
    }
    auto& state=c->clearMasks[mask];
    if(!state){
       D3D11_BLEND_DESC blend={};blend.RenderTarget[0].RenderTargetWriteMask=BYTE(mask);
       if(!valid(c->dev->CreateBlendState(&blend,&state)))return;
    }
    auto io=c->io.Get();
    if(!c->clearData)c->clearData=makeBuffer(16,D3D11_BIND_CONSTANT_BUFFER,values);
    else io->UpdateSubresource(c->clearData.Get(),0,nullptr,values,0,0);
    if(!c->clearData)return;
    ++c->stat.uploads;
    auto buffer=c->clearData.Get();auto view=f.view.Get();
    io->RSSetState(c->raster.Get());io->RSSetViewports(1,&vp);
    io->OMSetRenderTargets(1,&view,nullptr);io->OMSetBlendState(state.Get(),nullptr,~0u);
    io->OMSetDepthStencilState(c->depthState.Get(),0);
    io->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    io->IASetInputLayout(nullptr);io->VSSetShader(c->resolveVS.Get(),nullptr,0);
    io->GSSetShader(nullptr,nullptr,0);io->PSSetShader(c->maskedClear.Get(),nullptr,0);
    io->PSSetConstantBuffers(0,1,&buffer);io->Draw(3,0);
    c->dirty=c->targetDirty=true;
}
static void resolve(FB& a,FB& b,I x,I y,I u,I v,I w,I h){
    const bool expand=!a.scaled&&b.scaled;
    E type=a.tex?c->textures.at(a.tex).target:GL_TEXTURE_2D;
    bool array=type==GL_TEXTURE_2D_MULTISAMPLE_ARRAY||type==GL_TEXTURE_2D_ARRAY;
    if(!a.source){
        if(type!=GL_TEXTURE_2D&&type!=GL_RENDERBUFFER&&!array){fail();return;}
        Ptr<ID3D11Resource> image;a.view->GetResource(&image);
        D3D11_SHADER_RESOURCE_VIEW_DESC sd={};sd.Format=fbFormat(a);
        if(array){
            sd.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
            sd.Texture2DArray={0,1,a.layer,1};
        }else{sd.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;sd.Texture2D={0,1};}
        if(!valid(c->dev->CreateShaderResourceView(image.Get(),&sd,&a.source)))return;
    }
    string message;
    if(!c->resolveVS){
        auto vs=compile("float4 main(uint j:SV_VertexID):SV_Position{return float4(j==1?3.0:-1.0,j==2?3.0:-1.0,0.0,1.0);}","vs_4_0",message);
        if(!vs){fail();return;}
        if(!valid(c->dev->CreateVertexShader(vs->GetBufferPointer(),vs->GetBufferSize(),nullptr,&c->resolveVS)))return;
    }
    // At the exact midpoint of four adjacent UNORM texels the linear filter
    // implements the same box average in a single texture operation.
    bool filter=!array&&a.scaled==4&&fbFormat(a)==DXGI_FORMAT_R8G8B8A8_UNORM;
    if(filter&&!c->downsample){
        D3D11_SAMPLER_DESC s{};s.Filter=D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT;s.MaxAnisotropy=1;
        s.AddressU=s.AddressV=s.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;s.ComparisonFunc=D3D11_COMPARISON_NEVER;
        if(!valid(c->dev->CreateSamplerState(&s,&c->downsample)))return;
    }
    U rate=expand?b.scaled:a.scaled;
    const char category=componentClass(fbFormat(a));
    const int kind=category=='i'?1:category=='u'?2:0;
    auto& shader=c->resolvePS[kind][array][filter?4:(expand?5:0)+(rate==8?3:rate==4?2:rate==2?1:0)];
    if(!shader){
        string ps=array?"Texture2DArray<float4> t:register(t0);float4 s(int2 p){return t.Load(int4(p,0,0));}":
            "Texture2D<float4> t:register(t0);float4 s(int2 p){return t.Load(int3(p,0));}";
        ps+="cbuffer Shift:register(b10){int4 shift;};float4 main(float4 p:SV_Position):SV_Target{";
        if(kind){
            const string value=kind==1?"int4":"uint4";
            const string grid="int2("+std::to_string(gridX(rate))+","+std::to_string(gridY(rate))+")";
            ps=string(array?"Texture2DArray<":"Texture2D<")+value+"> t:register(t0);cbuffer Shift:register(b10){int4 shift;};";
            ps+=value+" main(float4 p:SV_Position):SV_Target{int2 q=";
            if(expand)ps+="int2(p.xy)/"+grid+"+shift.xy;";
            else ps+="(int2(p.xy)+shift.xy)*"+grid+"+int2(0,"+std::to_string(gridY(rate)-1)+");";
            ps+=array?"return t.Load(int4(q,0,0));}":"return t.Load(int3(q,0));}";
        }else if(expand){
            ps+="int2 q=int2(uint2(p.xy)/uint2("+std::to_string(gridX(rate))+","+std::to_string(gridY(rate))+"));return s(q+shift.xy);}";
        }else{
            ps+="int2 q=(int2(p.xy)+shift.xy)*int2("+std::to_string(gridX(rate))+","+std::to_string(gridY(rate))+");float4 sum=0;";
            for(U i=0;i<rate;++i)ps+="sum+=s(q+int2("+std::to_string(i%gridX(rate))+","+std::to_string(i/gridX(rate))+"));";
            ps+="return sum/"+std::to_string(rate)+".0;}";
        }
        if(filter)ps="Texture2D<float4> t:register(t0);SamplerState linearFilter:register(s0);cbuffer Shift:register(b10){int4 shift;};"
            "float4 main(float4 p:SV_Position):SV_Target{float2 uv=(p.xy+float2(shift.xy))/float2(shift.zw);return t.SampleLevel(linearFilter,uv,0);}";
        auto blob=compile(ps,"ps_4_0",message);if(!blob){fail();return;}
        if(!valid(c->dev->CreatePixelShader(blob->GetBufferPointer(),blob->GetBufferSize(),nullptr,&shader)))return;
    }
    auto io=c->io.Get();auto target=b.view.Get();auto source=a.source.Get();
    std::array<I,4> offset{x-u,y-v,I(a.width),I(a.height)};
    if(!c->resolveData||offset!=c->resolveLast){
        if(!c->resolveData)c->resolveData=makeBuffer(16,D3D11_BIND_CONSTANT_BUFFER,offset.data());
        else io->UpdateSubresource(c->resolveData.Get(),0,nullptr,offset.data(),0,0);
        if(!c->resolveData)return;
        c->resolveLast=offset;++c->stat.uploads;
    }
    auto shift=c->resolveData.Get();io->PSSetConstantBuffers(10,1,&shift);
    io->RSSetState(c->raster.Get());io->OMSetRenderTargets(1,&target,nullptr);io->OMSetBlendState(nullptr,nullptr,~0u);
    U sx=gridX(b.scaled),sy=gridY(b.scaled);
    io->OMSetDepthStencilState(c->depthState.Get(),0);D3D11_VIEWPORT viewport={F(u*sx),F(v*sy),F(w*sx),F(h*sy),0,1};
    io->RSSetViewports(1,&viewport);io->IASetInputLayout(nullptr);
    io->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    io->VSSetShader(c->resolveVS.Get(),nullptr,0);io->GSSetShader(nullptr,nullptr,0);
    io->PSSetShader(shader.Get(),nullptr,0);io->PSSetShaderResources(0,1,&source);
    if(filter)io->PSSetSamplers(0,1,c->downsample.GetAddressOf());
    io->Draw(3,0);source=nullptr;io->PSSetShaderResources(0,1,&source);
    if(expand)++c->stat.copies;else ++c->stat.resolves;
    c->targetDirty=true;
}
}
