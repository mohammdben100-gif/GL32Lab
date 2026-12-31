#pragma once
static GLuint boundBuffer(State* s,GLenum target){
    if(s->nativeVao&&(target==GL_ARRAY_BUFFER||target==GL_ELEMENT_ARRAY_BUFFER)){
        GLint b=0;REAL(glGetIntegerv)(target==GL_ARRAY_BUFFER?GL_ARRAY_BUFFER_BINDING:GL_ELEMENT_ARRAY_BUFFER_BINDING,&b);
        return GLuint(b);
    }
    switch(target){
    case GL_ARRAY_BUFFER:return s->array;
    case GL_ELEMENT_ARRAY_BUFFER:return s->bound->element;
    case GL_PIXEL_PACK_BUFFER:case GL_PIXEL_UNPACK_BUFFER:{
        if(!s->pbo)break;
        GLint b=0;REAL(glGetIntegerv)(target==GL_PIXEL_PACK_BUFFER?GL_PIXEL_PACK_BUFFER_BINDING:GL_PIXEL_UNPACK_BUFFER_BINDING,&b);return GLuint(b);}
    }
    return 0;
}
static bool rangeTarget(State* s,GLenum t){
    if(t==GL_ARRAY_BUFFER||t==GL_ELEMENT_ARRAY_BUFFER||(s->pbo&&(t==GL_PIXEL_PACK_BUFFER||t==GL_PIXEL_UNPACK_BUFFER)))return true;
    s->err(GL_INVALID_ENUM);return false;
}
static void APIENTRY wrappedBufferData(GLenum t,GLsizeiptr size,const void* data,GLenum usage){
    auto s=current;if(!s)return;
    s->dataFn(t,size,data,usage);
    auto id=boundBuffer(s,t);
    if(!id)return;
    auto& g=*s->group;Lock lock(g.lock);
    if(g.ranges.count(id)){
        GLint mapped=0;s->parameterFn(t,GL_BUFFER_MAPPED,&mapped);
        if(!mapped)g.ranges.erase(id);
    }
}
static void* APIENTRY mappedRange(GLenum t,GLintptr offset,GLsizeiptr length,GLbitfield flags){
    auto s=current;if(!s||!rangeTarget(s,t))return nullptr;
    constexpr GLbitfield allowed=GL_MAP_READ_BIT|GL_MAP_WRITE_BIT|GL_MAP_FLUSH_EXPLICIT_BIT|
        GL_MAP_INVALIDATE_RANGE_BIT|GL_MAP_INVALIDATE_BUFFER_BIT|GL_MAP_UNSYNCHRONIZED_BIT;
    if(offset<0||length<0||(flags&~allowed)){s->err(GL_INVALID_VALUE);return nullptr;}
    auto id=boundBuffer(s,t);
    bool read=flags&GL_MAP_READ_BIT,write=flags&GL_MAP_WRITE_BIT;
    if(!id||!length||(!read&&!write)||(!write&&(flags&GL_MAP_FLUSH_EXPLICIT_BIT))||
       (read&&(flags&(GL_MAP_INVALIDATE_RANGE_BIT|GL_MAP_INVALIDATE_BUFFER_BIT|GL_MAP_UNSYNCHRONIZED_BIT)))){
        s->err(GL_INVALID_OPERATION);return nullptr;
    }
    GLint bytes=0,mapped=0;s->parameterFn(t,GL_BUFFER_SIZE,&bytes);
    if(offset>bytes||length>bytes-offset){s->err(GL_INVALID_VALUE);return nullptr;}
    s->parameterFn(t,GL_BUFFER_MAPPED,&mapped);
    if(mapped){s->err(GL_INVALID_OPERATION);return nullptr;}
    GLenum access=write?(read?GL_READ_WRITE:GL_WRITE_ONLY):GL_READ_ONLY;
    auto& g=*s->group;Lock lock(g.lock);
    auto ptr=(unsigned char*)s->mapFn(t,access);
    if(!ptr)return nullptr;
    try{g.ranges[id]={offset,length,flags,ptr+offset};}
    catch(const std::bad_alloc&){s->unmapFn(t);s->err(GL_OUT_OF_MEMORY);return nullptr;}
    return ptr+offset;
}
static void APIENTRY flushRange(GLenum t,GLintptr offset,GLsizeiptr length){
    auto s=current;if(!s||!rangeTarget(s,t))return;
    auto id=boundBuffer(s,t);
    auto& g=*s->group;Lock lock(g.lock);
    auto it=g.ranges.find(id);
    if(it==g.ranges.end()||!(it->second.flags&GL_MAP_FLUSH_EXPLICIT_BIT)){s->err(GL_INVALID_OPERATION);return;}
    auto& r=it->second;
    if(offset<0||length<0||offset>r.length||length>r.length-offset){s->err(GL_INVALID_VALUE);return;}
    // CPU writes already go into the driver's live mapped storage. Order
    // them now. Legacy UnmapBuffer publishes the entire span to the GPU.
    MemoryBarrier();
}
static GLboolean APIENTRY releaseRange(GLenum t){
    auto s=current;if(!s)return GL_FALSE;
    auto id=boundBuffer(s,t);GLboolean result=s->unmapFn(t);
    if(id){auto& g=*s->group;Lock lock(g.lock);g.ranges.erase(id);}
    return result;
}
static void APIENTRY rangePointer(GLenum t,GLenum pname,void** result){
    auto s=current;if(!s)return;
    if(pname==GL_BUFFER_MAP_POINTER){
        auto id=boundBuffer(s,t);auto& g=*s->group;Lock lock(g.lock);
        auto it=g.ranges.find(id);
        if(it!=g.ranges.end()){*result=it->second.ptr;return;}
    }
    s->pointerFn(t,pname,result);
}
static void APIENTRY rangeParam(GLenum t,GLenum pname,GLint* result){
    auto s=current;if(!s)return;
    if(pname!=GL_BUFFER_MAP_OFFSET&&pname!=GL_BUFFER_MAP_LENGTH&&pname!=GL_BUFFER_ACCESS_FLAGS){
        s->parameterFn(t,pname,result);return;
    }
    if(!rangeTarget(s,t))return;
    auto id=boundBuffer(s,t);if(!id){s->err(GL_INVALID_OPERATION);return;}
    auto& g=*s->group;Lock lock(g.lock);
    auto it=g.ranges.find(id);
    if(it!=g.ranges.end()){
        auto& r=it->second;
        *result=GLint(pname==GL_BUFFER_MAP_OFFSET?r.offset:pname==GL_BUFFER_MAP_LENGTH?r.length:r.flags);
        return;
    }
    GLint active=0;s->parameterFn(t,GL_BUFFER_MAPPED,&active);*result=0;
    if(!active||pname==GL_BUFFER_MAP_OFFSET)return;
    if(pname==GL_BUFFER_MAP_LENGTH){s->parameterFn(t,GL_BUFFER_SIZE,result);return;}
    GLint access=0;s->parameterFn(t,GL_BUFFER_ACCESS,&access);
    *result=(access!=GL_WRITE_ONLY?GL_MAP_READ_BIT:0)|(access!=GL_READ_ONLY?GL_MAP_WRITE_BIT:0);
}
