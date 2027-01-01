// GL accepts byte indices and arbitrary restart markers. FL10 only consumes
// R16/R32 and always cuts strips at the maximum value of the IA format.
// Stream one uint per source index, leaving all base-vertex arithmetic to IA.
// 0xffffffff is outside the input domain when widening. Fan and loop assembly uses point lists and preserves all 32 bits.
static bool indexPass163(){
    auto& a=c->indexPass163;
    if(a.gs)return true;
    string log;
    auto vs=compile("cbuffer Params:register(b0){uint cut;};"
        "uint main(uint raw:INDEX):VALUE{return raw==cut?0xffffffffu:raw;}","vs_4_0",log);
    if(!vs){fail();return false;}
    auto gs=compile("struct Index{uint val:VALUE;};"
        "[maxvertexcount(1)] void main(point Index src[1],inout PointStream<Index> dst){dst.Append(src[0]);}",
        "gs_4_0",log);
    if(!gs){fail();return false;}
    Context::IndexPass163 tmp;
    auto dev=c->dev.Get();
    if(!valid(dev->CreateVertexShader(vs->GetBufferPointer(),vs->GetBufferSize(),nullptr,&tmp.vs)))return false;
    for(U i=0;i<3;i++){
        D3D11_INPUT_ELEMENT_DESC elem={"INDEX",0,i==2?DXGI_FORMAT_R32_UINT:i?DXGI_FORMAT_R16_UINT:DXGI_FORMAT_R8_UINT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0};
        if(!valid(dev->CreateInputLayout(&elem,1,vs->GetBufferPointer(),vs->GetBufferSize(),&tmp.layout[i])))return false;
    }
    D3D11_SO_DECLARATION_ENTRY elem={0,"VALUE",0,0,1,0};
    U stride=4;
    if(!valid(dev->CreateGeometryShaderWithStreamOutput(gs->GetBufferPointer(),gs->GetBufferSize(),
        &elem,1,&stride,1,0,nullptr,&tmp.gs)))return false;
    U values[4]={~0u};
    tmp.params=makeBuffer(16,D3D11_BIND_CONSTANT_BUFFER,values);
    if(!tmp.params)return false;
    a=std::move(tmp);
    return true;
}

#include "dx_order164.hpp"
static bool widen163(Buffer& b,U from,U n,U width,U cut,E shape=0){
    auto& dst=b.indices163;
    bool split=shape&&c->restart,rotate=rotate164(shape);
    if(dst.shape==shape&&dst.width==width&&dst.cut==cut&&split==dst.split&&rotate==dst.rotate&&
       (shape?(dst.begin==from&&dst.end==from+n*width):(from>=dst.begin&&from+n*width<=dst.end)))return true;
    // Convert a small store once for all subdraws. Bound amplification on
    // larger stores to the requested window.
    U count=n;
    if(!shape&&b.bytes<=65536){from=0;count=b.bytes/width;}
    U produced=shape?size164(shape,n):count;
    if(produced>maxBytes66/4){fail(GL_OUT_OF_MEMORY);return false;}
    if(dst.capacity<produced){
        auto temp=makeBuffer(produced*4,D3D11_BIND_INDEX_BUFFER|D3D11_BIND_STREAM_OUTPUT);
        if(!temp)return false;
        dst.mem=std::move(temp);dst.capacity=produced;
    }
    dst.end=0;
    auto io=c->io.Get();
    io->IASetIndexBuffer(nullptr,DXGI_FORMAT_R32_UINT,0);
    if(split||c->feedback||c->generated91||c->written91||c->query||c->conditional){
        // Internal SO draws would alter application queries or capture.
        // This path is also cached and reads only the converted window.
        if(!b.staging)b.staging=makeBuffer(b.bytes,0,nullptr,true);
        if(!b.staging)return false;
        vector<U> out;
        try{out.resize(produced);}catch(const std::bad_alloc&){fail(GL_OUT_OF_MEMORY);return false;}
        D3D11_BOX box={from,0,0,from+count*width,1,1};
        io->CopySubresourceRegion(b.staging.Get(),0,0,0,0,b.mem.Get(),0,&box);++c->stat.reads;
        D3D11_MAPPED_SUBRESOURCE m{};
        if(!valid(io->Map(b.staging.Get(),0,D3D11_MAP_READ,0,&m)))return false;
        if(shape){
            auto get=[&](U i){U value=0;memcpy(&value,static_cast<BYTE*>(m.pData)+i*width,width);return value;};
            produced=order164(out,shape,count,get,split,cut,rotate);
        }else for(U i=0;i<count;i++){
            memcpy(&out[i],static_cast<BYTE*>(m.pData)+i*width,width);
            if(out[i]==cut)out[i]=~0u;
        }
        io->Unmap(b.staging.Get(),0);
        D3D11_BOX range={0,0,0,produced*4,1,1};
        if(produced){io->UpdateSubresource(dst.mem.Get(),0,&range,out.data(),0,0);++c->stat.uploads;}
    }else{
        if(!indexPass163())return false;
        auto order=shape?canonical164(shape,n):nullptr;
        if(shape&&!order)return false;
        auto& a=c->indexPass163;
        if(a.cut!=cut){
            U values[4]={cut};
            io->UpdateSubresource(a.params.Get(),0,nullptr,values,0,0);++c->stat.uploads;a.cut=cut;
        }
        c->dirty=true;
        io->OMSetRenderTargets(0,nullptr,nullptr);
        io->PSSetShader(nullptr,nullptr,0);
        io->VSSetShader(a.vs.Get(),nullptr,0);
        io->VSSetConstantBuffers(0,1,a.params.GetAddressOf());
        io->GSSetShader(a.gs.Get(),nullptr,0);
        io->IASetInputLayout(a.layout[width==4?2:width-1].Get());
        io->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);
        io->IASetVertexBuffers(0,1,b.mem.GetAddressOf(),&width,&from);
        U zero=0;
        io->SOSetTargets(1,dst.mem.GetAddressOf(),&zero);
        if(shape){
            io->IASetIndexBuffer(order,DXGI_FORMAT_R32_UINT,0);
            io->DrawIndexed(produced,0,0);
        }else io->Draw(count,0);
        io->SOSetTargets(0,nullptr,nullptr);
        Buf* empty=nullptr;
        io->IASetVertexBuffers(0,1,&empty,&zero,&zero);
        ++c->stat.copies;
    }
    dst.begin=from;dst.end=from+count*width;dst.width=width;dst.cut=cut;
    dst.produced=produced;dst.shape=shape;dst.rotate=rotate;dst.split=split;
    return true;
}
