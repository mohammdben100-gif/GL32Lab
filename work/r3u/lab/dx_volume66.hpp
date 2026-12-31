// Gen4 driver: tall 3D textures sample normally but offset copies above
// layer 511 can address layer zero. Use shader loads and explicit slice RTVs.
static bool volumePass66(ID3D11ShaderResourceView* src,ID3D11RenderTargetView* dst,
                         U w,U h,U slice,U rows,bool unpack){
 auto io=c->io.Get();string log;
 if(!c->resolveVS){
    auto blob=compile("float4 main(uint j:SV_VertexID):SV_Position{return float4(j==1?3.0:-1.0,j==2?3.0:-1.0,0.0,1.0);}","vs_4_0",log);
    if(!blob){fail();return false;}
    if(!valid(c->dev->CreateVertexShader(blob->GetBufferPointer(),blob->GetBufferSize(),nullptr,&c->resolveVS)))return false;
 }
 auto& shader=c->volumePS[unpack?1:0];
 if(!shader){
    const char* source=unpack?
       "Texture2D<float4> image:register(t0);cbuffer Vol:register(b0){uint2 origin;uint2 reserved;};float4 main(float4 p:SV_Position):SV_Target{return image.Load(int3(uint2(p.xy)-origin,0));}":
       "Texture3D<float4> image:register(t0);cbuffer Vol:register(b0){uint base;uint rows;uint2 reserved;};float4 main(float4 p:SV_Position):SV_Target{uint y=uint(p.y);return image.Load(int4(uint(p.x),y%rows,base+y/rows,0));}";
    auto blob=compile(source,"ps_4_0",log);
    if(!blob){fail();return false;}
    if(!valid(c->dev->CreatePixelShader(blob->GetBufferPointer(),blob->GetBufferSize(),nullptr,&shader)))return false;
 }
 U values[]={slice,rows,0,0};
 if(!c->volumeData)c->volumeData=makeBuffer(16,D3D11_BIND_CONSTANT_BUFFER,values);
 else io->UpdateSubresource(c->volumeData.Get(),0,nullptr,values,0,0);
 if(!c->volumeData)return false;
 auto constants=c->volumeData.Get();
 D3D11_VIEWPORT vp={unpack?F(slice):0.f,unpack?F(rows):0.f,F(w),F(h),0,1};
 io->RSSetState(c->raster.Get());io->RSSetViewports(1,&vp);
 io->OMSetRenderTargets(1,&dst,nullptr);io->OMSetBlendState(nullptr,nullptr,~0u);
 io->OMSetDepthStencilState(c->depthState.Get(),0);
 io->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
 io->IASetInputLayout(nullptr);io->VSSetShader(c->resolveVS.Get(),nullptr,0);
 io->GSSetShader(nullptr,nullptr,0);io->PSSetShader(shader.Get(),nullptr,0);
 io->PSSetConstantBuffers(0,1,&constants);io->PSSetShaderResources(0,1,&src);io->Draw(3,0);
 ID3D11ShaderResourceView* empty=nullptr;
 io->PSSetShaderResources(0,1,&empty);io->OMSetRenderTargets(0,nullptr,nullptr);
 c->dirty=c->targetDirty=true;++c->stat.draws;return true;
}
static void readVolume66(Image& im,void* dest){
 if(!im.srv||c->feedback){fail();return;}
 U count=std::min(im.depth,std::max(1u,std::min(4096u/im.h,(8u<<20)/(4u*im.w*im.h))));
 D3D11_TEXTURE2D_DESC td={im.w,im.h*count,1,1,im.fmt,{1,0},D3D11_USAGE_DEFAULT,D3D11_BIND_RENDER_TARGET,0,0};
 Ptr<Tex> color,staging;Ptr<View> view;
 if(!valid(c->dev->CreateTexture2D(&td,nullptr,&color))||
    !valid(c->dev->CreateRenderTargetView(color.Get(),nullptr,&view)))return;
 td.Usage=D3D11_USAGE_STAGING;td.BindFlags=0;td.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
 if(!valid(c->dev->CreateTexture2D(&td,nullptr,&staging)))return;
 size_t stride=(im.w*4+c->pack-1)&~(c->pack-1);
 for(U start=0;start<im.depth;start+=count){
    U n=std::min(count,im.depth-start);
    if(!volumePass66(im.srv.Get(),view.Get(),im.w,im.h*n,start,im.h,false))return;
    c->io->CopyResource(staging.Get(),color.Get());D3D11_MAPPED_SUBRESOURCE map{};
    if(!valid(c->io->Map(staging.Get(),0,D3D11_MAP_READ,0,&map)))return;
    for(U z=0;z<n;z++)for(U y=0;y<im.h;y++)
       memcpy((BYTE*)dest+((size_t(z)+start)*im.h+y)*stride,(BYTE*)map.pData+(size_t(z+1)*im.h-1-y)*map.RowPitch,im.w*4);
    c->io->Unmap(staging.Get(),0);++c->stat.reads;
 }
}
static void writePlane66(Image& im,U z,U x,U y,U w,U h,const BYTE* pixels,U pitch){
 if(c->feedback){fail();return;}
 D3D11_TEXTURE2D_DESC td={w,h,1,1,im.fmt,{1,0},D3D11_USAGE_DEFAULT,D3D11_BIND_SHADER_RESOURCE,0,0};
 D3D11_SUBRESOURCE_DATA initial={pixels,pitch,0};
 Ptr<Tex> source;Ptr<ID3D11ShaderResourceView> srv;Ptr<View> view;
 D3D11_RENDER_TARGET_VIEW_DESC vd{};vd.Format=im.fmt;vd.ViewDimension=D3D11_RTV_DIMENSION_TEXTURE3D;
 vd.Texture3D={0,z,1};
 if(!valid(c->dev->CreateTexture2D(&td,&initial,&source))||
    !valid(c->dev->CreateShaderResourceView(source.Get(),nullptr,&srv))||
    !valid(c->dev->CreateRenderTargetView(im.mem.Get(),&vd,&view)))return;
 if(volumePass66(srv.Get(),view.Get(),w,h,x,y,true))++c->stat.uploads;
}
