#pragma once
// Move the start of enabled generic vertex streams on the GPU path. For
// negative offsets which cannot be represented, widen indices instead.
static void baseDraw(GLenum mode,GLsizei count,GLenum type,const void* indices,GLint base,GLsizei instances,bool instanced){
    auto s=current;if(!s)return;
    if(count<0||instances<0){s->err(GL_INVALID_VALUE);return;}
    if(mode>GL_POLYGON){s->err(GL_INVALID_ENUM);return;}
    int bytes=type==GL_UNSIGNED_INT?4:type==GL_UNSIGNED_SHORT?2:type==GL_UNSIGNED_BYTE?1:0;
    if(!bytes){s->err(GL_INVALID_ENUM);return;}
    auto draw=(decltype(&::glDrawElements))GetProcAddress(systemDll,"glDrawElements");
    auto rep=s->stats.instancing?(PFNGLDRAWELEMENTSINSTANCEDPROC)s->funcs.at("glDrawElementsInstanced"):nullptr;
    if(!draw||(instanced&&!rep)){s->err(GL_INVALID_OPERATION);return;}
    auto emit=[&](GLenum t,const void* data){if(instanced)rep(mode,count,t,data,instances);else draw(mode,count,t,data);};
    if(!base||!count||!instances){emit(type,indices);return;}
    std::array<GLintptr,16> shifted{};
    bool viaStreams=!s->nativeVao&&s->vao!=0;
    bool enabled=false;
    for(int i=0;viaStreams&&i<s->count;++i){
        const Attr& a=s->bound->a[i];if(!a.enabled)continue;
        enabled=true;
        if(!a.vbo||!a.defined){viaStreams=false;break;}
        int component=(a.type==GL_BYTE||a.type==GL_UNSIGNED_BYTE)?1:
            (a.type==GL_SHORT||a.type==GL_UNSIGNED_SHORT)?2:a.type==GL_DOUBLE?8:4;
        int64_t offset=int64_t(uintptr_t(a.offset));
        int64_t diff=int64_t(base)*(a.stride?a.stride:component*a.size);
        if(offset<0||offset>INT64_MAX-std::max<int64_t>(0,diff)||offset+diff<0||offset+diff>INTPTR_MAX){viaStreams=false;break;}
        shifted[i]=GLintptr(offset+diff);
    }
    if(viaStreams&&enabled){
        GLuint array=s->array;
        auto adjust=[&](bool apply){
            for(int i=0;i<s->count;++i){
                const Attr& a=s->bound->a[i];if(!a.enabled)continue;
                if(array!=a.vbo){s->bindBuffer(GL_ARRAY_BUFFER,a.vbo);array=a.vbo;}
                s->pointer(i,a.size,a.type,a.normalized,a.stride,apply?(const void*)shifted[i]:a.offset);
            }
        };
        adjust(true);emit(type,indices);adjust(false);
        if(array!=s->array)s->bindBuffer(GL_ARRAY_BUFFER,s->array);
        return;
    }
    auto element=boundBuffer(s,GL_ELEMENT_ARRAY_BUFFER);
    size_t n=size_t(count)*bytes;
    if(size_t(count)>size_t(INTPTR_MAX)/sizeof(GLuint)){s->err(GL_OUT_OF_MEMORY);return;}
    try{
        const unsigned char* src=(const unsigned char*)indices;
        if(element){
            auto read=(PFNGLGETBUFFERSUBDATAPROC)raw("glGetBufferSubData");
            GLint size=0,mapped=0;
            s->parameterFn(GL_ELEMENT_ARRAY_BUFFER,GL_BUFFER_SIZE,&size);
            s->parameterFn(GL_ELEMENT_ARRAY_BUFFER,GL_BUFFER_MAPPED,&mapped);
            auto offset=uintptr_t(indices);
            if(!read||mapped||size<0||offset>uintptr_t(size)||n>size_t(size)-offset){s->err(GL_INVALID_OPERATION);return;}
            s->indexScratch.resize(n);
            read(GL_ELEMENT_ARRAY_BUFFER,GLintptr(offset),GLsizeiptr(n),s->indexScratch.data());
            src=s->indexScratch.data();
        }
        if(!src){s->err(GL_INVALID_OPERATION);return;}
        s->wideScratch.resize(count);
        for(int j=0;j<count;++j){
            GLuint ix=0;memcpy(&ix,src+size_t(j)*bytes,bytes);
            s->wideScratch[j]=ix+GLuint(base);
        }
        if(element)s->bindBuffer(GL_ELEMENT_ARRAY_BUFFER,0);
        emit(GL_UNSIGNED_INT,s->wideScratch.data());
        if(element)s->bindBuffer(GL_ELEMENT_ARRAY_BUFFER,element);
        if(s->wideScratch.capacity()>262144)std::vector<GLuint>().swap(s->wideScratch);
        if(s->indexScratch.capacity()>1048576)std::vector<unsigned char>().swap(s->indexScratch);
    }catch(const std::bad_alloc&){s->err(GL_OUT_OF_MEMORY);}
}
static void APIENTRY baseElements(GLenum m,GLsizei n,GLenum t,const void* p,GLint b){baseDraw(m,n,t,p,b,1,false);}
static void APIENTRY baseRange(GLenum m,GLuint low,GLuint high,GLsizei n,GLenum t,const void* p,GLint b){
    if(!current)return;
    if(high<low){current->err(GL_INVALID_VALUE);return;}
    baseDraw(m,n,t,p,b,1,false);
}
static void APIENTRY baseInstances(GLenum m,GLsizei n,GLenum t,const void* p,GLsizei instances,GLint b){
    baseDraw(m,n,t,p,b,instances,true);
}
static void APIENTRY baseMulti(GLenum m,const GLsizei* n,GLenum t,const void* const* p,GLsizei draws,const GLint* bases){
    if(!current)return;
    if(draws<0){current->err(GL_INVALID_VALUE);return;}
    for(int i=0;i<draws;++i)if(n[i]<0){current->err(GL_INVALID_VALUE);return;}
    for(int i=0;i<draws;++i)if(n[i])baseDraw(m,n[i],t,p[i],bases[i],1,false);
}
