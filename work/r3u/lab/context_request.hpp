#pragma once
#include "profile92.hpp"
// Never feed the wrapper's own WGL capabilities back into the ICD.
static PROC driverProfileCreator(HDC dc){
    if(!current||dxMode)return nullptr;
    using Names=const char*(WINAPI*)(HDC);
    auto read=reinterpret_cast<Names>(raw("wglGetExtensionsStringARB"));
    const char* list=read?read(dc):nullptr;
    if(!list){
        using GlobalNames=const char*(WINAPI*)();
        auto fallback=reinterpret_cast<GlobalNames>(raw("wglGetExtensionsStringEXT"));
        if(fallback)list=fallback();
    }
    if(!list)return nullptr;
    auto contains=[list](const char* name){
        const size_t n=strlen(name);
        for(auto p=list;(p=strstr(p,name));p+=n)
            if((p==list||p[-1]==' ')&&(!p[n]||p[n]==' '))return true;
        return false;
    };
    if(!contains("WGL_ARB_create_context")||!contains("WGL_ARB_create_context_profile"))return nullptr;
    return raw("wglCreateContextAttribsARB");
}
static HGLRC createOnDriver(HDC dc,HGLRC share,const int* pairs,bool internal=false,bool engine=false){
    auto reject=[internal](DWORD code,int line=__builtin_LINE())->HGLRC{
        if(traceOn65){
            site125("wgl-reject",__FILE__,"createOnDriver",line,code,internal);
            trace65("reject","WGL",code);
        }
        SetLastError(code);return nullptr;
    };
    // WindowFromDC also returns NULL for a valid memory DC. Validate the
    // handle separately from its pixel format on the public WGL path.
    if(internal){
        if(!dc||!WindowFromDC(dc))return reject(ERROR_INVALID_HANDLE);
    }else{
        DWORD type=dc?GetObjectType(dc):0;
        if(type!=OBJ_DC&&type!=OBJ_MEMDC)return reject(ERROR_DC_NOT_FOUND);
    }
    if(!GetPixelFormat(dc))return reject(ERROR_INVALID_PIXEL_FORMAT);
    int major=1,minor=0,flags=0,profile=1,plane=0;
    // ARB_create_context: a repeated attribute takes its final value.
    if(pairs)for(size_t i=0;pairs[i];i+=2){
        const int v=pairs[i+1];
        if(traceOn65&&!internal)trace65("attrib","WGL",int(i/2),pairs[i],v);
        switch(pairs[i]){
        case 0x2091:major=v;break;
        case 0x2092:minor=v;break;
        case 0x2093:plane=v;break;
        case 0x2094:flags=v;break;
        case 0x9126:profile=v;break;
        default:return reject(ERROR_INVALID_PARAMETER);
        }
    }
    if(traceOn65)trace65("request",internal?"private":"WGL",major,minor,profile);
    if(major<1||minor<0)return reject(0x2095);
    if(flags&~3)return reject(ERROR_INVALID_PARAMETER);
    if((major>3||(major==3&&minor>=2))&&profile!=1&&profile!=2)return reject(0x2096);
    // Resolve native first on public requests. The translated candidate
    // belongs to the engine, independent of the bootstrap ICD's GL version.
    auto candidate=gl32profile::select(major,minor,profile);
    if(!internal&&(major>3||(major==3&&minor>=2))){
        auto native=driverProfileCreator(dc);
        if(traceOn65)trace65("route",native?"ICD-profile":dxMode?"engine":"ICD-profile-unavailable",major,minor,profile);
        if(native){
            using Creator=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
            return reinterpret_cast<Creator>(native)(dc,share,pairs);
        }
        if(!candidate)return reject(0x2095);
        engine=true;
    }
    if(internal||engine){
        if(plane)return reject(ERROR_INVALID_PIXEL_FORMAT);
        if(!candidate)return reject(0x2095);
        if(engine||dxMode){
            if(traceOn65)trace65("engine-contract",candidate->version,major,minor,profile);
            if(!internal&&candidate->status!=gl32profile::Status::Conformant){
                if(traceOn65)trace65("decision","profile-not-qualified",profile,flags,0x2095);
                return reject(0x2095);
            }
        }
        if(flags&&(!(engine||dxMode)||((flags&2)&&profile!=1)))return reject(ERROR_NOT_SUPPORTED);
        PIXELFORMATDESCRIPTOR pf{};
        if(!DescribePixelFormat(dc,GetPixelFormat(dc),sizeof pf,&pf)||
           !(pf.dwFlags&PFD_SUPPORT_OPENGL)||pf.iPixelType!=PFD_TYPE_RGBA||
           (pf.dwFlags&PFD_GENERIC_FORMAT))return reject(ERROR_INVALID_PIXEL_FORMAT);
        if(engine||dxMode){
            // The original private diagnostic API accepts D3D handles only.
            // A handle from another backend is a sharing-domain error in the
            // new mixed creator. Preserve the old invalid-handle contract.
            if(share&&!dxOwns82(share))return reject(engine?ERROR_INVALID_OPERATION:ERROR_INVALID_HANDLE);
            auto rc=newEngine82(dc);
            if(!rc)return nullptr;
            if(dxProfile(rc,profile,flags)&&(!share||dxShare(share,rc))){
                if(traceOn65)trace65("decision",internal?"engine-internal":"engine-public",profile,flags,!!share);
                return rc;
            }
            DWORD code=GetLastError();dxDrop(rc);return reject(code);
        }
        if(share&&ownsEngine82(share))return reject(ERROR_INVALID_OPERATION);
        auto rc=REAL(wglCreateContext)(dc);
        if(!rc)return nullptr;
        if(share&&!hook_wglShareLists(share,rc)){
            auto code=GetLastError();hook_wglDeleteContext(rc);return reject(code);
        }
        Lock lock(guard);labProfiles.emplace(rc,profile);
        return rc;
    }
    if(major==3&&minor>=0&&minor<2&&!dxMode&&current){
        if(auto native=raw("wglCreateContextAttribsARB")){
            using Creator=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
            return reinterpret_cast<Creator>(native)(dc,share,pairs);
        }
        return reject(0x2095);
    }
    if(major<1||major>2||minor<0||minor>(major==1?5:1)||(flags&2)||dxMode)return reject(0x2095);
    if(!current)return reject(ERROR_INVALID_HANDLE);
    if(share&&ownsEngine82(share))return reject(ERROR_INVALID_OPERATION);
    if(auto native=raw("wglCreateContextAttribsARB")){
        using Creator=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
        auto rc=((Creator)native)(dc,share,pairs);
        if(rc&&share){Lock lock(guard);auto& group=groups[share];if(!group)group=std::make_shared<Shared>();groups[rc]=group;}
        return rc;
    }
    if(major==2&&minor>current->minorVersion)return reject(0x2095);
    PIXELFORMATDESCRIPTOR desc{};
    if(!DescribePixelFormat(dc,GetPixelFormat(dc),sizeof desc,&desc)||(desc.dwFlags&PFD_GENERIC_FORMAT))return reject(ERROR_INVALID_PIXEL_FORMAT);
    if(flags&1)return reject(ERROR_INVALID_PIXEL_FORMAT);
    if(plane){
        LAYERPLANEDESCRIPTOR layer{};
        if(!REAL(wglDescribeLayerPlane)(dc,GetPixelFormat(dc),plane,sizeof layer,&layer)||
           !(layer.dwFlags&LPD_SUPPORT_OPENGL))return reject(ERROR_INVALID_PIXEL_FORMAT);
    }
    auto rc=plane?REAL(wglCreateLayerContext)(dc,plane):REAL(wglCreateContext)(dc);
    if(rc&&share&&!hook_wglShareLists(share,rc)){
        hook_wglDeleteContext(rc);return reject(ERROR_INVALID_OPERATION);
    }
    return rc;
}
// Experimental dispatch policy only. The returned RC retains its real ICD
// version and extension set. Never called by the public WGL entry.
static HGLRC WINAPI labCreateTranslated(HDC dc,HGLRC share,const int* pairs){
    return createOnDriver(dc,share,pairs,true);
}
static HGLRC WINAPI labCreateEngine82(HDC dc,HGLRC share,const int* pairs){
    return createOnDriver(dc,share,pairs,true,true);
}
// WGL_ARB_create_context, "Dependencies on OpenGL 3.2": the creation
// and profile-selection APIs are independent of the highest GL version.
// Only offer them on an initialized hardware ICD where we implement actual
// version-compatible allocation, resource sharing and profile validation.
// Preserve every provider extension and leave the experimental backend alone.
static const char* contextNames83(HDC dc,bool global){
    if(dxMode&&dxAttached82()){
        if(global)return reinterpret_cast<const char*(WINAPI*)()>(dxProc("wglGetExtensionsStringEXT"))();
        return reinterpret_cast<const char*(WINAPI*)(HDC)>(dxProc("wglGetExtensionsStringARB"))(dc);
    }
    if(!current||current->nativeProfile||dxMode)return nullptr;
    int fmt=global?0:GetPixelFormat(dc);
    if(!global&&(!fmt||fmt!=current->pixel))return nullptr;
    auto& lists=current->wglLists83;
    if(auto old=lists.find(fmt);old!=lists.end())return old->second.c_str();
    using Local=const char*(WINAPI*)(HDC);
    using Global=const char*(WINAPI*)();
    const char* supplied=nullptr;
    if(global){
        auto get=reinterpret_cast<Global>(raw("wglGetExtensionsStringEXT"));
        if(get)supplied=get();
    }else{
        auto get=reinterpret_cast<Local>(raw("wglGetExtensionsStringARB"));
        if(get)supplied=get(dc);
    }
    if(!supplied)return nullptr;
    std::string result=supplied;
    for(const char* name:{"WGL_ARB_create_context","WGL_ARB_create_context_profile"}){
        std::string field=std::string(" ")+name+" ";
        if((" "+result+" ").find(field)==std::string::npos){
            if(!result.empty()&&result.back()!=' ')result+=' ';
            result+=name;
        }
    }
    return lists.emplace(fmt,std::move(result)).first->second.c_str();
}
static const char* WINAPI localNames83(HDC dc){return contextNames83(dc,false);}
static const char* WINAPI globalNames83(){return contextNames83(nullptr,true);}
// Some clients release their bootstrap context before calling the cached
// creator. Reacquire the actual ICD for this pixel format without publishing
// the temporary HGLRC. Never substitute a legacy context for a strict request.
static HGLRC createAttributesImpl88(HDC dc,HGLRC share,const int* pairs){
    if(current||dxMode||!dc||!WindowFromDC(dc)||!GetPixelFormat(dc))
        return createOnDriver(dc,share,pairs);
    if(REAL(wglGetCurrentContext)()){SetLastError(ERROR_INVALID_HANDLE);return nullptr;}
    auto bootstrap=REAL(wglCreateContext)(dc);
    if(!bootstrap)return nullptr;
    if(!hook_wglMakeCurrent(dc,bootstrap)){
        auto err=GetLastError();hook_wglDeleteContext(bootstrap);SetLastError(err);return nullptr;
    }
    if(traceOn65)trace65("decision","temporary-ICD-bound",GetPixelFormat(dc),!!current,0);
    auto result=createOnDriver(dc,share,pairs);
    auto err=GetLastError();
    BOOL detached=hook_wglMakeCurrent(nullptr,nullptr);
    BOOL released=hook_wglDeleteContext(bootstrap);
    if(!detached||!released){
        auto cleanup=GetLastError();
        if(result)hook_wglDeleteContext(result);
        SetLastError(cleanup?cleanup:ERROR_INVALID_HANDLE);return nullptr;
    }
    SetLastError(result?ERROR_SUCCESS:err);return result;
}
// Log the exact returned entry, including a cached call after bootstrap
// teardown. Keep diagnostics off the normal path and preserve thread errors.
static HGLRC WINAPI createAttributes(HDC dc,HGLRC share,const int* pairs){
    if(!traceOn65)return createAttributesImpl88(dc,share,pairs);
    DWORD before=GetLastError();
    HMODULE owner=nullptr;
    char path[1024]{},info[100]{};
    auto entry=reinterpret_cast<const char*>(&createAttributes);
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,entry,&owner);
    DWORD len=owner?GetModuleFileNameA(owner,path,sizeof path):0;
    snprintf(info,sizeof info,"entry=%p local=%d current=%d engine=%d share=%d",entry,owner==localDll,!!current,!!dxMode,!!share);
    trace65("create-begin",info);
    for(DWORD n=0;n<len;n+=100)trace65("entry-owner",path+n,n,len);
    PIXELFORMATDESCRIPTOR pf{};
    int fmt=dc?GetPixelFormat(dc):0;
    if(fmt)DescribePixelFormat(dc,fmt,sizeof pf,&pf);
    snprintf(info,sizeof info,"fmt=%d flags=%08lx type=%u rgba=%u/%u/%u/%u depth=%u stencil=%u",fmt,pf.dwFlags,pf.iPixelType,
        pf.cRedBits,pf.cGreenBits,pf.cBlueBits,pf.cAlphaBits,pf.cDepthBits,pf.cStencilBits);
    trace65("pixel",info);
    SetLastError(before);
    HGLRC rc=createAttributesImpl88(dc,share,pairs);
    DWORD error=GetLastError();
    snprintf(info,sizeof info,"ok=%d GetLastError=0x%08lX",!!rc,error);
    trace65("create-end",info);
    SetLastError(error);
    return rc;
}

// GLFW can store bootstrap WGL entry points before changing backend.
// Resolve the provider on invocation, including after a thread hand-off.
static PROC swapProvider110(const char* name){
    if(dxMode&&dxAttached82())return dxProc(name);
    if(current&&!dxMode)return raw(name);
    SetLastError(ERROR_DC_NOT_FOUND);return nullptr;
}
static BOOL WINAPI setSwap110(int n){
    auto fn=reinterpret_cast<BOOL(WINAPI*)(int)>(swapProvider110("wglSwapIntervalEXT"));
    return fn?fn(n):FALSE;
}
static int WINAPI getSwap110(){
    auto fn=reinterpret_cast<int(WINAPI*)()>(swapProvider110("wglGetSwapIntervalEXT"));
    return fn?fn():0;
}
