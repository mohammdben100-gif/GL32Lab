BOOL dxProfile(HGLRC h,UINT profile,UINT flags){return gpu::configure125(h,profile,flags);}
BOOL dxOwns82(HGLRC h){
    if(!h)return FALSE;
    gpu::Exclusive lock;
    return gpu::contexts.count(h)!=0;
}
BOOL dxShare(HGLRC source,HGLRC destination){
    using namespace gpu;Exclusive lock;
    auto a=contexts.find(source),b=contexts.find(destination);
    if(a==contexts.end()||b==contexts.end()){SetLastError(ERROR_INVALID_HANDLE);return FALSE;}
    auto& src=*a->second;auto& dst=*b->second;
    if(src.pixel!=dst.pixel){SetLastError(ERROR_INVALID_PIXEL_FORMAT);return FALSE;}
    if(src.group==dst.group)return TRUE;
    if(dst.owner||dst.dev||dst.group->members.size()!=1){SetLastError(ERROR_BUSY);return FALSE;}
    GroupLock67 access(*src.group);
    if(src.group->dev&&!src.group->io1){SetLastError(ERROR_NOT_SUPPORTED);return FALSE;}
    auto next=std::make_unique<Context>(src.group);
    next->pixel=dst.pixel;next->window=dst.window;next->dc=dst.dc;
    next->testProfile=dst.testProfile;
    next->requestedFlags125=dst.requestedFlags125;
    next->handle.swap(dst.handle);
    b->second=std::move(next);return TRUE;
}
BOOL dxCurrent(HDC dc,HGLRC id){
    using namespace gpu;Exclusive lock;
    if(c){
        if(id==active()&&dc==c->dc&&WindowFromDC(dc)==c->window){
            GroupLock67 access(*c->group);c->select();return syncDrawable();
        }
        GroupLock67 access(*c->group);
        c->io->Flush();c->owner=0;c=nullptr;
    }
    if(!id)return TRUE;
    auto found=contexts.find(id);
    auto window=WindowFromDC(dc);
    if(found==contexts.end()||!window){SetLastError(ERROR_INVALID_HANDLE);return FALSE;}
    auto* next=found->second.get();
    if(next->pixel!=GetPixelFormat(dc)){SetLastError(ERROR_INVALID_PIXEL_FORMAT);return FALSE;}
    if(next->owner&&next->owner!=GetCurrentThreadId()){SetLastError(ERROR_BUSY);return FALSE;}
    GroupLock67 access(*next->group);c=next;
    if(!next->dev)next->window=window;
    if(!next->dev&&!next->start()){
        if(next->group->active==next)next->group->active=nullptr;
        next->io.Reset();next->dev.Reset();c=nullptr;SetLastError(ERROR_NOT_SUPPORTED);return FALSE;
    }
    next->select();
    if(next->window!=window){
        next->io->OMSetRenderTargets(0,nullptr,nullptr);
        next->drawable118.reset();
        next->window=window;next->dirty=next->targetDirty=next->params=true;
    }
    if(!syncDrawable()){c=nullptr;SetLastError(ERROR_INVALID_HANDLE);return FALSE;}
    c->owner=GetCurrentThreadId();c->dc=dc;return TRUE;
}
BOOL dxDrop(HGLRC h){
    using namespace gpu;Exclusive lock;auto it=contexts.find(h);
    if(it==contexts.end()){SetLastError(ERROR_INVALID_HANDLE);return FALSE;}
    if(it->second->owner&&it->second.get()!=c){SetLastError(ERROR_BUSY);return FALSE;}
    auto group=it->second->group;GroupLock67 access(*group);
    if(it->second.get()==c)c=nullptr;
    contexts.erase(it);return TRUE;
}
