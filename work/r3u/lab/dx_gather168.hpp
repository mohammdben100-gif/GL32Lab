// A GL stride can exceed the 2048 byte IA limit. Gather whole words from
// those stores on the GPU. Never reinterpret vertex bits as float here.
static bool updateGather168(Buffer& b,Buffer::Gather168& g){
    if(g.begin>=g.end)return true;
    auto io=c->io.Get();
    const U words=g.width/4;
    if(!g.packed){
        g.packed=makeBuffer(g.rows*g.width,D3D11_BIND_STREAM_OUTPUT|D3D11_BIND_VERTEX_BUFFER);
        if(!g.packed)return false;
    }
    if(c->query||c->generated91||c->written91||c->conditional||c->feedback){
        // A helper draw must not participate in user queries or capture.
        for(U i=g.begin;i<g.end;i++){
            U start=g.off+i*g.stride;
            D3D11_BOX range={start,0,0,start+g.width,1,1};
            io->CopySubresourceRegion(g.packed.Get(),0,i*g.width,0,0,b.mem.Get(),0,&range);
            ++c->stat.copies;
        }
    }else{
        if(!g.order){
            vector<U> source;
            try{source.resize(g.rows*words);}catch(const std::bad_alloc&){fail(GL_OUT_OF_MEMORY);return false;}
            for(U i=0;i<g.rows;i++)for(U j=0;j<words;j++)
                source[i*words+j]=(g.off+g.stride*i)/4+j;
            g.order=makeBuffer(g.rows*g.width,D3D11_BIND_INDEX_BUFFER,source.data());
            if(!g.order)return false;
            ++c->stat.uploads;
        }
        if(!indexPass163())return false;
        auto& a=c->indexPass163;
        if(a.cut!=~0u){
            U values[4]={~0u};
            io->UpdateSubresource(a.params.Get(),0,nullptr,values,0,0);++c->stat.uploads;a.cut=~0u;
        }
        // Drop IA references to previous results before rebinding as SO.
        Buf* none[16]{};U zeros[16]{};
        io->IASetVertexBuffers(0,16,none,zeros,zeros);
        io->OMSetRenderTargets(0,nullptr,nullptr);io->PSSetShader(nullptr,nullptr,0);
        io->VSSetShader(a.vs.Get(),nullptr,0);
        io->VSSetConstantBuffers(0,1,a.params.GetAddressOf());
        io->GSSetShader(a.gs.Get(),nullptr,0);
        io->IASetInputLayout(a.layout[2].Get());
        io->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);
        U step=4,at=g.begin*g.width;
        io->IASetVertexBuffers(0,1,b.mem.GetAddressOf(),&step,zeros);
        io->IASetIndexBuffer(g.order.Get(),DXGI_FORMAT_R32_UINT,0);
        io->SOSetTargets(1,g.packed.GetAddressOf(),&at);
        io->DrawIndexed((g.end-g.begin)*words,g.begin*words,0);
        io->SOSetTargets(0,nullptr,nullptr);
        io->IASetVertexBuffers(0,1,none,zeros,zeros);
        io->IASetIndexBuffer(nullptr,DXGI_FORMAT_R32_UINT,0);
        ++c->stat.copies;
    }
    g.begin=g.rows;g.end=0;
    return true;
}
static bool gather168(Program& p){
    U mask=0;
    for(auto& attr:p.attrs){
        U slot=U(attr.slot);
        auto& v=c->vao->a[slot];
        if(!v.enabled||v.stride<=2048||inputBytes98(v.type)<4||(v.off|v.stride)%4)continue;
        auto it=c->buffers.find(v.buffer);
        if(it==c->buffers.end()||it->second.mapped){fail();return false;}
        Buffer& b=it->second;
        U width=v.size*inputBytes98(v.type);
        if(v.off>=b.bytes||width>b.bytes-v.off){fail();return false;}
        if(!bufferRole134(b,v.buffer,D3D11_BIND_VERTEX_BUFFER))return false;
        U from=U(v.off),rows=1+(b.bytes-from-width)/v.stride;
        auto& list=b.gathers168;
        auto entry=std::find_if(list.begin(),list.end(),[&](const auto& g){
            return g.off==from&&g.stride==v.stride&&g.width==width;
        });
        if(entry==list.end()){
            if(list.size()>=16)list.erase(list.begin());
            list.push_back({{}, {},from,v.stride,width,rows,0,rows});
            entry=list.end()-1;
        }
        if(!updateGather168(b,*entry))return false;
        c->gathered168[slot]=entry->packed;mask|=1u<<slot;
    }
    if(c->gatheredMask168!=mask){
        for(U i=0;i<16;i++)if(!(mask&(1u<<i)))c->gathered168[i].Reset();
        c->gatheredMask168=mask;
    }
    return true;
}
