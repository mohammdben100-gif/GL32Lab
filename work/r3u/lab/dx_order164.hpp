// D3D has neither triangle fans nor closed line strips. Arrays bind the
// canonical order directly. Indexed draws reuse it as a gather pattern.
static bool rotate164(E shape){
    return shape==GL_TRIANGLE_FAN&&c->p&&c->p->flat&&c->provoking==GL_FIRST_VERTEX_CONVENTION;
}
static U size164(E shape,U n){
    uint64_t size=shape==GL_LINE_LOOP?2ull*n:3ull*(n-2);
    return size>maxBytes66/4?~0u:U(size);
}
template<class Get>
static U order164(vector<U>& out,E shape,U count,Get get,bool split,U cut,bool rotate){
    U cursor=0;
    auto emit=[&](U start,U end){
        if(end-start<2)return;
        U first=get(start);
        if(shape==GL_LINE_LOOP){
            U prev=first;
            for(U j=start+1;j<end;j++){
                out[cursor++]=prev;prev=get(j);out[cursor++]=prev;
            }
            out[cursor++]=prev;out[cursor++]=first;
        }else for(U j=start+2;j<end;j++){
            if(!rotate)out[cursor++]=first;
            out[cursor++]=get(j-1);out[cursor++]=get(j);
            if(rotate)out[cursor++]=first;
        }
    };
    U start=0;
    if(split)for(U j=0;j<count;j++)if(get(j)==cut){emit(start,j);start=j+1;}
    emit(start,count);return cursor;
}
static Buf* canonical164(E shape,U n){
    const bool rotate=rotate164(shape);
    auto& order=c->orders164[shape==GL_LINE_LOOP?0:rotate?2:1];
    if(order.count==n||(shape==GL_TRIANGLE_FAN&&order.count>n))return order.mem.Get();
    U size=size164(shape,n);
    if(size>maxBytes66/4){fail(GL_OUT_OF_MEMORY);return nullptr;}
    vector<U> indices;
    try{indices.resize(size);}catch(const std::bad_alloc&){fail(GL_OUT_OF_MEMORY);return nullptr;}
    order164(indices,shape,n,[](U i){return i;},false,0,rotate);
    auto b=makeBuffer(size*4,D3D11_BIND_INDEX_BUFFER,indices.data());
    if(!b)return nullptr;
    order.mem=std::move(b);order.count=n;++c->stat.uploads;
    return order.mem.Get();
}
