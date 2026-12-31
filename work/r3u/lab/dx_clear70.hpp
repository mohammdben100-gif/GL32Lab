#pragma once
// Included in namespace gpu. An empty intersection is a successful clear
// of zero pixels. Use a physical viewport to cover every stored sample.
static bool clippedClear70(const FB& f){
    return c->scissor&&c->box!=std::array<I,4>{0,0,I(f.width),I(f.height)};
}
static bool clearViewport70(const FB& f,D3D11_VIEWPORT& vp){
    int64_t x=0,y=0,endX=f.width,endY=f.height;
    if(c->scissor){
        x=std::max<int64_t>(0,c->box[0]);y=std::max<int64_t>(0,c->box[1]);
        endX=std::min<int64_t>(endX,int64_t(c->box[0])+c->box[2]);
        endY=std::min<int64_t>(endY,int64_t(c->box[1])+c->box[3]);
    }
    if(x>=endX||y>=endY)return false;
    U sx=gridX(f.scaled),sy=gridY(f.scaled);
    vp={F(x*sx),F((f.height-endY)*sy),F((endX-x)*sx),F((endY-y)*sy),0,1};
    return true;
}
static bool clearTriangle70(){
    if(c->resolveVS)return true;
    string log;
    auto blob=compile("float4 main(uint j:SV_VertexID):SV_Position{return float4(j==1?3.0:-1.0,j==2?3.0:-1.0,0.0,1.0);}","vs_4_0",log);
    if(!blob){fail();return false;}
    return valid(c->dev->CreateVertexShader(blob->GetBufferPointer(),blob->GetBufferSize(),nullptr,&c->resolveVS));
}
static void clearDepthRect70(FB& f,U flags,float z,int stencil,BYTE writeMask){
    D3D11_VIEWPORT vp{};
    if(!clearViewport70(f,vp))return;
    if(f.dsLayered||c->feedback){fail();return;}
    if(!clearTriangle70())return;
    auto& state=c->depthClearStates70[(flags<<8)|writeMask];
    if(!state){
        D3D11_DEPTH_STENCIL_DESC desc{};
        desc.DepthEnable=(flags&D3D11_CLEAR_DEPTH)!=0;
        desc.DepthWriteMask=desc.DepthEnable?D3D11_DEPTH_WRITE_MASK_ALL:D3D11_DEPTH_WRITE_MASK_ZERO;
        desc.DepthFunc=D3D11_COMPARISON_ALWAYS;
        desc.StencilEnable=(flags&D3D11_CLEAR_STENCIL)!=0;
        desc.StencilReadMask=255;desc.StencilWriteMask=writeMask;
        desc.FrontFace.StencilFailOp=desc.FrontFace.StencilDepthFailOp=D3D11_STENCIL_OP_KEEP;
        desc.FrontFace.StencilPassOp=D3D11_STENCIL_OP_REPLACE;
        desc.FrontFace.StencilFunc=D3D11_COMPARISON_ALWAYS;
        desc.BackFace=desc.FrontFace;
        if(!valid(c->dev->CreateDepthStencilState(&desc,&state)))return;
    }
    vp.MinDepth=vp.MaxDepth=std::clamp(z,0.f,1.f);
    auto io=c->io.Get();
    io->OMSetRenderTargets(0,nullptr,f.depth.Get());
    io->OMSetDepthStencilState(state.Get(),BYTE(stencil));
    io->OMSetBlendState(nullptr,nullptr,~0u);
    io->RSSetState(c->raster.Get());io->RSSetViewports(1,&vp);
    io->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    io->IASetInputLayout(nullptr);io->VSSetShader(c->resolveVS.Get(),nullptr,0);
    io->GSSetShader(nullptr,nullptr,0);io->PSSetShader(nullptr,nullptr,0);
    io->Draw(3,0);c->dirty=c->targetDirty=true;
}
