#pragma once
#include "state.hpp"
#include "shader.hpp"
#include "vao.hpp"
#include "context_request.hpp"
#include "legacy_range.hpp"
#include "legacy_base.hpp"
#include "legacy_sync.hpp"
#include "legacy_outputs.hpp"
#include "intel3.hpp"
#include "intel64.hpp"
extern "C" PROC WINAPI hook_wglGetProcAddress(LPCSTR name){
    if(traceOn65)trace65("lookup",name);
    if(name&&name[0]=='g'&&name[1]=='l'&&name[2]=='3'&&
       ((current&&!current->nativeProfile)||(dxMode&&dxAttached82()))){
        if(!strcmp(name,"gl32LabCreateEngineContext"))return (PROC)labCreateEngine82;
        if(!strcmp(name,"gl32LabCreateTranslatedV2"))return (PROC)labCreateTranslated;
    }
    if(current&&current->nativeProfile&&name&&strcmp(name,"wglMakeContextCurrentARB"))return raw(name);
    if(name&&name[0]=='w'&&!strcmp(name,"wglCreateContextAttribsARB")&&(current||(dxMode&&REAL(wglGetCurrentContext)())))return (PROC)createAttributes;
    if(name&&name[0]=='w'&&name[1]=='g'&&(current||(dxMode&&dxAttached82()))){
        if(!strcmp(name,"wglSwapIntervalEXT")&&(dxMode||raw(name)))return (PROC)setSwap110;
        if(!strcmp(name,"wglGetSwapIntervalEXT")&&(dxMode||raw(name)))return (PROC)getSwap110;
        if(dxMode&&!strcmp(name,"wglGetExtensionsStringARB"))return (PROC)localNames83;
        if(dxMode&&!strcmp(name,"wglGetExtensionsStringEXT"))return (PROC)globalNames83;
    }
    if(dxMode){
        if(!name||!REAL(wglGetCurrentContext)())return nullptr;
        if(!strcmp(name,"glGetError"))return (PROC)hook_glGetError;
        if(!strcmp(name,"glGetIntegerv"))return (PROC)hook_glGetIntegerv;
        return dxProc(name);
    }
    if(!name||!current)return nullptr;
    if(name[0]=='w'&&name[1]=='g'){
        if(!strcmp(name,"wglGetExtensionsStringARB")&&raw(name))return (PROC)localNames83;
        if(!strcmp(name,"wglGetExtensionsStringEXT")&&raw(name))return (PROC)globalNames83;
    }
    if(current->testProfile==1){
        static const char* const legacy[]={
#include "compat_names.inc"
        };
        if(std::binary_search(std::begin(legacy),std::end(legacy),name,
           [](const char* a,const char* b){return strcmp(a,b)<0;}))return nullptr;
    }

    // Cache successful GL resolutions for this context only. Never key by
    // the caller's pointer: loaders commonly refill the same name buffer.
    auto* state112=current;
    auto& f=state112->funcs;
    size_t len112=strlen(name);
    State::Hot112* entry112=nullptr;
    if(len112>=3&&len112<48&&name[0]=='g'&&name[1]=='l'){
        auto slot=(len112*31u+unsigned(name[2])*13u+unsigned(name[len112-1]))&127;
        entry112=&state112->hot112[slot];
        if(entry112->proc&&!strcmp(entry112->name,name))return entry112->proc;
    }
    auto remember112=[&](PROC fn){
        if(entry112&&fn){memcpy(entry112->name,name,len112+1);entry112->proc=fn;}
        return fn;
    };
    // Reuse the per-context key capacity for long procedure names.
    auto& key=state112->lookupScratch;
    if(len112<256){
        key.assign(name,len112);
        if(auto p=f.find(key);p!=f.end())return remember112(p->second);
    }
    if(!current->stats.instancing&&!strcmp(name,"glDrawElementsInstancedBaseVertex"))return nullptr;
    struct Entry{const char* name;PROC fn;};
#define ENTRY(n,v) {#n,(PROC)v}
    if(current->nativeVao&&(!strcmp(name,"glVertexAttribPointer")||!strcmp(name,"glEnableVertexAttribArray")||!strcmp(name,"glDisableVertexAttribArray")))return remember112(raw(name));
    if(current->nativeVao&&!strcmp(name,"glBindBuffer"))return remember112(raw(name));
    if(current->nativeRange&&(!strcmp(name,"glGetBufferPointerv")||!strcmp(name,"glGetBufferParameteriv")||!strcmp(name,"glBufferData")||!strcmp(name,"glUnmapBuffer")))return remember112(raw(name));
    static const Entry entries[]={
        ENTRY(glDrawElementsBaseVertex,baseElements),ENTRY(glDrawRangeElementsBaseVertex,baseRange),
        ENTRY(glDrawElementsInstancedBaseVertex,baseInstances),ENTRY(glMultiDrawElementsBaseVertex,baseMulti),
        ENTRY(glFenceSync,completedFence),ENTRY(glIsSync,knownFence),ENTRY(glDeleteSync,deleteFence),
        ENTRY(glClientWaitSync,clientFence),ENTRY(glWaitSync,serverFence),ENTRY(glGetSynciv,inspectFence),
        ENTRY(glMapBufferRange,mappedRange),ENTRY(glFlushMappedBufferRange,flushRange),
        ENTRY(glBufferData,wrappedBufferData),ENTRY(glUnmapBuffer,releaseRange),
        ENTRY(glGetBufferParameteriv,rangeParam),ENTRY(glGetBufferPointerv,rangePointer),
        ENTRY(glBindFragDataLocation,bindOutput),ENTRY(glGetFragDataLocation,outputLocation),ENTRY(glLinkProgram,linkOutputs),
        ENTRY(glGetInteger64v,intelInteger64),ENTRY(glGetBufferParameteri64v,intelBuffer64),
        ENTRY(glClearBufferfv,intelClearF),ENTRY(glClearBufferiv,intelClearI),ENTRY(glClearBufferfi,intelClearFI),
        ENTRY(glCopyBufferSubData,intelCopy),
        ENTRY(gl32LabInspectV1,inspect),
        ENTRY(glGetStringi,extName),
        ENTRY(wglMakeContextCurrentARB,makeRead),
        ENTRY(glCompileShader,compile64),ENTRY(glCreateShader,createShader),ENTRY(glShaderSource,shaderSource),ENTRY(glGetShaderiv,shaderIv),
        ENTRY(glGetShaderInfoLog,shaderLog),ENTRY(glGetShaderSource,sourceText),ENTRY(glDeleteShader,delShader),
        ENTRY(glDeleteProgram,delProgram),ENTRY(glDetachShader,detach),
        ENTRY(glGenVertexArrays,genVao),ENTRY(glIsVertexArray,isVao),ENTRY(glBindVertexArray,bindVao),ENTRY(glDeleteVertexArrays,delVao),
        ENTRY(glBindBuffer,bindBuffer),ENTRY(glDeleteBuffers,delBuffers),
        ENTRY(glVertexAttribPointer,attrib),ENTRY(glEnableVertexAttribArray,enableAttr),ENTRY(glDisableVertexAttribArray,disableAttr)
    };
#undef ENTRY
    for(auto& e:entries)if(!strcmp(name,e.name)){
        f.emplace(e.name,e.fn);return remember112(e.fn);
    }
    static const char* const newer[]={
#include "gap.inc"
    };
    for(auto n:newer)if(!strcmp(n,name))return nullptr;
    auto p=current->lookup(name);
    if(p&&f.size()<1024&&len112<128)f.emplace(name,p);
    return remember112(p);
}
