#pragma once
namespace gpu {
#include "dx_input98.hpp"
static U coverage5(const FB& f){
    if(!f.scaled||!c->multi)return ~0u;
    U mask=c->sampleMask?c->sampleBits:~0u;
    if(c->coverage){
        U n=U(std::round(c->coverageValue*f.scaled)),bits=(1u<<n)-1;
        mask&=c->invertCoverage?~bits:bits;
    }
    return mask;
}
static U sampleState5(const FB& f){
    return f.scaled|(f.scaled&&c->multi?((c->alphaCoverage?16:0)|(c->alphaOne?32:0)):0);
}
static bool uniformView131(Buffer& b,U start,U size,Ptr<Buf>& keep){
    auto key=std::make_pair(start,size);
    if(b.windows.size()>=36&&!b.windows.count(key)){
        b.windows.clear();
        // A peer may still have one of the evicted buffers bound.
        for(auto peer:c->group->members)peer->dirty=true;
    }
    auto& view=b.windows[key];
    if(!view.memory){
        view.memory=makeBuffer(size,D3D11_BIND_CONSTANT_BUFFER,b.constants.empty()?nullptr:b.constants.data()+start);
        if(!view.memory){b.windows.erase(key);return false;}
        if(!b.constants.empty()){++c->stat.uploads;view.stale=false;}
    }
    if(view.stale){
        if(!b.mem){fail();return false;}
        auto src=b.mem.Get();
        if(start||size!=b.bytes||b.tail98){
            // FL10 requires whole updates of constant buffers. Extract the
            // subrange into an unbound GPU buffer of exactly the same width.
            if(c->uniformBytes131!=size){
                auto temp=makeBuffer(size,0);
                if(!temp)return false;
                c->uniformScratch131=std::move(temp);c->uniformBytes131=size;
            }
            D3D11_BOX part={start,0,0,start+size,1,1};
            c->io->CopySubresourceRegion(c->uniformScratch131.Get(),0,0,0,0,src,0,&part);
            src=c->uniformScratch131.Get();++c->stat.copies;
        }
        c->io->CopyResource(view.memory.Get(),src);++c->stat.copies;
        view.stale=false;
    }
    keep=view.memory;
    return true;
}
static bool prepare(U origin){
    auto gl=c->io.Get();auto p=c->p;
    if(!p){
        fail(frameStatus(c->fb[c->draw])!=GL_FRAMEBUFFER_COMPLETE?
             GL_INVALID_FRAMEBUFFER_OPERATION:GL_INVALID_OPERATION);
        return false;
    }
    auto& table=p->values;
    if(!table.words.empty()&&table.dirty){
        if(!table.buffer){
            table.buffer=makeBuffer(U(table.words.size()*4),D3D11_BIND_CONSTANT_BUFFER,table.words.data());
            if(!table.buffer)return false;
        }else gl->UpdateSubresource(table.buffer.Get(),0,nullptr,table.words.data(),0,0);
        ++c->stat.uploads;table.dirty=false;
    }
    if(c->dirty||c->targetDirty){
        U clipBits=0;
        for(U n=0;n<8;n++)if(c->compat.old.enabled.count(GL_CLIP_PLANE0+n))clipBits|=1u<<n;
        if(c->globals.clipMask68[0]!=clipBits){c->globals.clipMask68[0]=clipBits;c->params=true;}
        if(p->gsPoint79){
            F raster79[]={c->programPoint79?0.f:std::clamp(c->pointSize,1.f,64.f),
                          c->w?1.f/c->w:0.f,c->h?(c->origin==GL_UPPER_LEFT?-1.f:1.f)/c->h:0.f};
            auto dst=c->globals.clipMask68+1;
            if(memcmp(dst,raster79,sizeof raster79)){memcpy(dst,raster79,sizeof raster79);c->params=true;}
        }
        auto& f=c->fb[c->draw];
        if(frameStatus(f)!=GL_FRAMEBUFFER_COMPLETE||
          (uint64_t)c->y+c->h>f.height||(uint64_t)c->x+c->w>f.width){fail(GL_INVALID_FRAMEBUFFER_OPERATION);return false;}
        F scale=1.f/F(gridX(f.scaled));
        if(c->globals.screen[0]!=F(f.height)||c->globals.screen[1]!=scale){c->globals.screen[0]=F(f.height);c->globals.screen[1]=scale;c->params=true;}
        View* outputs[8]{};U count=1;
        for(U i=0;i<8;i++)if(p->outputClass[i])if(auto dest=f.output(i)){
            if(dest->cube108&&!c->discard)writeCube108(*dest);
            auto fmt=fbFormat(*dest);
            if(p->outputClass[i]&&componentClass(fmt)!=p->outputClass[i]){fail();return false;}
            outputs[i]=dest->view.Get();count=i+1;
        }
        gl->OMSetRenderTargets(c->discard?0:count,c->discard?nullptr:outputs,c->discard?nullptr:f.depth.Get());
        if(!pipeline(f))return false;
        const U sx=gridX(f.scaled),sy=gridY(f.scaled);
        D3D11_VIEWPORT vp={F(c->x*sx),F((f.height-c->y-c->h)*sy),F(c->w*sx),F(c->h*sy),std::min(c->nearZ,c->farZ),std::max(c->nearZ,c->farZ)};
        // The Intel rasterizer restricts SV_Depth to the D3D viewport.
        // Without depth clamping GL fragment depth is independent of the
        // window mapping. Keep normal homogeneous clipping in the RS.
        if(p->writesDepth104){vp.MinDepth=0.f;vp.MaxDepth=1.f;}
        gl->RSSetViewports(1,&vp);
        if(ssaa){
            U mask=coverage5(f),state=sampleState5(f);
            if(c->globals.mask[1]!=mask||c->globals.mask[2]!=state){
                c->globals.mask[1]=mask;c->globals.mask[2]=state;c->params=true;
            }
        }
        // A framebuffer switch or resolve preserves vertex streams and b0/b1.
        // Re-check texture feedback when either shader samples a resource.
        if(!c->dirty&&!p->images&&!p->usesBuffer&&!c->logic&&!c->feedback){
            gl->IASetInputLayout(c->inputs98.layout.Get());
        }else{
        if(!bindInputs98(*p))return false;
        Buf* buffers[3][13];U nBuffers[3]={1,1,1};
        Ptr<Buf> retained[36];U held=0;
        for(auto& stage:buffers)stage[0]=c->cbuf.Get();
        for(auto& block:p->blocks){
            Indexed& bind=c->ubo[block.binding];
            if(!bind.id||!c->buffers.count(bind.id)||c->buffers[bind.id].bytes<U(block.size140)){fail();return false;}
            auto& resource=c->buffers[bind.id];auto handle=resource.mem.Get();
            if(resource.mapped||bind.start>resource.bytes-U(block.size140)||
               (bind.range&&bind.len<U(block.size140))){fail();return false;}
            if(bind.start||!handle||resource.constants.empty()){
                if(held>=36){fail();return false;}
                if(!uniformView131(resource,bind.start,U(block.size140),retained[held]))return false;
                handle=retained[held++].Get();
            }
            for(U s=0;s<3;s++)if(block.stages[s]){
                if(nBuffers[s]>=13){fail();return false;}
                buffers[s][nBuffers[s]++]=handle;
            }
        }
        Buf* defaults=table.buffer.Get();
        gl->VSSetConstantBuffers(13,1,&defaults);gl->PSSetConstantBuffers(13,1,&defaults);gl->GSSetConstantBuffers(13,1,&defaults);
        gl->VSSetConstantBuffers(0,nBuffers[0],buffers[0]);
        gl->PSSetConstantBuffers(0,nBuffers[1],buffers[1]);
        const int gsBuffers=p->wideVertex?0:2;
        gl->GSSetConstantBuffers(0,nBuffers[gsBuffers],buffers[gsBuffers]);
        if(!sampleTextures(*p))return false;
        }
        auto pixel=p->simplePS&&c->globals.mask[1]==~0u&&!(c->globals.mask[2]&48u)?p->simplePS.Get():p->ps.Get();
        gl->VSSetShader(c->inputs98.vs.Get(),nullptr,0);gl->PSSetShader(c->discard?nullptr:pixel,nullptr,0);
        auto gs=c->feedback?p->captureStages[c->captureSlot68].stream.Get():p->flat?(c->provoking==GL_FIRST_VERTEX_CONVENTION?p->first:p->last).Get():p->gs.Get();
        if(p->flat&&!c->feedback&&c->flatMode109!=GL_TRIANGLES){
            gs=nullptr;
            if(c->flatMode109==GL_LINES&&c->lineWidth==1&&c->provoking==GL_LAST_VERTEX_CONVENTION){
                if(!lineShader109(*p))return false;
                gs=p->lastLine109.Get();
            }
        }
        gl->GSSetShader(gs,nullptr,0);
        c->stat.binds++;c->dirty=c->targetDirty=false;
    }
    if((p->vertexId163||c->inputs98.pull165)&&c->globals.draw163[0]!=origin){
        c->globals.draw163[0]=origin;c->params=true;
    }
    if(c->params){
        gl->UpdateSubresource(c->cbuf.Get(),0,nullptr,&c->globals,0,0);
        ++c->stat.uploads;c->params=false;
    }
    return true;
}
#include "dx_point_draw88.hpp"
#include "dx_indices163.hpp"
#include "dx_gather168.hpp"
static void submit(E mode,I first,I n,E type,const void* offset,I base,I instances,bool indexed){
    if(c->testProfile==1&&!c->array){fail();return;}
    if(n<0||first<0||instances<0){fail(GL_INVALID_VALUE);return;}
    U bytes=type==GL_UNSIGNED_SHORT?2:type==GL_UNSIGNED_INT?4:type==GL_UNSIGNED_BYTE?1:0;
    if(indexed&&!bytes){fail(GL_INVALID_ENUM);return;}
    E shape=0;
    if(mode==GL_TRIANGLE_FAN||mode==GL_LINE_LOOP){
        shape=mode;mode=shape==GL_TRIANGLE_FAN?GL_TRIANGLES:GL_LINES;
    }
    D3D11_PRIMITIVE_TOPOLOGY topology;
    switch(mode){
    case GL_POINTS:topology=D3D11_PRIMITIVE_TOPOLOGY_POINTLIST;break;
    case GL_LINES:topology=D3D11_PRIMITIVE_TOPOLOGY_LINELIST;break;
    case GL_LINE_STRIP:topology=D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP;break;
    case GL_TRIANGLES:topology=D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;break;
    case GL_TRIANGLE_STRIP:topology=D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;break;
    case GL_LINES_ADJACENCY:topology=D3D11_PRIMITIVE_TOPOLOGY_LINELIST_ADJ;break;
    case GL_LINE_STRIP_ADJACENCY:topology=D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP_ADJ;break;
    case GL_TRIANGLES_ADJACENCY:topology=D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST_ADJ;break;
    case GL_TRIANGLE_STRIP_ADJACENCY:topology=D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP_ADJ;break;
    default:fail(GL_INVALID_ENUM);return;}
    if(!n||!instances||(shape&&n<(shape==GL_TRIANGLE_FAN?3:2)))return;
    if(c->feedback&&c->p){
        E primitive=c->p->maxEmit?c->p->emitted:mode;
        if(primitive==GL_LINE_STRIP)primitive=GL_LINES;
        if(primitive==GL_TRIANGLE_STRIP)primitive=GL_TRIANGLES;
        if(primitive!=c->feedbackMode68){fail();return;}
    }
    if(c->p&&c->p->gs&&!(c->feedback&&!c->p->maxEmit)){
        E input=mode==GL_TRIANGLE_STRIP?GL_TRIANGLES:mode==GL_LINE_STRIP?GL_LINES:mode;
        if(mode==GL_LINE_STRIP_ADJACENCY)input=GL_LINES_ADJACENCY;
        if(mode==GL_TRIANGLE_STRIP_ADJACENCY)input=GL_TRIANGLES_ADJACENCY;
        if(input!=c->p->primitive){fail();return;}
    }
    if(c->p&&c->p->flat){
        E shape=mode==GL_POINTS?GL_POINTS:mode==GL_LINES||mode==GL_LINE_STRIP?GL_LINES:GL_TRIANGLES;
        if(c->flatMode109!=shape){c->flatMode109=shape;c->dirty=true;}
    }
    bool tris=c->p&&c->p->maxEmit?c->p->emitted==GL_TRIANGLE_STRIP:
        (mode==GL_TRIANGLES||mode==GL_TRIANGLE_STRIP||mode==GL_TRIANGLES_ADJACENCY||mode==GL_TRIANGLE_STRIP_ADJACENCY);
    bool culled=tris&&c->cull&&c->cullFace==GL_FRONT_AND_BACK;
    bool strip=mode==GL_TRIANGLE_STRIP||mode==GL_LINE_STRIP||mode==GL_LINE_STRIP_ADJACENCY||mode==GL_TRIANGLE_STRIP_ADJACENCY;
    bool widen=shape||bytes==1||(bytes==2&&strip&&(!c->restart||c->restartAt!=65535u));
    Buf* assembled=nullptr;
    if(shape&&!indexed){
        assembled=canonical164(shape,U(n));if(!assembled)return;
        n=I(size164(shape,U(n)));base=first;
    }
    if(indexed){
        if(!c->vao->element||!c->buffers.count(c->vao->element)){fail();return;}
        auto& b=c->buffers[c->vao->element];
        if(b.mapped||uintptr_t(offset)%bytes||uintptr_t(offset)>b.bytes||
            uint64_t(n)*bytes>b.bytes-uintptr_t(offset)){fail();return;}
        if(!bufferRole134(b,c->vao->element,widen?D3D11_BIND_VERTEX_BUFFER:D3D11_BIND_INDEX_BUFFER))return;
        if(widen&&!widen163(b,U(uintptr_t(offset)),U(n),bytes,(strip||shape)&&c->restart?c->restartAt:~0u,shape))return;
        if(shape){assembled=b.indices163.mem.Get();n=I(b.indices163.produced);if(!n)return;}
    }
    // SV_VertexID on this backend is the raw index or zero-based ordinal.
    // Arithmetic is unsigned so a negative base and GL wrap work identically.
    U origin=indexed?U(base):U(first);
    if(c->dirty&&c->p&&!gather168(*c->p))return;
    if(c->polygons176!=tris){
        c->polygons176=tris;
        if(c->cull||c->stencil||c->offset||c->poly!=GL_FILL)c->dirty=true;
    }
    if(!prepare(origin)||(culled&&!c->feedback&&!c->generated91))return;
    auto io=c->io.Get();
    if(c->logic&&!c->p->locations.empty()&&!logicSnapshot(mode,n,instances))return;
    if(mode==GL_POINTS&&!c->p->maxEmit&&(c->p->pointCoord||c->pointSize!=1||(c->p->pointSize79&&c->programPoint79))&&!expandPrimitive(true))return;
    if(!c->p->maxEmit&&(mode==GL_LINES||mode==GL_LINE_STRIP)&&c->lineWidth!=1&&!expandPrimitive(false))return;
    if(c->p->pointCoord&&(c->p->maxEmit?c->p->emitted:mode)!=GL_POINTS){fail();return;}
    io->IASetPrimitiveTopology(topology);
    auto captureRaw=[&](U count,auto draw){
        uint64_t batch=(mode==GL_POINTS?uint64_t(count):mode==GL_LINES?uint64_t(count/2)*2:
            mode==GL_LINE_STRIP?(count>1?uint64_t(count-1)*2:0):
            mode==GL_TRIANGLE_STRIP?(count>2?uint64_t(count-2)*3:0):uint64_t(count/3)*3)*instances;
        if(c->feedback&&c->streamStride66){
            auto& b=c->so[0];uint64_t cap=b.range?b.len:c->buffers.at(b.id).bytes;
            if(c->streamUsed66>cap||batch>(cap-c->streamUsed66)/c->streamStride66){fail();return;}
            auto output=c->buffers.at(b.id).mem.Get();
            U pos=b.start+U(c->streamUsed66);io->SOSetTargets(1,&output,&pos);
            c->streamUsed66+=batch*c->streamStride66;
        }
        auto primary=[&]{
            bool replay=c->p->gsPoint79&&!c->discard;
            if(replay&&c->feedback){draw();return;} // counted inside rasterPoints88
            Counter91 counter=!c->p->maxEmit?Counter91::Input:Counter91::Geometry;
            issueDraw91(draw,c->feedback,counter);
        };
        if(!c->feedback||!c->p->captureStages[c->captureSlot68].splitStream[0]){primary();return;}
        // Replay only the vertex/geometry part for secondary destinations.
        // No depth or color side effects, no GPU readback, no CPU decoding.
        if(!c->p->maxEmit)for(U i=0;i<c->activeSlots;i++){
            auto& s=c->so[i];uint64_t cap=s.range?s.len:c->buffers.at(s.id).bytes;
            if(c->streamVertices66+batch>cap/(4*c->p->linkedCapture[i].width)){fail();return;}
        }
        auto slot=[&](U i){
            auto target=c->streamRange[i]?c->streamRange[i].Get():c->buffers.at(c->so[i].id).mem.Get();
            U offset=c->streamStarted?~0u:c->streamStarts[i];
            if(!c->p->maxEmit)offset=c->streamStarts[i]+U(c->streamVertices66)*4*c->p->linkedCapture[i].width;
            else if(c->p->gsPoint79)offset=c->streamStarts[i]+U(c->pointOffset89)*4*c->p->linkedCapture[i].width;
            io->SOSetTargets(1,&target,&offset);
            io->GSSetShader(c->p->captureStages[c->captureSlot68].splitStream[i].Get(),nullptr,0);
        };
        ID3D11RenderTargetView* rt[8]{};ID3D11DepthStencilView* ds=nullptr;ID3D11PixelShader* ps=nullptr;
        io->OMGetRenderTargets(8,rt,&ds);io->PSGetShader(&ps,nullptr,nullptr);
        io->OMSetRenderTargets(0,nullptr,nullptr);io->PSSetShader(nullptr,nullptr,0);
        for(U i=1;i<c->activeSlots;++i){slot(i);draw();++c->stat.stream;}
        io->OMSetRenderTargets(8,rt,ds);io->PSSetShader(ps,nullptr,0);
        for(auto v:rt)if(v)v->Release();
        if(ds)ds->Release();
        if(ps)ps->Release();
        slot(0);primary();c->streamStarted=true;c->streamVertices66+=batch;
    };
    auto captureDraw=[&](U count,auto draw){
        depthWrite75(c->fb[c->draw]);
        if(c->feedback&&c->pendingPoint89&&!resumePoint89())return;
        if(culled){
            // Culling is after primitive generation and feedback.
            // Keep both counters live without writing color or depth.
            View* views[8]{};ID3D11DepthStencilView* depth=nullptr;
            Ptr<ID3D11PixelShader> ps;
            io->OMGetRenderTargets(8,views,&depth);io->PSGetShader(&ps,nullptr,nullptr);
            io->OMSetRenderTargets(0,nullptr,nullptr);io->PSSetShader(nullptr,nullptr,0);
            captureRaw(count,draw);
            io->OMSetRenderTargets(8,views,depth);io->PSSetShader(ps.Get(),nullptr,0);
            for(auto v:views)if(v)v->Release();
            if(depth)depth->Release();
            return;
        }
        if(c->p->gsPoint79&&((!c->discard&&(c->p->points88.emit||c->feedback))||
             (!c->feedback&&c->generated91)))
            rasterPoints88(mode,count,U(instances),draw,captureRaw);
        else if(!c->p->points88.emit||!c->discard||c->feedback)captureRaw(count,draw);
    };
    if(assembled){
        io->IASetIndexBuffer(assembled,DXGI_FORMAT_R32_UINT,0);
        captureDraw(U(n),[&]{if(instances==1)io->DrawIndexed(n,0,base);else io->DrawIndexedInstanced(n,instances,0,base,0);});
    }else if(indexed){
        auto& b=c->buffers[c->vao->element];
        if(widen)io->IASetIndexBuffer(b.indices163.mem.Get(),DXGI_FORMAT_R32_UINT,
            4*((U(uintptr_t(offset))-b.indices163.begin)/bytes));
        else io->IASetIndexBuffer(b.mem.Get(),bytes==2?DXGI_FORMAT_R16_UINT:DXGI_FORMAT_R32_UINT,(U)uintptr_t(offset));
        auto emit=[&](U index,U count){
            if(!count)return;
            captureDraw(count,[&]{if(instances==1)io->DrawIndexed(count,index,base);else io->DrawIndexedInstanced(count,instances,index,base,0);});
        };
        if((strip&&!widen&&(!c->restart||c->restartAt!=(bytes==2?0xffffu:~0u)))||(!strip&&c->restart)){
            const auto from=uintptr_t(offset);
            if(!b.staging)b.staging=makeBuffer(b.bytes,0,nullptr,true);
            if(!b.staging)return;
            D3D11_BOX part={U(from),0,0,U(from+n*bytes),1,1};
            io->CopySubresourceRegion(b.staging.Get(),0,0,0,0,b.mem.Get(),0,&part);++c->stat.reads;
            D3D11_MAPPED_SUBRESOURCE map{};
            if(!valid(io->Map(b.staging.Get(),0,D3D11_MAP_READ,0,&map)))return;
            vector<U> breaks;bool conflict=false;
            for(I j=0;j<n;j++){
                U index=0;memcpy(&index,(BYTE*)map.pData+size_t(j)*bytes,bytes);
                if(c->restart&&index==c->restartAt)breaks.push_back(j);
                else if(strip&&index==(bytes==2?0xffffu:~0u))conflict=true;
            }
            io->Unmap(b.staging.Get(),0);
            if(conflict){fail();return;}
            U start=0;for(auto cut:breaks){emit(start,cut-start);start=cut+1;}emit(start,n-start);
        }else emit(0,n);
    }else captureDraw(U(n),[&]{if(instances==1)io->Draw(n,first);else io->DrawInstanced(n,instances,first,0);});
    c->stat.draws++;if(c->p->gs||c->p->flat)c->stat.geometry++;if(c->feedback)c->stat.stream++;
}
static void clientDraw4(E,I,I);
static void APIENTRY dDrawArrays(E m,I f,I n){
    if(!c->p&&c->compat.client.a[0].enabled){clientDraw4(m,f,n);return;}
    submit(m,f,n,0,nullptr,0,1,false);
}
static void APIENTRY dDrawArraysInstanced(E m,I f,I n,I k){submit(m,f,n,0,nullptr,0,k,false);}
static void APIENTRY dDrawElements(E m,I n,E t,const void* p){submit(m,0,n,t,p,0,1,true);}
static void APIENTRY dDrawRangeElements(E m,U start,U end,I n,E t,const void* p){
    if(end<start){fail(GL_INVALID_VALUE);return;}submit(m,0,n,t,p,0,1,true);
}
static void APIENTRY dMultiDrawArrays(E m,const I* first,const I* n,I count){
    if(seq(count))for(int i=0;i<count;i++)submit(m,first[i],n[i],0,nullptr,0,1,false);
}
static void APIENTRY dMultiDrawElements(E m,const I* n,E t,const void*const* p,I count){
    if(seq(count))for(int i=0;i<count;i++)submit(m,0,n[i],t,p[i],0,1,true);
}
static void APIENTRY dDrawElementsInstanced(E m,I n,E t,const void* p,I k){submit(m,0,n,t,p,0,k,true);}
static void APIENTRY dDrawElementsBaseVertex(E m,I n,E t,const void* p,I b){submit(m,0,n,t,p,b,1,true);}
static void APIENTRY dDrawRangeElementsBaseVertex(E m,U first,U end,I n,E t,const void* p,I b){
    if(end<first){fail(GL_INVALID_VALUE);return;}submit(m,0,n,t,p,b,1,true);
}
static void APIENTRY dDrawElementsInstancedBaseVertex(E m,I n,E t,const void* p,I k,I b){submit(m,0,n,t,p,b,k,true);}
static void APIENTRY dMultiDrawElementsBaseVertex(E m,const I* n,E t,const void*const* p,I count,const I* bases){
    if(seq(count))for(I i=0;i<count;i++)submit(m,0,n[i],t,p[i],bases[i],1,true);
}
}
