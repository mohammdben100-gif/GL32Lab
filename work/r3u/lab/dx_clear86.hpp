#pragma once
// The rasterizer applies the GL scissor through the viewport. A typed integer
// PS plus the hardware write mask preserves the other lanes in the attachment.
static bool gpuClear86(I index,const void* data,bool sign){
    if(index<0||index>7)return false;
    auto& state=c->fb[c->draw];auto f=state.output(index);
    if(!f||!f->tex||!f->view)return false;
    auto st=logical86(c->textures.at(f->tex));if(!st||st->sign!=sign)return false;
    if(frameStatus(state)!=GL_FRAMEBUFFER_COMPLETE){fail(GL_INVALID_FRAMEBUFFER_OPERATION);return true;}
    U mask=c->colorMasks[index]&((1u<<st->channels)-1u);
    D3D11_VIEWPORT vp{};
    if(!mask||!clearViewport70(*f,vp))return true;
    if(f->layered||c->feedback)return false;
    if(!clearTriangle70())return true;
    auto& shader=c->clearInt86[sign];
    if(!shader){
        string t=sign?"int4":"uint4",msg;
        auto blob=compile("cbuffer Clear86:register(b0){"+t+" value86;};"+t+" main():SV_Target0{return value86;}","ps_4_0",msg);
        if(!blob){fail();return true;}
        if(!valid(c->dev->CreatePixelShader(blob->GetBufferPointer(),blob->GetBufferSize(),nullptr,&shader)))return true;
    }
    auto& blend=c->writeInt86[mask];
    if(!blend){
        D3D11_BLEND_DESC desc{};
        auto& slot=desc.RenderTarget[0];slot.RenderTargetWriteMask=BYTE(mask);
        slot.SrcBlend=slot.SrcBlendAlpha=D3D11_BLEND_ONE;slot.DestBlend=slot.DestBlendAlpha=D3D11_BLEND_ZERO;
        slot.BlendOp=slot.BlendOpAlpha=D3D11_BLEND_OP_ADD;
        if(!valid(c->dev->CreateBlendState(&desc,&blend)))return true;
    }
    U v[4];memcpy(v,data,16);
    if(st->size!=4)for(auto& n:v)n=clamp86(sign?int64_t(int32_t(n)):int64_t(n),st->size,sign);
    auto io=c->io.Get();
    if(!c->clearValue86){
        c->clearValue86=makeBuffer(16,D3D11_BIND_CONSTANT_BUFFER,v);
        if(!c->clearValue86)return true;
        memcpy(c->lastInt86,v,16);++c->stat.uploads;
    }else if(memcmp(v,c->lastInt86,16)){
        io->UpdateSubresource(c->clearValue86.Get(),0,nullptr,v,0,0);
        memcpy(c->lastInt86,v,16);++c->stat.uploads;
    }
    io->OMSetRenderTargets(1,f->view.GetAddressOf(),nullptr);
    io->OMSetDepthStencilState(nullptr,0);io->OMSetBlendState(blend.Get(),nullptr,~0u);
    io->RSSetState(c->raster.Get());io->RSSetViewports(1,&vp);
    io->IASetInputLayout(nullptr);io->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    io->VSSetShader(c->resolveVS.Get(),nullptr,0);io->GSSetShader(nullptr,nullptr,0);
    io->PSSetConstantBuffers(0,1,c->clearValue86.GetAddressOf());io->PSSetShader(shader.Get(),nullptr,0);
    io->Draw(3,0);c->dirty=c->targetDirty=true;return true;
}
