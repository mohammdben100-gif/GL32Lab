#pragma once
#include "geometry64.hpp"
static GLuint APIENTRY createShader(GLenum type){
    auto s=current;if(!s)return 0;
    GLuint sh=s->createShader(type==GL_GEOMETRY_SHADER?GL_VERTEX_SHADER:type);
    if(sh){Lock l(s->group->lock);s->group->shaders.erase(sh);s->group->geometry.erase(sh);if(type==GL_GEOMETRY_SHADER)s->group->geometry.insert(sh);}
    return sh;
}
static void APIENTRY shaderSource(GLuint sh,GLsizei n,const GLchar* const* lines,const GLint* lengths){
    auto s=current;if(!s)return;
    if(n<=0||!lines){s->shaderSource(sh,n,lines,lengths);return;}
    GLint type=0;s->getShaderiv(sh,GL_SHADER_TYPE,&type);
    if(!type)return;
    {Lock lock(s->group->lock);if(s->group->geometry.count(sh))type=GL_GEOMETRY_SHADER;}
    std::string src;
    for(int i=0;i<n;++i){
        if(!lines[i]){s->err(GL_INVALID_VALUE);return;}
        size_t len=lengths&&lengths[i]>=0?(size_t)lengths[i]:strlen(lines[i]);
        if(src.size()+len>4*1024*1024){s->err(GL_OUT_OF_MEMORY);return;}
        src.append(lines[i],len);
    }
    std::string key(1,type==GL_VERTEX_SHADER?'v':type==GL_GEOMETRY_SHADER?'g':'f');key+=src;
    auto it=s->cache.find(key);
    if(it==s->cache.end()){
        auto converted=type==GL_GEOMETRY_SHADER?glsl::geometry64(src):glsl::lower(src,type,s->stats.instancing,s->maxDraw,s->minorVersion);
        if(converted.converted)++s->stats.translates;
        if(!converted.error.empty())++s->stats.failures;
        auto bytes=key.size()+converted.code.size();
        if(s->cache.size()>=128||s->cacheBytes+bytes>8*1024*1024){s->cache.clear();s->cacheBytes=0;}
        s->cacheBytes+=bytes;
        it=s->cache.emplace(std::move(key),std::move(converted)).first;
    } else ++s->stats.hits;
    auto& result=it->second;
    auto p=result.code.data();GLint len=(GLint)result.code.size();
    s->shaderSource(sh,1,&p,&len);
    Lock l(s->group->lock);
    if(result.converted){
        ShaderInfo info{result.meta,std::move(src),result.error,{},result.outputs,{}};
        info.lowered=result.code;
        s->group->shaders[sh]=std::move(info);
    }
    else s->group->shaders.erase(sh);
}
static void copyText(const std::string& src,GLsizei n,GLsizei* len,GLchar* p){
    GLsizei k=n>0?std::min(n-1,(GLsizei)src.size()):0;
    if(p&&n>0){memcpy(p,src.data(),k);p[k]=0;}
    if(len)*len=k;
}
static void APIENTRY sourceText(GLuint sh,GLsizei n,GLsizei* len,GLchar* p){
    auto s=current;if(!s)return;
    {Lock l(s->group->lock);auto& m=s->group->shaders;auto f=m.find(sh);
    if(f!=m.end()&&n>=0){copyText(f->second.original,n,len,p);return;}}
    s->getSource(sh,n,len,p);
}
static void APIENTRY compile64(GLuint sh){
 if(traceOn65)trace65("shader","compile",sh);
 auto s=current;if(!s)return;s->compileFn(sh);GLint status=0;
 s->getShaderiv(sh,GL_COMPILE_STATUS,&status);if(status)return;
 Lock lock(s->group->lock);auto it=s->group->shaders.find(sh);if(it==s->group->shaders.end()||!it->second.error.empty())return;
 auto& f=it->second;char msg[4096]={};s->getLog(sh,4096,nullptr,msg);
 int line=0;if(sscanf(msg,"ERROR: 0:%d",&line)!=1&&sscanf(msg,"0(%d)",&line)!=1)sscanf(msg,"0:%d",&line);
 size_t body=f.lowered.find("#line 1\n");
 // With GLSL 1.20 the directive numbers the directive itself.
 if(body!=std::string::npos&&line>1)--line;
 std::string code=body==std::string::npos?f.lowered:f.lowered.substr(body+8);
 f.error=std::string("Intel compile failure: ")+msg;
 if(line>0)f.error+="\nOriginal "+std::to_string(line)+": "+glsl::sourceLine64(f.original,line)+"\nGenerated "+std::to_string(line)+": "+glsl::sourceLine64(code,line);
 else f.error+="\nOriginal source:\n"+f.original+"\nGenerated source:\n"+f.lowered;
}
static void APIENTRY shaderLog(GLuint sh,GLsizei n,GLsizei* len,GLchar* p){
    auto s=current;if(!s)return;
    {Lock l(s->group->lock);auto& m=s->group->shaders;auto f=m.find(sh);
    if(f!=m.end()&&n>=0&&!f->second.error.empty()){copyText(f->second.error,n,len,p);return;}}
    s->getLog(sh,n,len,p);
}
static void APIENTRY shaderIv(GLuint sh,GLenum name,GLint* out){
    auto s=current;if(!s)return;
    {Lock l(s->group->lock);auto& m=s->group->shaders;auto f=m.find(sh);
    if(name==GL_SHADER_TYPE&&s->group->geometry.count(sh)){*out=GL_GEOMETRY_SHADER;return;}
    if(f!=m.end()){
        if(name==GL_SHADER_SOURCE_LENGTH){*out=(GLint)f->second.original.size()+1;return;}
        if(!f->second.error.empty()&&name==GL_INFO_LOG_LENGTH){*out=(GLint)f->second.error.size()+1;return;}
    }}
    s->getShaderiv(sh,name,out);
}
static void APIENTRY delShader(GLuint sh){
    auto s=current;if(!s)return;
    s->deleteShader(sh);
    if(!s->isShader(sh)){Lock l(s->group->lock);s->group->shaders.erase(sh);s->group->geometry.erase(sh);}
}
static void APIENTRY delProgram(GLuint p){
    auto s=current;if(!s)return;
    if(s->ex.secondary.count(p)){if(s->ex.secondary[p].id)s->deleteProgram(s->ex.secondary[p].id);s->ex.secondary.erase(p);}
    s->ex.programs.erase(p);s->ex.pending.erase(p);s->ex.slots.erase(p);s->deleteProgram(p);
    Lock l(s->group->lock);auto& m=s->group->shaders;
    if(!s->isProgram(p))s->group->outputs.erase(p);
    for(auto it=m.begin();it!=m.end();){
        if(!s->isShader(it->first)){s->group->geometry.erase(it->first);it=m.erase(it);}else ++it;
    }
}
static void APIENTRY detach(GLuint p,GLuint sh){
    auto s=current;if(!s)return;
    s->detachShader(p,sh);
    if(!s->isShader(sh)){Lock l(s->group->lock);s->group->shaders.erase(sh);s->group->geometry.erase(sh);}
}
