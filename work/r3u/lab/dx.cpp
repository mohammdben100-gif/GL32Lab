#include "dx_context.hpp"
#include "../offline/d24s8.hpp"
#include "dx_four.hpp"
#include "dx_buffers.hpp"
#include "dx_targets.hpp"
#include "dx_state.hpp"
#include "dx_translate.hpp"
#include "dx_samples.hpp"
#include "dx_blocks.hpp"
#include "dx_more.hpp"
#include "dx_program.hpp"
#include "dx_components.hpp"
#include "dx_values.hpp"
#include "dx_texture3.hpp"
#include "dx_pipeline.hpp"
#include "dx_primitives.hpp"
#include "dx_draw.hpp"
#include "dx_legacy.hpp"
#include "dx_legacy_types.hpp"
#include "dx_oldtex.hpp"
#include "dx_vectors4.hpp"
#include "dx_light4.hpp"
#include "dx_client4.hpp"
#include "dx_curves4.hpp"
#include "dx_pixels4.hpp"
#include "dx_names4.hpp"
#include "dx_unpack140.hpp"
bool dxForced82=false;
bool dxAttached82(){return gpu::c!=nullptr;}
bool expandIntelGLSL(const std::string& src,std::string& result,std::string& log){
    bool compatibility=false;
    return gpu::preprocess(src,result,log,compatibility);
}
namespace gpu {
struct Entry{const char* name;PROC fn;};
template<auto Fn> inline constexpr bool compatibilityOnly=false;
#include "removed.inc"
template<auto Fn>struct Checked;
template<class R,class... A,R(APIENTRY *Fn)(A...)>struct Checked<Fn>{
    static R APIENTRY call(A... args){
        if(!c){fail();if constexpr(!std::is_void_v<R>)return R{};else return;}
        if constexpr(compatibilityOnly<Fn>){
            if(c->testProfile==1){fail();if constexpr(!std::is_void_v<R>)return R{};else return;}
        }
        GroupLock67 lock(*c->group);c->select();
        return Fn(args...);
    }
};
#include "routes.inc"
#include "observe127.hpp"
#include "typed.inc"
#include "typed11.inc"
#include "abi.inc"
static SRWLOCK guard=SRWLOCK_INIT;
static std::unordered_map<HGLRC,std::unique_ptr<Context>> contexts;
struct Exclusive{Exclusive(){AcquireSRWLockExclusive(&guard);}~Exclusive(){ReleaseSRWLockExclusive(&guard);}};
static HGLRC WINAPI create(HDC dc){
    if(!WindowFromDC(dc)){SetLastError(ERROR_INVALID_HANDLE);return nullptr;}
    if(!GetPixelFormat(dc)){SetLastError(ERROR_INVALID_PIXEL_FORMAT);return nullptr;}
    Exclusive lock;auto ctx=std::make_unique<Context>();ctx->window=WindowFromDC(dc);ctx->dc=dc;
    ctx->pixel=GetPixelFormat(dc);auto id=reinterpret_cast<HGLRC>(ctx->handle.get());contexts[id]=std::move(ctx);return id;
}
static BOOL WINAPI setInterval(int v){
    if(!c){SetLastError(ERROR_DC_NOT_FOUND);return FALSE;}
    if(v<0){SetLastError(ERROR_INVALID_DATA);return FALSE;}
    return SetPropW(c->window,intervalKey110,reinterpret_cast<HANDLE>(UINT_PTR(std::min(4,v)+1)));
}
static int WINAPI getInterval(){
    if(!c){SetLastError(ERROR_DC_NOT_FOUND);return 0;}
    return int(interval110(c->window));
}
static const char* WINAPI extString(){return c?"WGL_ARB_extensions_string WGL_EXT_extensions_string WGL_EXT_swap_control":nullptr;}
static const char* WINAPI extDC(HDC dc){return c&&c->dc==dc?extString():nullptr;}
static HGLRC WINAPI active(){return c?reinterpret_cast<HGLRC>(c->handle.get()):nullptr;}
static HDC WINAPI activeDC(){return c?c->dc:nullptr;}
// Internal conformance tests can restrict a newly allocated experimental
// context once, before first use. This API cannot create a WGL context.
static BOOL configure125(HGLRC handle,UINT profile,UINT flags){
    if(profile!=1&&profile!=2){SetLastError(0x2096);return FALSE;}
    if((flags&~3u)||(profile!=1&&(flags&2))){SetLastError(ERROR_NOT_SUPPORTED);return FALSE;}
    Exclusive lock;
    auto it=contexts.find(handle);
    if(it==contexts.end()){SetLastError(ERROR_INVALID_HANDLE);return FALSE;}
    auto& target=*it->second;
    if(target.dev||target.owner||target.testProfile){SetLastError(ERROR_BUSY);return FALSE;}
    target.testProfile=profile;
    target.requestedFlags125=flags;
    return TRUE;
}
static BOOL WINAPI constrainForTest(HGLRC handle,UINT profile){return configure125(handle,profile,0);}
}
void dxInit(HMODULE mod,const char*const* names,FARPROC* array,size_t count){
    using namespace gpu;
    wchar_t name[MAX_PATH]={};
    DWORD len=GetModuleFileNameW(mod,name,MAX_PATH);if(!len||len>=MAX_PATH-32)return;
    wchar_t* last=wcsrchr(name,L'\\');if(!last)return;
    wcscpy(last+1,L"GL32-D3D11.enable");
    dxForced82=GetFileAttributesW(name)!=INVALID_FILE_ATTRIBUTES;
    wcscpy(last+1,L"GL32-SSAA4.enable");
    ssaa=!dxForced82||GetFileAttributesW(name)!=INVALID_FILE_ATTRIBUTES;
    auto set=[&](const char* n,PROC fn){for(size_t j=0;j<count;j++)if(!strcmp(names[j],n)){array[j]=fn;break;}};
    if(traceOn65)installTrace127();
    for(auto& entry:blocked)set(entry.name,entry.fn);
    for(auto& entry:dispatch)set(entry.name,entry.fn);
    set("wglCreateContext",(PROC)create);set("wglGetCurrentContext",(PROC)active);set("wglGetCurrentDC",(PROC)activeDC);
    set("wglSwapBuffers",(PROC)swapBuffers);
}
#include "dx_wgl67.hpp"
#ifdef GL32_TIMING138
#include "dx_timing138.hpp"
#endif
PROC dxProc(const char* name){
    using namespace gpu;
    if(!c)return nullptr;
    ++c->stat.lookups;
    if(!strcmp(name,"wglGetExtensionsStringARB"))return (PROC)extDC;
    if(!strcmp(name,"wglGetExtensionsStringEXT"))return (PROC)extString;
    if(!strcmp(name,"wglSwapIntervalEXT"))return (PROC)setInterval;
    if(!strcmp(name,"wglGetSwapIntervalEXT"))return (PROC)getInterval;
    if(!strcmp(name,"gl32LabD3DInfoV2"))return (PROC)info;
#ifdef GL32_TIMING138
    if(!strcmp(name,"gl32LabGpuTimer138"))return (PROC)time138;
#endif
    if(!strcmp(name,"gl32LabPhysicalDepthPlanes75"))return (PROC)physicalDepthPlanes75;
    if(!strcmp(name,"gl32LabConstrainForTestV1"))return (PROC)constrainForTest;
    if(c->testProfile==1&&std::binary_search(std::begin(removed),std::end(removed),name,
        [](const char* a,const char* b){return strcmp(a,b)<0;}))return nullptr;
    if(!strcmp(name,"gl32LabDrawableInfo"))return (PROC)frameInfo;
    if(!ssaa&&extra(name))return nullptr;
    // build.py sorts the generated function names. Never search blocked stubs.
    const auto* it=std::lower_bound(std::begin(dispatch),std::end(dispatch),name,
        [](const Entry& e,const char* s){return strcmp(e.name,s)<0;});
    if(it!=std::end(dispatch)&&!strcmp(it->name,name))return it->fn;
    return nullptr;
}
GLenum dxError(){using namespace gpu;auto& value=c?c->error:noContext;auto e=value;value=0;if(traceOn65)trace65("gl-return","glGetError",int(e));return e;}
void dxInt(GLenum name,GLint* o){
    unsigned before=gpu::fault127;
    if(traceOn65)trace65("gl-enter","glGetIntegerv",int(name));
    if(gpu::c){gpu::GroupLock67 lock(*gpu::c->group);gpu::stateQuery(name,o);}
    if(traceOn65)trace65(gpu::c&&before==gpu::fault127?"gl-return":"gl-error","glGetIntegerv");
}
