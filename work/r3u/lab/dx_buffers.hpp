#pragma once
namespace gpu {
static bool seq(I count){if(count<0){fail(GL_INVALID_VALUE);return false;}return true;}
static void APIENTRY dGenBuffers(I n,U* ids){
    if(!seq(n))return;while(n--){*ids=c->id++;c->buffers[*ids++];}
}
static bool bufferTarget(E t){
    switch(t){case GL_ARRAY_BUFFER:case GL_ELEMENT_ARRAY_BUFFER:case GL_UNIFORM_BUFFER:case GL_TRANSFORM_FEEDBACK_BUFFER:case GL_COPY_READ_BUFFER:case GL_COPY_WRITE_BUFFER:case GL_PIXEL_PACK_BUFFER:case GL_PIXEL_UNPACK_BUFFER:case GL_TEXTURE_BUFFER:return true;}
    fail(GL_INVALID_ENUM);return false;
}
static U& bound(E t){return t==GL_ELEMENT_ARRAY_BUFFER?c->vao->element:c->binding[t];}
static Buffer* buffer(E t){
    if(!bufferTarget(t))return nullptr;
    auto id=bound(t);if(!id||!c->buffers.count(id)){fail();return nullptr;}
    return &c->buffers.at(id);
}
static void APIENTRY dBindBuffer(E t,U id){
    if(c->testProfile==1&&!c->array&&t==GL_ELEMENT_ARRAY_BUFFER){fail();return;}
    if(!bufferTarget(t))return;
    if(id&&(!c->buffers.count(id)||c->group->deletedBuffers.count(id))){fail();return;}
    if(id)c->buffers[id].alive=true;bound(t)=id;if(t==GL_ELEMENT_ARRAY_BUFFER)c->dirty=true;
    if(!c->group->deletedBuffers.empty())c->group->collect();
}
static void APIENTRY dDeleteBuffers(I n,const U* ids){
    if(!seq(n))return;
    while(n--){
        U b=*ids++;if(!b||!c->buffers.count(b)||!c->group->deletedBuffers.insert(b).second)continue;
        for(auto& [t,id]:c->binding)if(id==b)id=0;
        auto& a=*c->vao;if(a.element==b)a.element=0;for(auto& v:a.a)if(v.buffer==b)v=Vtx{};
        for(auto& u:c->ubo)if(u.id==b)u={};
        for(auto& slot:c->so)if(slot.id==b)slot={};
        c->group->collect();
        c->dirty=true;
    }
}
static U texelCount146(U bytes,U stride){
    return stride?std::min<U>(bytes/stride,maxBytes66/4):0;
}
static void APIENTRY dBufferData(E t,GLsizeiptr n,const void* data,E usage){
    auto b=buffer(t);if(!b)return;
    switch(usage){
    case GL_STREAM_DRAW:case GL_STREAM_READ:case GL_STREAM_COPY:
    case GL_STATIC_DRAW:case GL_STATIC_READ:case GL_STATIC_COPY:
    case GL_DYNAMIC_DRAW:case GL_DYNAMIC_READ:case GL_DYNAMIC_COPY:break;
    default:fail(GL_INVALID_ENUM);return;
    }
    if(n<0||n>maxBytes66){fail(GL_INVALID_VALUE);return;}
    if(c->feedback){fail();return;}
    UINT flags=t==GL_UNIFORM_BUFFER?D3D11_BIND_CONSTANT_BUFFER:t==GL_TRANSFORM_FEEDBACK_BUFFER?D3D11_BIND_STREAM_OUTPUT:
        t==GL_TEXTURE_BUFFER?D3D11_BIND_SHADER_RESOURCE:(D3D11_BIND_VERTEX_BUFFER|D3D11_BIND_INDEX_BUFFER);
    // A GL data store can hold many independent 64 KiB blocks. Bind an
    // aligned D3D block directly only when it represents the entire store.
    // An SRV refers to a particular D3D storage allocation. Rebuild every
    // attached view before committing a new store, including a resized one.
    struct Replacement {Image* image;Ptr<ID3D11ShaderResourceView> view;};
    vector<Replacement> updates;
    if(b->flags&D3D11_BIND_SHADER_RESOURCE){
        U name=bound(t);
        for(auto& pair:c->textures)if(pair.second.target==GL_TEXTURE_BUFFER&&pair.second.buf==name)
            updates.push_back({&pair.second,{}});
        if(!updates.empty())flags=(flags&~D3D11_BIND_CONSTANT_BUFFER)|D3D11_BIND_SHADER_RESOURCE;
    }
    vector<BYTE> shadow;
    // Client upload stores remain directly readable until a GPU-only role
    // needs them. Avoid an upload + staging read before every texture update.
    const bool unpack=t==GL_PIXEL_UNPACK_BUFFER&&updates.empty();
    if(unpack)flags=0;
    if(((flags&D3D11_BIND_CONSTANT_BUFFER)||unpack)&&n){
        try{shadow.resize(n);}catch(const std::bad_alloc&){fail(GL_OUT_OF_MEMORY);return;}
        if(data)memcpy(shadow.data(),data,n);
    }
    bool virtualStore=unpack||((flags&D3D11_BIND_CONSTANT_BUFFER)&&(n%16||n>65536));
    Ptr<Buf> m;if(n&&!virtualStore){m=makeBuffer(n,flags,data);if(!m)return;}
    for(auto& change:updates){
        U count=texelCount146(U(n),change.image->texel146);
        if(!count)continue;
        D3D11_SHADER_RESOURCE_VIEW_DESC info{};
        info.Format=change.image->fmt;info.ViewDimension=D3D11_SRV_DIMENSION_BUFFER;
        info.Buffer.NumElements=count;
        if(!valid(c->dev->CreateShaderResourceView(m.Get(),&info,&change.view)))return;
    }
    for(auto& change:updates){change.image->srv=std::move(change.view);change.image->w=texelCount146(U(n),change.image->texel146);}
    // Reinitialization implicitly unmaps only after the replacement is ready.
    // Discard writes to the retired store, without copying them to the GPU.
    if(b->mapped&&b->constants.empty())c->io->Unmap(b->staging.Get(),0);
    *b=Buffer{};b->alive=true;b->bytes=n;b->flags=flags;b->usage=usage;b->mem=m;c->dirty=true;
    b->constants=std::move(shadow);
    for(auto peer:c->group->members)peer->dirty=true;
    if(data&&m)++c->stat.uploads;
}
// A GL name owns a single store across targets. Add a D3D binding role
// on first use and rebuild any live views before publishing the new store.
// D3D constant storage cannot combine bind flags; the shader will use
// uniformView131 after promotion. The logical size never includes IA padding.
static bool bufferRole134(Buffer& b,U id,U role,U extra=0){
    if((b.flags&role)==role&&extra<=b.tail98&&b.mem)return true;
    if(!b.bytes||b.mapped){fail();return false;}
    auto flags=(b.flags&~D3D11_BIND_CONSTANT_BUFFER)|role;
    extra=std::max(extra,b.tail98);
    if(flags&D3D11_BIND_STREAM_OUTPUT)extra+=(-(b.bytes+extra))&3u;
    auto mem=makeBuffer(b.bytes+extra,flags);
    if(!mem)return false;
    struct Update {Image* image;Ptr<ID3D11ShaderResourceView> view;};
    vector<Update> views;
    if(b.flags&D3D11_BIND_SHADER_RESOURCE)for(auto& item:c->textures){
        auto& im=item.second;
        if(im.target!=GL_TEXTURE_BUFFER||im.buf!=id||!im.srv)continue;
        D3D11_SHADER_RESOURCE_VIEW_DESC desc{};im.srv->GetDesc(&desc);
        views.push_back({&im,{}});
        if(!valid(c->dev->CreateShaderResourceView(mem.Get(),&desc,&views.back().view)))return false;
    }
    if(b.mem){
        if(extra==b.tail98)c->io->CopyResource(mem.Get(),b.mem.Get());
        else{
            D3D11_BOX logical={0,0,0,b.bytes,1,1};
            c->io->CopySubresourceRegion(mem.Get(),0,0,0,0,b.mem.Get(),0,&logical);
        }
        ++c->stat.copies;
    }else{
        if(b.constants.size()!=b.bytes){fail();return false;}
        D3D11_BOX logical={0,0,0,b.bytes,1,1};
        c->io->UpdateSubresource(mem.Get(),0,extra?&logical:nullptr,b.constants.data(),0,0);
        ++c->stat.uploads;
    }
    if(!b.constants.empty()){
        b.windows.clear();
        vector<BYTE>().swap(b.constants);vector<BYTE>().swap(b.constantMap);
    }
    b.attributes165.clear();b.mem=std::move(mem);b.tail98=extra;b.flags=flags;
    for(auto& u:views)u.image->srv=std::move(u.view);
    for(auto peer:c->group->members)peer->dirty=true;
    return true;
}
static bool within(Buffer& b,GLintptr off,GLsizeiptr n){
    if(off<0||n<0||(uint64_t)off>b.bytes||(uint64_t)n>b.bytes-(uint64_t)off){fail(GL_INVALID_VALUE);return false;}
    return true;
}
static void storeConstants69(Buffer* b,U off,U n,const void* p){
        memcpy(b->constants.data()+off,p,n);
        if(b->mem){c->io->UpdateSubresource(b->mem.Get(),0,nullptr,b->constants.data(),0,0);++c->stat.uploads;}
        for(auto& window:b->windows){
           auto start=window.first.first;
           if(U(off+n)>start&&U(off)<start+window.first.second){
              if(window.second.memory){
                  c->io->UpdateSubresource(window.second.memory.Get(),0,nullptr,b->constants.data()+start,0,0);++c->stat.uploads;
              }
           }
        }
}
// GPU-backed non-constant stores may also supply std140 ranges. Mark only
// intersecting mirrors; the next draw coalesces writes before the GPU copy.
static void changedRange131(Buffer& b,U off,U n){
    for(auto& g:b.gathers168){
        if(off+n<=g.off||off>=g.off+(g.rows-1)*g.stride+g.width)continue;
        U first=off<=g.off?0:(off-g.off)/g.stride;
        if(off>=g.off+first*g.stride+g.width)++first;
        U end=std::min(g.rows,(off+n-g.off-1)/g.stride+1);
        if(first>=end)continue;
        g.begin=std::min(g.begin,first);g.end=std::max(g.end,end);
        for(auto peer:c->group->members)peer->dirty=true;
    }
    auto& ix=b.indices163;
    if(off<ix.end&&off+n>ix.begin)ix.end=0;
    if(b.windows.empty())return;
    bool hit=false;
    for(auto& [range,view]:b.windows)
        if(off+n>range.first&&off<range.first+range.second)hit=view.stale=true;
    if(hit)for(auto peer:c->group->members)peer->dirty=true;
}
static void APIENTRY dBufferSubData(E t,GLintptr off,GLsizeiptr n,const void* p){
    auto b=buffer(t);if(!b||!within(*b,off,n)||!n)return;
    if(!p||b->mapped){fail();return;}
    if(!b->constants.empty()){storeConstants69(b,U(off),U(n),p);return;}
    D3D11_BOX range={(U)off,0,0,(U)(off+n),1,1};
    c->io->UpdateSubresource(b->mem.Get(),0,(!b->tail98&&off==0&&U(n)==b->bytes)?nullptr:&range,p,0,0);++c->stat.uploads;
    changedRange131(*b,U(off),U(n));
}
static void APIENTRY dCopyBufferSubData(E read,E write,GLintptr a,GLintptr b,GLsizeiptr n){
    auto src=buffer(read);auto dst=buffer(write);if(!src||!dst||!within(*src,a,n)||!within(*dst,b,n)||!n)return;
    if(src->mapped||dst->mapped){fail();return;}
    if(src==dst&&a<b+n&&b<a+n){fail(GL_INVALID_VALUE);return;}
    if(!src->constants.empty()){
        dBufferSubData(write,b,n,src->constants.data()+a);return;
    }
    D3D11_BOX region={(U)a,0,0,(U)(a+n),1,1};
    if(dst->flags&D3D11_BIND_INDEX_BUFFER)c->io->IASetIndexBuffer(nullptr,DXGI_FORMAT_R32_UINT,0);
    if(!dst->constants.empty()||src==dst){
        auto scratch=makeBuffer(U(n),0,nullptr,true);if(!scratch)return;
        c->io->CopySubresourceRegion(scratch.Get(),0,0,0,0,src->mem.Get(),0,&region);++c->stat.copies;
        if(src==dst){
            c->io->CopySubresourceRegion(dst->mem.Get(),0,U(b),0,0,scratch.Get(),0,nullptr);++c->stat.copies;
            changedRange131(*dst,U(b),U(n));
        }else{
            D3D11_MAPPED_SUBRESOURCE data{};
            if(!valid(c->io->Map(scratch.Get(),0,D3D11_MAP_READ,0,&data)))return;
            ++c->stat.reads;
            storeConstants69(dst,U(b),U(n),data.pData);c->io->Unmap(scratch.Get(),0);
        }
        return;
    }
    c->io->CopySubresourceRegion(dst->mem.Get(),0,b,0,0,src->mem.Get(),0,&region);++c->stat.copies;
    changedRange131(*dst,U(b),U(n));
}
static void* APIENTRY dMapBufferRange(E t,GLintptr off,GLsizeiptr n,GLbitfield access){
    auto b=buffer(t);if(!b||!within(*b,off,n))return nullptr;
    bool r=access&GL_MAP_READ_BIT,w=access&GL_MAP_WRITE_BIT;
    if(access&~(GL_MAP_READ_BIT|GL_MAP_WRITE_BIT|GL_MAP_INVALIDATE_BUFFER_BIT|GL_MAP_INVALIDATE_RANGE_BIT|GL_MAP_FLUSH_EXPLICIT_BIT|GL_MAP_UNSYNCHRONIZED_BIT)){
        fail(GL_INVALID_VALUE);return nullptr;
    }
    if(!n||b->mapped||(!r&&!w)||(!w&&(access&GL_MAP_FLUSH_EXPLICIT_BIT))||
        (r&&(access&(GL_MAP_INVALIDATE_BUFFER_BIT|GL_MAP_INVALIDATE_RANGE_BIT|GL_MAP_UNSYNCHRONIZED_BIT)))||c->feedback){fail();return nullptr;}
    if(!b->constants.empty()){
        try{b->constantMap.resize(n);}catch(const std::bad_alloc&){fail(GL_OUT_OF_MEMORY);return nullptr;}
        if(!(access&(GL_MAP_INVALIDATE_BUFFER_BIT|GL_MAP_INVALIDATE_RANGE_BIT)))memcpy(b->constantMap.data(),b->constants.data()+off,n);
        b->mapped=b->constantMap.data();b->offset=U(off);b->len=U(n);b->access=access;
        for(auto peer:c->group->members)peer->dirty=true;
        return b->mapped;
    }
    if(!b->staging)b->staging=makeBuffer(b->bytes,0,nullptr,true);
    if(!b->staging)return nullptr;
    if(r||!(access&(GL_MAP_INVALIDATE_BUFFER_BIT|GL_MAP_INVALIDATE_RANGE_BIT))){
        D3D11_BOX logical={0,0,0,b->bytes,1,1};
        if(b->tail98)c->io->CopySubresourceRegion(b->staging.Get(),0,0,0,0,b->mem.Get(),0,&logical);
        else c->io->CopyResource(b->staging.Get(),b->mem.Get());
        ++c->stat.reads;
    }
    D3D11_MAPPED_SUBRESOURCE m={};
    if(!valid(c->io->Map(b->staging.Get(),0,r?(w?D3D11_MAP_READ_WRITE:D3D11_MAP_READ):D3D11_MAP_WRITE,0,&m)))return nullptr;
    for(auto peer:c->group->members)peer->dirty=true;
    b->mapped=m.pData;b->offset=off;b->len=n;b->access=access;
    return (char*)m.pData+off;
}
static void APIENTRY dFlushMappedBufferRange(E t,GLintptr off,GLsizeiptr n){
    auto b=buffer(t);if(!b)return;
    if(!b->mapped||!(b->access&GL_MAP_FLUSH_EXPLICIT_BIT)){fail();return;}
    if(off<0||n<0||uint64_t(off)+uint64_t(n)>b->len){fail(GL_INVALID_VALUE);return;}
    if(!n)return;
    if(!b->constants.empty()){storeConstants69(b,b->offset+U(off),U(n),b->constantMap.data()+off);return;}
    U a=b->offset+off;D3D11_BOX region={a,0,0,a+(U)n,1,1};
    c->io->UpdateSubresource(b->mem.Get(),0,&region,(char*)b->mapped+a,0,0);++c->stat.uploads;
    changedRange131(*b,a,U(n));
}
static B APIENTRY dUnmapBuffer(E t){
    auto b=buffer(t);if(!b)return GL_FALSE;
    if(!b->mapped){fail();return GL_FALSE;}
    if(!b->constants.empty()){
        if((b->access&GL_MAP_WRITE_BIT)&&!(b->access&GL_MAP_FLUSH_EXPLICIT_BIT))
            storeConstants69(b,b->offset,b->len,b->constantMap.data());
        b->mapped=nullptr;b->offset=b->len=b->access=0;
        if(b->constantMap.capacity()>65536)vector<BYTE>().swap(b->constantMap);
        for(auto peer:c->group->members)peer->dirty=true;
        return GL_TRUE;
    }
    c->io->Unmap(b->staging.Get(),0);
    if((b->access&GL_MAP_WRITE_BIT)&&!(b->access&GL_MAP_FLUSH_EXPLICIT_BIT)){
        D3D11_BOX box={b->offset,0,0,b->offset+b->len,1,1};
        if(b->flags&D3D11_BIND_INDEX_BUFFER)c->io->IASetIndexBuffer(nullptr,DXGI_FORMAT_R32_UINT,0);
        c->io->CopySubresourceRegion(b->mem.Get(),0,b->offset,0,0,b->staging.Get(),0,&box);++c->stat.copies;
        changedRange131(*b,b->offset,b->len);
    }
    b->mapped=nullptr;b->offset=b->len=b->access=0;return GL_TRUE;
}
static void APIENTRY dGetBufferSubData(E t,GLintptr off,GLsizeiptr n,void* data){
    auto b=buffer(t);if(!b||!within(*b,off,n))return;
    if(b->mapped){fail();return;}
    if(!n)return;
    if(!b->constants.empty()){memcpy(data,b->constants.data()+off,n);return;}
    if(void* p=dMapBufferRange(t,off,n,GL_MAP_READ_BIT)){memcpy(data,p,n);dUnmapBuffer(t);}
}
template<class T> static void bufferParameter130(E t,E name,T* value){
    auto b=buffer(t);if(!b)return;
    switch(name){case GL_BUFFER_SIZE:*value=b->bytes;break;case GL_BUFFER_MAPPED:*value=b->mapped!=nullptr;break;
    case GL_BUFFER_ACCESS:*value=!b->mapped?GL_READ_WRITE:(b->access&3)==3?GL_READ_WRITE:(b->access&1)?GL_READ_ONLY:GL_WRITE_ONLY;break;
    case GL_BUFFER_USAGE:*value=b->usage;break;case GL_BUFFER_ACCESS_FLAGS:*value=b->access;break;
    case GL_BUFFER_MAP_OFFSET:*value=b->offset;break;case GL_BUFFER_MAP_LENGTH:*value=b->len;break;default:fail(GL_INVALID_ENUM);}
}
static void APIENTRY dGetBufferParameteri64v(E t,E name,GLint64* value){bufferParameter130(t,name,value);}
static void APIENTRY dGetBufferParameteriv(E t,E name,I* value){bufferParameter130(t,name,value);}
static void indexed(E t,U i,U b,GLintptr off,GLsizeiptr size,bool range){
    bool isU=t==GL_UNIFORM_BUFFER;
    if(!isU&&t!=GL_TRANSFORM_FEEDBACK_BUFFER){fail(GL_INVALID_ENUM);return;}
    if(i>=(isU?36u:maxSlots66)){fail(GL_INVALID_VALUE);return;}
    if(c->feedback&&!isU){fail();return;}
    if(b){
        if(!c->buffers.count(b)||c->group->deletedBuffers.count(b)){fail();return;}
        auto& buf=c->buffers[b];
        if(!range)size=buf.bytes;
        if(!within(buf,off,size))return;
        if(!size||off%(isU?16:4)||(!isU&&size%4)){fail(GL_INVALID_VALUE);return;}
    }
    (isU?c->ubo[i]:c->so[i])={b,b?(U)off:0,b?(U)size:0,range};bound(t)=b;c->dirty=true;
}
static void APIENTRY dBindBufferBase(E t,U i,U b){indexed(t,i,b,0,0,false);}
static void APIENTRY dBindBufferRange(E t,U i,U b,GLintptr off,GLsizeiptr size){indexed(t,i,b,off,size,true);}
static void APIENTRY dGenVertexArrays(I n,U* ids){if(seq(n))while(n--){*ids=c->id++;c->arrays[*ids++];}}
static void APIENTRY dBindVertexArray(U id){
    if(!c->arrays.count(id)){fail();return;}
    c->array=id;c->vao=&c->arrays[id];c->vao->alive=true;c->dirty=true;
}
static B APIENTRY dIsVertexArray(U id){return id&&c->arrays.count(id)&&c->arrays[id].alive;}
static void APIENTRY dDeleteVertexArrays(I n,const U* ids){
    if(seq(n))while(n--){U id=*ids++;if(id&&id==c->array)dBindVertexArray(0);if(id)c->arrays.erase(id);}
}
static bool attrOK(U i){if(i>=16){fail(GL_INVALID_VALUE);return false;}return true;}
static bool arrayOK(U i){
    if(c->testProfile==1&&!c->array){fail();return false;}
    return attrOK(i);
}
static U inputBytes98(E type){
    return type==GL_BYTE||type==GL_UNSIGNED_BYTE?1:type==GL_SHORT||type==GL_UNSIGNED_SHORT||type==GL_HALF_FLOAT?2:type==GL_DOUBLE?8:4;
}
static void pointer(U i,I n,E type,I stride,const void* offset,bool integer,bool norm){
    if(!arrayOK(i))return;
    const bool bgra=n==GL_BGRA;
    if((bgra?(integer||type!=GL_UNSIGNED_BYTE||!norm):(n<1||n>4))||stride<0){fail(GL_INVALID_VALUE);return;}
    bool fp=type==GL_FLOAT||type==GL_HALF_FLOAT||type==GL_DOUBLE;
    if(fp?integer:type!=GL_INT&&type!=GL_UNSIGNED_INT&&type!=GL_SHORT&&type!=GL_UNSIGNED_SHORT&&type!=GL_BYTE&&type!=GL_UNSIGNED_BYTE){fail(GL_INVALID_ENUM);return;}
    U id=bound(GL_ARRAY_BUFFER);if(!id&&offset){fail();return;}
    const U step=stride?U(stride):(bgra?4u:U(n))*inputBytes98(type);
    auto& a=c->vao->a[i];a={id,U(n),type,step,uintptr_t(offset),integer,a.enabled,norm,U(stride)};c->dirty=true;
}
static void APIENTRY dVertexAttribIPointer(U i,I n,E type,I stride,const void* off){pointer(i,n,type,stride,off,true,false);}
static void APIENTRY dVertexAttribPointer(U i,I n,E type,B norm,I stride,const void* off){pointer(i,n,type,stride,off,false,norm!=0);}
static void APIENTRY dEnableVertexAttribArray(U i){if(arrayOK(i)){c->vao->a[i].enabled=true;c->dirty=true;}}
static void APIENTRY dDisableVertexAttribArray(U i){if(arrayOK(i)){c->vao->a[i].enabled=false;c->dirty=true;}}
template<class T>static void getAttr(U i,E name,T* out){
    if(!attrOK(i))return;
    auto& a=c->vao->a[i];
    switch(name){
    case GL_CURRENT_VERTEX_ATTRIB:
        for(int k=0;k<4;k++){
            auto raw=c->globals.a[i][k];F val;memcpy(&val,&raw,4);
            if(c->attrKind[i]==GL_INT)out[k]=T(I(raw));
            else if(c->attrKind[i]==GL_UNSIGNED_INT)out[k]=T(raw);
            else if constexpr(std::is_integral_v<T>)out[k]=T(std::clamp<double>(std::round(val),std::numeric_limits<T>::lowest(),std::numeric_limits<T>::max()));
            else out[k]=T(val);
        }return;
    case GL_VERTEX_ATTRIB_ARRAY_TYPE:*out=a.type;return;
    case GL_VERTEX_ATTRIB_ARRAY_INTEGER:*out=a.integer;return;
    case GL_VERTEX_ATTRIB_ARRAY_ENABLED:*out=a.enabled;return;
    case GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING:*out=a.buffer;return;
    case GL_VERTEX_ATTRIB_ARRAY_STRIDE:*out=a.requestedStride;return;
    case GL_VERTEX_ATTRIB_ARRAY_NORMALIZED:*out=a.normalized;return;
    case GL_VERTEX_ATTRIB_ARRAY_SIZE:*out=a.size;return;
    default:fail(GL_INVALID_ENUM);
    }
}
static void APIENTRY dGetVertexAttribIiv(U i,E name,I* out){getAttr(i,name,out);}
static void APIENTRY dGetVertexAttribIuiv(U i,E name,U* out){getAttr(i,name,out);}
static void APIENTRY dGetVertexAttribiv(U i,E name,I* out){getAttr(i,name,out);}
template<class T>static void setAttr(U i,int n,const T* values){
    if(!attrOK(i))return;
    c->attrKind[i]=std::is_signed_v<T>?GL_INT:GL_UNSIGNED_INT;U tmp[4]={0,0,0,1};for(int a=0;a<n;a++)tmp[a]=(U)values[a];
    if(memcmp(tmp,c->globals.a[i],16)){memcpy(c->globals.a[i],tmp,16);c->params=true;}
}
}
