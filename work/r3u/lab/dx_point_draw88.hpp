// On this FL10 path, rebinding with APPEND after an intervening stream
// overwrites earlier vertices. Read only the emitted count, only if a later
// draw needs the offset. Never stage or decode any of the vertices here.
static bool resumePoint89(){
    if(!c->pendingPoint89)return true;
    auto io=c->io.Get();
    D3D11_QUERY_DATA_SO_STATISTICS info{};
    auto start=GetTickCount64();
    for(;;){
        HRESULT h=io->GetData(c->pointWritten89.Get(),&info,sizeof info,0);
        if(h==S_OK)break;
        if(!valid(h))return false;
        if(GetTickCount64()-start>1500){fail();return false;}
        SwitchToThread();
    }
    c->pendingPoint89=false;c->pointOffset89+=info.NumPrimitivesWritten;
    if(c->p->captureStages[c->captureSlot68].splitStream[0])return true;
    Buf* slots[maxSlots66]{};U offsets[maxSlots66]{};
    for(U i=0;i<c->activeSlots;i++){
        auto& s=c->so[i];auto& b=c->buffers.at(s.id);
        slots[i]=c->streamRange[i]?c->streamRange[i].Get():b.mem.Get();
        U stride=0;
        if(c->activeSlots==1)for(auto& x:c->p->linkedCapture)stride+=4*x.width;
        else stride=c->p->linkedCapture[i].width*4;
        uint64_t limit=s.range?s.len:b.bytes-s.start;
        offsets[i]=c->streamStarts[i]+U(std::min(limit,c->pointOffset89*stride));
    }
    io->SOSetTargets(c->activeSlots,slots,offsets);
    return true;
}
// Scratch buffers per device context. The transform feedback bindings
// belong to the application and must not consume the expanded vertices.
template<typename Draw,typename Capture>
static void rasterPoints88(E mode,U count,U instances,Draw draw,Capture capture){
    auto io=c->io.Get();auto p=c->p;auto& pass=p->points88;
    U primitives=count;
    switch(mode){
    case GL_LINES:primitives=count/2;break;
    case GL_TRIANGLES:primitives=count/3;break;
    case GL_LINES_ADJACENCY:primitives=count/4;break;
    case GL_TRIANGLES_ADJACENCY:primitives=count/6;break;
    case GL_LINE_STRIP:primitives=count>1?count-1:0;break;
    case GL_TRIANGLE_STRIP:primitives=count>2?count-2:0;break;
    case GL_LINE_STRIP_ADJACENCY:primitives=count>3?count-3:0;break;
    case GL_TRIANGLE_STRIP_ADJACENCY:primitives=count>=6?(count-4)/2:0;break;
    }
    if(!primitives)return;
    if(pass.emit){
        uint64_t invocations=uint64_t(primitives)*instances;
        U bytes=U(p->maxEmit)*pass.stride;
        if(invocations>UINT_MAX/bytes){fail(GL_OUT_OF_MEMORY);return;}
        U need=U(invocations*bytes);
        if(pass.upper){
            U upper=U(invocations*p->maxEmit*pass.upperStride);
            if(upper>c->upperCapacity89){
                auto next=makeBuffer(upper,D3D11_BIND_STREAM_OUTPUT|D3D11_BIND_SHADER_RESOURCE);
                if(!next)return;
                D3D11_SHADER_RESOURCE_VIEW_DESC desc={};
                desc.Format=DXGI_FORMAT_R32G32B32A32_UINT;
                desc.ViewDimension=D3D11_SRV_DIMENSION_BUFFER;
                desc.Buffer.NumElements=upper/16;
                Ptr<ID3D11ShaderResourceView> view;
                if(!valid(c->dev->CreateShaderResourceView(next.Get(),&desc,&view)))return;
                c->pointView89=std::move(view);c->pointUpper89=std::move(next);c->upperCapacity89=upper;
            }
        }
        if(need>c->pointCapacity88){
            auto next=makeBuffer(need,D3D11_BIND_STREAM_OUTPUT|D3D11_BIND_VERTEX_BUFFER);
            if(!next)return;
            c->pointStream88=std::move(next);c->pointCapacity88=need;
        }
    }
    if(!pass.emit&&!c->feedback&&!pass.unexpanded){
        auto source=pass.original.Get();
        if(!source||!valid(c->dev->CreateGeometryShader(source->GetBufferPointer(),source->GetBufferSize(),nullptr,&pass.unexpanded)))return;
    }
    if(c->feedback&&c->retained91){c->pointWritten89.Reset();c->retained91=false;}
    if(c->feedback&&(c->generated91||c->written91)){
        // Retain each query until the application reads it. Never restart
        // a counter while an earlier result is still pending.
        c->pointWritten89.Reset();
        if(!issue91(true,Counter91::Generated,c->pointWritten89))return;
        c->retained91=true;
    }else if(c->feedback&&!c->pointWritten89){
        D3D11_QUERY_DESC desc={D3D11_QUERY_SO_STATISTICS,0};
        if(!valid(c->dev->CreateQuery(&desc,&c->pointWritten89)))return;
    }
    View* targets[8]{};ID3D11DepthStencilView* ds=nullptr;
    Ptr<ID3D11PixelShader> ps;
    io->OMGetRenderTargets(8,targets,&ds);io->PSGetShader(&ps,nullptr,nullptr);
    io->OMSetRenderTargets(0,nullptr,nullptr);io->PSSetShader(nullptr,nullptr,0);
    Ptr<GS> prior;
    if(c->feedback){
        if(!c->generated91&&!c->written91)io->Begin(c->pointWritten89.Get());
        capture(count,draw);
        io->End(c->pointWritten89.Get());c->pendingPoint89=true;
        io->GSGetShader(&prior,nullptr,nullptr);
        io->SOSetTargets(0,nullptr,nullptr);
    }
    if(pass.emit){
        Buf* stream=c->pointStream88.Get();UINT zero=0;
        if(pass.upper){
            io->SOSetTargets(1,c->pointUpper89.GetAddressOf(),&zero);
            io->GSSetShader(pass.upper.Get(),nullptr,0);draw();++c->stat.stream;
        }
        io->SOSetTargets(1,&stream,&zero);
        io->GSSetShader(pass.emit.Get(),nullptr,0);
        if(c->feedback)draw();else issueDraw91(draw,false,Counter91::Geometry);
        ++c->stat.stream;
        io->SOSetTargets(0,nullptr,nullptr);
    }else if(!c->feedback){
        // Strip restarts can contribute connector primitives on FL10.
        // Measure the original GL point stream, never the raster triangles.
        io->GSSetShader(pass.unexpanded.Get(),nullptr,0);
        issueDraw91(draw,false,Counter91::Geometry);
    }
    io->OMSetRenderTargets(8,targets,ds);io->PSSetShader(ps.Get(),nullptr,0);
    for(auto v:targets)if(v)v->Release();
    if(ds)ds->Release();
    io->GSSetShader(p->gs.Get(),nullptr,0);
    if(c->discard)return;
    if(pass.emit){
        D3D11_PRIMITIVE_TOPOLOGY topology;
        io->IAGetPrimitiveTopology(&topology);
        Buf* old[16]{},*single[16]={c->pointStream88.Get()};
        UINT offsets[16]{},strides[16]{},zeros[16]{},stride[16]={pass.stride};
        io->IAGetVertexBuffers(0,16,old,strides,offsets);
        io->IASetVertexBuffers(0,16,single,stride,zeros);
        io->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);
        io->IASetInputLayout(pass.layout.Get());
        io->VSSetShader(pass.pass.Get(),nullptr,0);
        if(pass.upper)io->GSSetShaderResources(127,1,c->pointView89.GetAddressOf());
        io->DrawAuto();
        if(pass.upper){ID3D11ShaderResourceView* none=nullptr;io->GSSetShaderResources(127,1,&none);}
        io->VSSetShader(c->inputs98.vs.Get(),nullptr,0);
        io->IASetInputLayout(c->inputs98.layout.Get());
        io->IASetPrimitiveTopology(topology);
        io->IASetVertexBuffers(0,16,old,strides,offsets);
        for(auto b:old)if(b)b->Release();
    }else draw();
    if(c->feedback)io->GSSetShader(prior.Get(),nullptr,0);
}
