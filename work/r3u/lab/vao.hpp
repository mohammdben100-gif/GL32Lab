#pragma once
static void APIENTRY genVao(GLsizei n,GLuint* out){
    auto s=current;if(!s)return;if(n<0){s->err(GL_INVALID_VALUE);return;}
    for(int i=0;i<n;i++){GLuint id=s->next++;s->vaos.try_emplace(id);out[i]=id;}
}
static GLboolean APIENTRY isVao(GLuint id){
    auto s=current;if(!s||!id)return GL_FALSE;
    auto it=s->vaos.find(id);return it!=s->vaos.end()&&it->second.created;
}
static void APIENTRY bindVao(GLuint id){
    auto s=current;if(!s||id==s->vao)return;
    auto it=s->vaos.find(id);
    if(it==s->vaos.end()){s->err(GL_INVALID_OPERATION);return;}
    auto& from=*s->bound;auto& to=it->second;
    GLuint array=s->array;
    if(from.element!=to.element)s->bindBuffer(GL_ELEMENT_ARRAY_BUFFER,to.element);
    for(int i=0;i<s->count;i++){
        auto& a=from.a[i];auto& b=to.a[i];
        if(!a.same(b)){
            if(array!=b.vbo){array=b.vbo;s->bindBuffer(GL_ARRAY_BUFFER,array);}
            s->pointer(i,b.size,b.type,b.normalized,b.stride,b.offset);
        }
        if(a.enabled!=b.enabled){if(b.enabled)s->enable(i);else s->disable(i);}
    }
    if(array!=s->array)s->bindBuffer(GL_ARRAY_BUFFER,s->array);
    to.created=true;s->vao=id;s->bound=&to;++s->stats.vaoChanges;
}
static void APIENTRY delVao(GLsizei n,const GLuint* ids){
    auto s=current;if(!s)return;if(n<0){s->err(GL_INVALID_VALUE);return;}
    for(int i=0;i<n;++i)if(ids[i]){
        if(ids[i]==s->vao)bindVao(0);
        s->vaos.erase(ids[i]);
    }
}
static void APIENTRY bindBuffer(GLenum t,GLuint b){
    auto s=current;if(!s)return;
    s->bindBuffer(t,b);
    if(t==GL_ARRAY_BUFFER)s->array=b;
    if(t==GL_ELEMENT_ARRAY_BUFFER)s->bound->element=b;
}
static void APIENTRY delBuffers(GLsizei n,const GLuint* ids){
    auto s=current;if(!s)return;
    s->deleteBuffers(n,ids);
    for(int k=0;k<n;k++){
        if(!ids[k])continue;
        {auto& g=*s->group;Lock lock(g.lock);g.ranges.erase(ids[k]);}
        if(s->array==ids[k])s->array=0;
        for(auto& item:s->vaos){
            auto& vao=item.second;
            if(vao.element==ids[k])vao.element=0;
            for(int i=0;i<s->count;i++)if(vao.a[i].vbo==ids[k]){
                if(&vao==s->bound&&vao.a[i].enabled)s->disable(i);
                vao.a[i]=Attr{};
            }
        }
    }
}
static void APIENTRY attrib(GLuint i,GLint sz,GLenum type,GLboolean norm,GLsizei stride,const void* offset){
    auto s=current;if(!s)return;
    if(i>=(GLuint)s->count||stride<0||sz<1||sz>4){s->err(GL_INVALID_VALUE);return;}
    if(s->vao&&!s->array){s->err(GL_INVALID_OPERATION);return;}
    if(type!=GL_FLOAT&&type!=GL_SHORT&&type!=GL_UNSIGNED_SHORT&&type!=GL_UNSIGNED_BYTE&&type!=GL_BYTE&&type!=GL_INT&&type!=GL_UNSIGNED_INT&&type!=GL_DOUBLE){
        s->err(GL_INVALID_ENUM);return;
    }
    s->pointer(i,sz,type,norm,stride,offset);
    auto& a=s->bound->a[i];a=Attr{s->array,sz,type,norm,stride,offset,a.enabled,true};
}
static void APIENTRY enableAttr(GLuint i){
    auto s=current;if(!s)return;s->enable(i);
    if(i<(GLuint)s->count)s->bound->a[i].enabled=true;
}
static void APIENTRY disableAttr(GLuint i){
    auto s=current;if(!s)return;s->disable(i);
    if(i<(GLuint)s->count)s->bound->a[i].enabled=false;
}
