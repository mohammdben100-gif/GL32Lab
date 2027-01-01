#pragma once
#include "labapi.h"
#include "translate.hpp"
#include <array>
struct Lock {
    SRWLOCK& s;
    explicit Lock(SRWLOCK& v):s(v){AcquireSRWLockExclusive(&s);}
    ~Lock(){ReleaseSRWLockExclusive(&s);}
};
#include "state64.hpp"
#include "surface68.hpp"
struct ShaderInfo {
    glsl::Meta64 meta;
    std::string original,error,lowered;
    std::vector<std::string> outputs;
    std::vector<int> applied;
};
struct OutputState {
    std::unordered_map<std::string,GLuint> requested;
    std::unordered_map<std::string,GLint> linked;
};
struct Mapping {GLintptr offset;GLsizeiptr length;GLbitfield flags;void* ptr;};
struct Shared{
    std::unordered_map<GLuint,HGLRC> deleted68;
    SRWLOCK lock=SRWLOCK_INIT;
    std::unordered_set<GLuint> geometry;
    std::unordered_map<GLuint,ShaderInfo> shaders;
    std::unordered_map<GLuint,OutputState> outputs;
    std::unordered_map<GLuint,Mapping> ranges;
    std::unordered_map<GLsync,std::unique_ptr<unsigned char>> fences;
};
struct Attr {
    GLuint vbo=0;GLint size=4;GLenum type=GL_FLOAT;GLboolean normalized=0;
    GLsizei stride=0; const void* offset=nullptr; bool enabled=false,defined=false,integer=false;
    bool same(const Attr& b)const{
        return defined==b.defined&&vbo==b.vbo&&size==b.size&&type==b.type&&normalized==b.normalized&&stride==b.stride&&offset==b.offset;
    }
};
struct Vao {
    GLuint element=0;
    bool created=false;
    std::array<Attr,16> a{};
};
struct State{
    Surface68 surface68;
    bool retired68=false;
    std::unordered_map<GLint,GLuint> bound2D68;
    UINT testProfile=0;
    Extra64 ex;
    HGLRC rc=nullptr;int pixel=0;
    bool nativeProfile=false,pbo=false,nativeRange=false,nativeSync=false,nativeVao=false,nativeFbo=false;
    int minorVersion=0,maxDraw=1;
    PFNGLMAPBUFFERPROC mapFn=nullptr;
    PFNGLUNMAPBUFFERPROC unmapFn=nullptr;
    PFNGLGETBUFFERPOINTERVPROC pointerFn=nullptr;
    PFNGLGETBUFFERPARAMETERIVPROC parameterFn=nullptr;
    PFNGLBUFFERDATAPROC dataFn=nullptr;
    PFNGLLINKPROGRAMPROC linkFn=nullptr;
    PFNGLGETPROGRAMIVPROC programFn=nullptr;
    PFNGLGETATTACHEDSHADERSPROC attachedFn=nullptr;
    PFNGLCOMPILESHADERPROC compileFn=nullptr;
    PFNGLISPROGRAMPROC isProgram=nullptr;
    GLenum error=GL_NO_ERROR;
    LabStats stats{};
    std::shared_ptr<Shared> group;
    std::unordered_map<std::string,PROC> funcs;
    std::string lookupScratch;
    struct Hot112{char name[48];PROC proc;};
    Hot112 hot112[128]{};
    std::unordered_map<int,std::string> wglLists83;
    std::vector<std::string> extensionNames;
    std::unordered_map<std::string,glsl::Result> cache;
    size_t cacheBytes=0;
    std::unordered_map<GLuint,Vao> vaos;
    std::vector<unsigned char> indexScratch;
    std::vector<GLuint> wideScratch;
    GLuint vao=0,next=1,array=0;int count=0;
    Vao* bound=nullptr;
    PFNGLBINDBUFFERPROC bindBuffer=nullptr;
    PFNGLDELETEBUFFERSPROC deleteBuffers=nullptr;
    PFNGLVERTEXATTRIBPOINTERPROC pointer=nullptr;
    PFNGLENABLEVERTEXATTRIBARRAYPROC enable=nullptr;
    PFNGLDISABLEVERTEXATTRIBARRAYPROC disable=nullptr;
    PFNGLCREATESHADERPROC createShader=nullptr;
    PFNGLSHADERSOURCEPROC shaderSource=nullptr;
    PFNGLGETSHADERIVPROC getShaderiv=nullptr;
    PFNGLGETSHADERSOURCEPROC getSource=nullptr;
    PFNGLGETSHADERINFOLOGPROC getLog=nullptr;
    PFNGLDELETESHADERPROC deleteShader=nullptr;
    PFNGLISSHADERPROC isShader=nullptr;
    PFNGLDELETEPROGRAMPROC deleteProgram=nullptr;
    PFNGLDETACHSHADERPROC detachShader=nullptr;
    PROC lookup(const char* n){++stats.lookups;return raw(n);}
    void err(GLenum e){if(!error)error=e;}
    bool setup(){
        stats.size=sizeof stats;
        wcscpy(stats.systemDLL,systemPath);
        auto renderer=(const char*)REAL(glGetString)(GL_RENDERER);
        auto version=(const char*)REAL(glGetString)(GL_VERSION);
        auto vendor=(const char*)REAL(glGetString)(GL_VENDOR);
        if(!renderer||!version||!vendor||strstr(renderer,"GDI Generic")||strstr(renderer,"llvmpipe")||
           strstr(renderer,"Software")||strstr(renderer,"softpipe")||strstr(renderer,"Mesa")||
           strstr(version,"Mesa")||strstr(vendor,"Mesa"))return false;
        // Do not query the deleted GL_EXTENSIONS string in a core context.
        // Only use the system provider's own version, mask and function table.
        int major=0,minor=0;
        if(sscanf(version,"%d.%d",&major,&minor)==2&&(major>3||(major==3&&minor>=2))){
            GLint ma=0,mi=0,mask=0;
            REAL(glGetIntegerv)(GL_MAJOR_VERSION,&ma);
            REAL(glGetIntegerv)(GL_MINOR_VERSION,&mi);
            REAL(glGetIntegerv)(GL_CONTEXT_PROFILE_MASK,&mask);
            if(ma!=major||mi!=minor||!(mask&(GL_CONTEXT_CORE_PROFILE_BIT|GL_CONTEXT_COMPATIBILITY_PROFILE_BIT)))return false;
            if(!raw("glGetStringi")||!raw("glCreateShader")||!raw("glBindVertexArray")||!raw("glFenceSync"))return false;
            nativeProfile=true;
            return true;
        }
        if(major==3&&minor<2){
            // Genuine 3.0 or 3.1 contexts already own their dispatch tables.
            nativeProfile=true;return true;
        }
        if(major!=2||minor<0||minor>1)return false;
        minorVersion=minor;
        auto extensions=(const char*)REAL(glGetString)(GL_EXTENSIONS);
        if(!renderer||!version||!extensions)return false;
        snprintf(stats.renderer,sizeof stats.renderer,"%s",renderer);

        std::string exts=std::string(" ")+extensions+" ";
        std::istringstream extList(extensions);
        for(std::string word;extList>>word;)extensionNames.push_back(word);
        auto ext=[&](std::string n){return exts.find(" "+n+" ")!=std::string::npos;};
#define LOAD(member,name) if(!(member=(decltype(member))lookup(#name)))return false;
        LOAD(bindBuffer,glBindBuffer) LOAD(deleteBuffers,glDeleteBuffers)
        LOAD(pointer,glVertexAttribPointer) LOAD(enable,glEnableVertexAttribArray) LOAD(disable,glDisableVertexAttribArray)
        LOAD(createShader,glCreateShader) LOAD(shaderSource,glShaderSource) LOAD(getShaderiv,glGetShaderiv)
        LOAD(getSource,glGetShaderSource) LOAD(getLog,glGetShaderInfoLog) LOAD(deleteShader,glDeleteShader)
        LOAD(isShader,glIsShader) LOAD(deleteProgram,glDeleteProgram) LOAD(detachShader,glDetachShader)
        LOAD(mapFn,glMapBuffer) LOAD(unmapFn,glUnmapBuffer) LOAD(dataFn,glBufferData)
        LOAD(pointerFn,glGetBufferPointerv) LOAD(parameterFn,glGetBufferParameteriv)
        LOAD(linkFn,glLinkProgram) LOAD(programFn,glGetProgramiv) LOAD(attachedFn,glGetAttachedShaders)
        LOAD(compileFn,glCompileShader) LOAD(isProgram,glIsProgram)
#undef LOAD
        REAL(glGetIntegerv)(GL_MAX_DRAW_BUFFERS,&maxDraw);
        pbo=minor>=1||ext("GL_ARB_pixel_buffer_object");
        auto feature=[&](const char* extension,std::initializer_list<const char*> commands){
            if(!ext(extension))return false;
            for(auto name:commands)if(!lookup(name))return false;
            for(auto name:commands)funcs[name]=lookup(name);
            return true;
        };
        nativeSync=feature("GL_ARB_sync",{"glFenceSync","glIsSync","glDeleteSync","glGetSynciv","glClientWaitSync","glWaitSync","glGetInteger64v"});
        nativeRange=feature("GL_ARB_map_buffer_range",{"glMapBufferRange","glFlushMappedBufferRange"});
        nativeVao=feature("GL_ARB_vertex_array_object",{"glGenVertexArrays","glBindVertexArray","glDeleteVertexArrays","glIsVertexArray"});
        nativeFbo=feature("GL_ARB_framebuffer_object",{"glIsRenderbuffer","glBindRenderbuffer","glDeleteRenderbuffers","glGenRenderbuffers","glRenderbufferStorage","glGetRenderbufferParameteriv","glIsFramebuffer","glBindFramebuffer","glDeleteFramebuffers","glGenFramebuffers","glCheckFramebufferStatus","glFramebufferTexture1D","glFramebufferTexture2D","glFramebufferTexture3D","glFramebufferRenderbuffer","glGetFramebufferAttachmentParameteriv","glGenerateMipmap","glBlitFramebuffer","glRenderbufferStorageMultisample","glFramebufferTextureLayer"});
        feature("GL_ARB_copy_buffer",{"glCopyBufferSubData"});
        feature("GL_ARB_draw_elements_base_vertex",{"glDrawElementsBaseVertex","glDrawRangeElementsBaseVertex","glMultiDrawElementsBaseVertex","glDrawElementsInstancedBaseVertex"});
        feature("GL_ARB_uniform_buffer_object",{"glGetUniformIndices","glGetActiveUniformsiv","glGetActiveUniformName","glGetUniformBlockIndex","glGetActiveUniformBlockiv","glGetActiveUniformBlockName","glUniformBlockBinding","glBindBufferBase","glBindBufferRange","glGetIntegeri_v"});
        feature("GL_ARB_texture_multisample",{"glGetMultisamplefv","glTexImage2DMultisample","glTexImage3DMultisample","glSampleMaski"});
        feature("GL_ARB_provoking_vertex",{"glProvokingVertex"});
        feature("GL_ARB_geometry_shader4",{"glFramebufferTexture"});
        if(nativeFbo)stats.framebuffer=1;
        auto add=[&](const char* n,const char* suf){
            std::string alias=std::string(n)+suf;
            PROC p=lookup(alias.c_str());
            if(!p)return false;
            funcs[alias]=p; funcs[n]=p;return true;
        };
        if(ext("GL_ARB_draw_instanced")){
            stats.instancing=add("glDrawArraysInstanced","ARB")&&add("glDrawElementsInstanced","ARB");
        }
        if(ext("GL_ARB_color_buffer_float"))add("glClampColor","ARB");
        if(ext("GL_EXT_framebuffer_blit")&&!nativeFbo)add("glBlitFramebuffer","EXT");
        if(ext("GL_EXT_framebuffer_multisample")&&!nativeFbo)add("glRenderbufferStorageMultisample","EXT");
        if(ext("GL_EXT_texture_array")&&!nativeFbo)add("glFramebufferTextureLayer","EXT");
        if(ext("GL_ARB_texture_buffer_object"))add("glTexBuffer","ARB");
        if(ext("GL_EXT_texture_integer"))for(auto n:{"glTexParameterIiv","glTexParameterIuiv","glGetTexParameterIiv","glGetTexParameterIuiv"})add(n,"EXT");
        if(ext("GL_NV_conditional_render")){
            add("glBeginConditionalRender","NV");add("glEndConditionalRender","NV");
        }
        if(!nativeFbo&&ext("GL_EXT_framebuffer_object")){
            stats.framebuffer=1;
            for(const char* n:{"glIsRenderbuffer","glBindRenderbuffer","glDeleteRenderbuffers","glGenRenderbuffers","glRenderbufferStorage","glGetRenderbufferParameteriv","glIsFramebuffer","glBindFramebuffer","glDeleteFramebuffers","glGenFramebuffers","glCheckFramebufferStatus","glFramebufferTexture1D","glFramebufferTexture2D","glFramebufferTexture3D","glFramebufferRenderbuffer","glGetFramebufferAttachmentParameteriv","glGenerateMipmap"})
                if(!add(n,"EXT"))stats.framebuffer=0;
            // The Intel 2057 EXT path returned an incomplete RGBA8 3D slice on both architectures.
            // Keep the vendor entry point intact, but do not advertise the core alias.
            funcs.erase("glFramebufferTexture3D");
        }
        REAL(glGetIntegerv)(GL_MAX_VERTEX_ATTRIBS,&count);
        count=std::min(16,count);bound=&vaos[0];bound->created=true;
        stats.vao=count>0;
        return true;
    }
};
static thread_local State* current=nullptr;
static SRWLOCK guard=SRWLOCK_INIT;
static std::unordered_map<HGLRC,std::unique_ptr<State>> states;
static std::unordered_map<HGLRC,std::shared_ptr<Shared>> groups;
static std::unordered_map<HGLRC,UINT> labProfiles;
static unsigned serial=0;
#include "retire68.hpp"
static BOOL WINAPI inspect(LabStats* out){
    if(!current || !out || out->size!=sizeof(*out))return FALSE;
    *out=current->stats;return TRUE;
}
static void install64();
static BOOL activate(HDC d,HGLRC c){
    current=nullptr;
    if(!c)return TRUE;
    int format=GetPixelFormat(d);
    PIXELFORMATDESCRIPTOR pf={};
    if(!format||!DescribePixelFormat(d,format,sizeof pf,&pf)||(pf.dwFlags&PFD_GENERIC_FORMAT))return FALSE;
    {
        Lock l(guard);auto f=states.find(c);
        if(f!=states.end()&&f->second->pixel==format){current=f->second.get();return TRUE;}
    }
    auto state=std::make_unique<State>();
    state->rc=c;state->pixel=format;
    if(!state->setup())return FALSE;
    Lock l(guard);
    auto& group=groups[c];if(!group)group=std::make_shared<Shared>();
    state->group=group;state->stats.serial=++serial;
    if(auto it=labProfiles.find(c);it!=labProfiles.end())state->testProfile=it->second;
    auto& a=state->surface68;
    a.home=a.logical=d;a.origin=WindowFromDC(d);
    auto vendor=reinterpret_cast<const char*>(REAL(glGetString)(GL_VENDOR));
    a.enabled=a.origin&&!state->nativeProfile&&vendor&&strstr(vendor,"Intel")!=nullptr;
    current=state.get();states[c]=std::move(state);if(!current->nativeProfile)install64();return TRUE;
}
static void releaseSpare65(){
    auto& s=current->ex;
    s.idleD24S8.reset();
    if(s.freeStencil.empty())return;
    auto del=(PFNGLDELETERENDERBUFFERSPROC)current->funcs.at("glDeleteRenderbuffersEXT");
    for(auto& p:s.freeStencil)del(1,&p.id);
    s.freeStencil.clear();
}
static BOOL WINAPI invokeMakeCurrent127(HDC d,HGLRC c);
extern "C" BOOL WINAPI hook_wglMakeCurrent(HDC d,HGLRC c){
    auto value=invokeMakeCurrent127(d,c);
    if(!value&&c){
        // Win32 releases the thread's binding on failed wglMakeCurrent.
        // Local validation may have rejected before the ICD ran; surface
        // selection may instead fail after the ICD bound the new context.
        DWORD error=GetLastError();
        if(current||dxAttached82()){
            const BOOL released=invokeMakeCurrent127(nullptr,nullptr);
            if(traceOn65)trace65("wgl-cleanup","failed-bind",int(released),int(error),released?0:int(GetLastError()));
        }
        SetLastError(error);
    }
    if(traceOn65)trace65("wgl-result","wglMakeCurrent",int(value),value?0:int(GetLastError()));
    return value;
}
static BOOL WINAPI invokeMakeCurrent127(HDC d,HGLRC c){
    if(!glSlots[id_wglMakeCurrent])warm(id_wglMakeCurrent);
    if(traceOn65)trace65("make-current",c?"bind":"release");
    if(dxForced82)return dxCurrent(d,c);
    if(ownsEngine82(c)){
        // The ICD must release its current context on this thread before the
        // translated one can be bound. Other threads keep their own backend.
        if(current&&!hook_wglMakeCurrent(nullptr,nullptr))return FALSE;
        return dxCurrent(d,c);
    }
    if(dxAttached82()){
        if(!dxCurrent(nullptr,nullptr))return FALSE;
        if(!c)return TRUE;
    }
    // Old Intel x64 requires pbuffer destruction with the provider bound.
    // The spare has no app-visible contents and can be retired on switches.
    HDC physical=d;
    if(c){
        Lock l(guard);auto st=states.find(c);
        if(st!=states.end()){
            if(st->second->retired68){SetLastError(ERROR_INVALID_HANDLE);return FALSE;}
            auto& a=st->second->surface68;
            if(a.enabled){
                if(!WindowFromDC(d)||GetPixelFormat(d)!=st->second->pixel){SetLastError(ERROR_INVALID_PIXEL_FORMAT);return FALSE;}
                physical=a.home;
            }
        }
    }
    if(current&&current->rc!=c)releaseSpare65();
    if(!REAL(wglMakeCurrent)(physical,c)){
        DWORD error=GetLastError();
        if(!REAL(wglGetCurrentContext)())current=nullptr;
        SetLastError(error);return FALSE;
    }
    if(activate(physical,c)){
        if(current&&current->surface68.enabled){
            if(!select68(current->surface68,d))return FALSE;
            Lock lock(guard);collect68(*current);
        }
        if(traceOn65)trace65("current",c?reinterpret_cast<const char*>(REAL(glGetString)(GL_VERSION)):"detached");
        return TRUE;
    }
    REAL(wglMakeCurrent)(nullptr,nullptr);
    SetLastError(ERROR_NOT_SUPPORTED);return FALSE;
}
static BOOL WINAPI makeRead(HDC d,HDC r,HGLRC c){
    using F=BOOL(WINAPI*)(HDC,HDC,HGLRC);
    auto make=(F)raw("wglMakeContextCurrentARB");
    if(current&&current->rc!=c)releaseSpare65();
    if(!make||!make(d,r,c))return FALSE;
    if(activate(d,c))return TRUE;
    REAL(wglMakeCurrent)(nullptr,nullptr);SetLastError(ERROR_NOT_SUPPORTED);return FALSE;
}
static BOOL WINAPI invokeDeleteContext127(HGLRC c);
extern "C" BOOL WINAPI hook_wglDeleteContext(HGLRC c){
    auto value=invokeDeleteContext127(c);
    if(traceOn65)trace65("wgl-result","wglDeleteContext",int(value),value?0:int(GetLastError()));
    return value;
}
static BOOL WINAPI invokeDeleteContext127(HGLRC c){
    if(ownsEngine82(c))return dxDrop(c);
    if(current&&current->rc==c)releaseSpare65();
    {
        Lock lock(guard);auto it=states.find(c);
        if(it!=states.end()){
            auto& s=*it->second;
            if(s.retired68){SetLastError(ERROR_INVALID_HANDLE);return FALSE;}
            if(s.surface68.enabled&&pending68(s.group.get(),c)){
                if(current==&s){if(!REAL(wglMakeCurrent)(nullptr,nullptr))return FALSE;current=nullptr;}
                s.retired68=true;s.bound2D68.clear();
                if(current&&current->group==s.group)collect68(*current);
                return TRUE;
            }
        }
    }
    if(!REAL(wglDeleteContext)(c))return FALSE;
    Lock l(guard);
    if(current&&current->rc==c)current=nullptr;
    states.erase(c);groups.erase(c);labProfiles.erase(c);return TRUE;
}
static BOOL WINAPI invokeShareLists127(HGLRC a,HGLRC b);
extern "C" BOOL WINAPI hook_wglShareLists(HGLRC a,HGLRC b){
    auto value=invokeShareLists127(a,b);
    if(traceOn65)trace65("wgl-result","wglShareLists",int(value),value?0:int(GetLastError()));
    return value;
}
static BOOL WINAPI invokeShareLists127(HGLRC a,HGLRC b){
    bool engineA=ownsEngine82(a),engineB=ownsEngine82(b);
    if(engineA!=engineB){SetLastError(ERROR_INVALID_OPERATION);return FALSE;}
    if(engineA)return dxShare(a,b);
    if(!REAL(wglShareLists)(a,b))return FALSE;
    Lock l(guard);
    if(!groups[a])groups[a]=std::make_shared<Shared>();
    auto old=groups[b];groups[b]=groups[a];
    if(old)for(auto& e:groups)if(e.second==old)e.second=groups[a];
    for(auto& e:states)e.second->group=groups[e.first];
    return TRUE;
}
extern "C" GLenum APIENTRY hook_glGetError(){
    if(dxMode)return dxError();
    if(current&&current->error){GLenum e=current->error;current->error=0;return e;}
    return REAL(glGetError)();
}
static bool query64(GLenum,GLint*);
extern "C" void APIENTRY hook_glGetIntegerv(GLenum n,GLint* out){
    if(dxMode){dxInt(n,out);return;}
    if(current&&!current->nativeProfile&&query64(n,out))return;
    if(current&&!current->nativeProfile&&n==GL_NUM_EXTENSIONS){*out=(GLint)current->extensionNames.size();return;}
    if(current&&!current->nativeProfile&&!current->nativeVao&&n==GL_VERTEX_ARRAY_BINDING){*out=current->vao;return;}
    if(current&&!current->nativeProfile&&!current->nativeSync&&n==GL_MAX_SERVER_WAIT_TIMEOUT){*out=0;return;}
    REAL(glGetIntegerv)(n,out);
}
static const GLubyte* APIENTRY extName(GLenum n,GLuint index){
    if(!current)return nullptr;
    if(n!=GL_EXTENSIONS)current->err(GL_INVALID_ENUM);
    else if(index>=current->extensionNames.size())current->err(GL_INVALID_VALUE);
    else return reinterpret_cast<const GLubyte*>(current->extensionNames[index].c_str());
    return nullptr;
}
