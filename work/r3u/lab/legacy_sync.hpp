#pragma once
// This fallback trades asynchronous submission for a real completion point.
// It is only selected on hardware that lacks ARB_sync. A signalled token is
// published to the share group only after the driver's glFinish has returned.
static GLsync APIENTRY completedFence(GLenum cond, GLbitfield flags){
    auto s=current;if(!s)return nullptr;
    if(cond!=GL_SYNC_GPU_COMMANDS_COMPLETE){s->err(GL_INVALID_ENUM);return nullptr;}
    if(flags){s->err(GL_INVALID_VALUE);return nullptr;}
    auto finish=(decltype(&::glFinish))GetProcAddress(systemDll,"glFinish");
    if(!finish){s->err(GL_INVALID_OPERATION);return nullptr;}
    auto pending=REAL(glGetError)();
    if(pending)s->err(pending);
    finish();
    auto error=REAL(glGetError)();
    if(error){s->err(error);return nullptr;}
    auto& g=*s->group;Lock lock(g.lock);
    try{
        auto p=std::make_unique<unsigned char>(1);
        GLsync key=reinterpret_cast<GLsync>(p.get());
        g.fences.emplace(key,std::move(p));
        return key;
    }catch(const std::bad_alloc&){s->err(GL_OUT_OF_MEMORY);return nullptr;}
}
static GLboolean APIENTRY knownFence(GLsync f){
    if(!current||!f)return GL_FALSE;
    auto& g=*current->group;Lock lock(g.lock);return g.fences.count(f)?GL_TRUE:GL_FALSE;
}
static void APIENTRY deleteFence(GLsync f){
    if(!current||!f)return;
    auto& g=*current->group;Lock lock(g.lock);
    if(!g.fences.erase(f))current->err(GL_INVALID_VALUE);
}
static GLenum APIENTRY clientFence(GLsync f,GLbitfield flags,GLuint64){
    if(!current)return GL_WAIT_FAILED;
    if((flags&~GL_SYNC_FLUSH_COMMANDS_BIT)||!knownFence(f)){
        current->err(GL_INVALID_VALUE);return GL_WAIT_FAILED;
    }
    return GL_ALREADY_SIGNALED;
}
static void APIENTRY serverFence(GLsync f,GLbitfield flags,GLuint64 timeout){
    if(current&&(flags||timeout!=GL_TIMEOUT_IGNORED||!knownFence(f)))current->err(GL_INVALID_VALUE);
    // No outstanding work can precede a completed fence.
}
static void APIENTRY inspectFence(GLsync f,GLenum key,GLsizei count,GLsizei* written,GLint* values){
    if(!current)return;
    if(count<0||!knownFence(f)){current->err(GL_INVALID_VALUE);return;}
    GLint result;
    switch(key){
    case GL_OBJECT_TYPE:result=GL_SYNC_FENCE;break;
    case GL_SYNC_CONDITION:result=GL_SYNC_GPU_COMMANDS_COMPLETE;break;
    case GL_SYNC_STATUS:result=GL_SIGNALED;break;
    case GL_SYNC_FLAGS:result=0;break;
    default:current->err(GL_INVALID_ENUM);return;
    }
    if(count)values[0]=result;
    if(written)*written=count?1:0;
}
