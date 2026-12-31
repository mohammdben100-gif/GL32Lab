#pragma once
// Called only for the affected legacy path. A rendering context never leaves its
// original native window. Transfer the actual default back buffer, preserving
// application state and leaving named FBOs alone.
struct Image68 {
    int w=0,h=0;
    std::vector<GLuint> color,depth;
    std::vector<GLubyte> stencil;
    bool resize(HDC dc){
        RECT r{};if(!GetClientRect(WindowFromDC(dc),&r)||r.right<=0||r.bottom<=0)return false;
        size_t n=size_t(r.right)*r.bottom;
        if(n>SIZE_MAX/sizeof(GLuint))return false;
        if(w==r.right&&h==r.bottom)return true;
        try {
            Image68 next; next.w=r.right;next.h=r.bottom;
            next.color.resize(n);next.depth.resize(n,~0u);next.stencil.resize(n);
            *this=std::move(next);return true;
        }catch(...){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return false;}
    }
};
struct Surface68 {
    HDC home=nullptr,logical=nullptr;
    HWND origin=nullptr;
    std::unordered_map<HWND,Image68> saved;
    bool enabled=false;
};
static bool pixels68(Image68& data,bool restore,bool withDepth,GLenum side=GL_BACK){
    using Bind=PFNGLBINDFRAMEBUFFERPROC;
    auto bind=(Bind)raw("glBindFramebufferEXT");
    auto buffer=(PFNGLBINDBUFFERPROC)raw("glBindBuffer");
    auto program=(PFNGLUSEPROGRAMPROC)raw("glUseProgram");
    auto pos=(PFNGLWINDOWPOS2IPROC)raw("glWindowPos2i");
    if(!pos||!program||!buffer||!bind)return false;
    GLint fbo=0,shader=0,pack=0,unpack=0,stack=0,limit=0;
    auto get=[&](GLenum key,GLint& n){REAL(glGetIntegerv)(key,&n);};
    get(GL_ATTRIB_STACK_DEPTH,stack);get(GL_MAX_ATTRIB_STACK_DEPTH,limit);if(stack>=limit)return false;
    get(GL_CLIENT_ATTRIB_STACK_DEPTH,stack);get(GL_MAX_CLIENT_ATTRIB_STACK_DEPTH,limit);if(stack>=limit)return false;
    get(GL_FRAMEBUFFER_BINDING,fbo);get(GL_CURRENT_PROGRAM,shader);
    get(GL_PIXEL_PACK_BUFFER_BINDING,pack);get(GL_PIXEL_UNPACK_BUFFER_BINDING,unpack);
    if(fbo)bind(GL_FRAMEBUFFER,0);
    REAL(glPushAttrib)(GL_ALL_ATTRIB_BITS);
    REAL(glPushClientAttrib)(GL_CLIENT_PIXEL_STORE_BIT);
    if(shader)program(0);
    if(pack)buffer(GL_PIXEL_PACK_BUFFER,0);
    if(unpack)buffer(GL_PIXEL_UNPACK_BUFFER,0);
    for(auto key:{GL_PACK_ROW_LENGTH,GL_UNPACK_ROW_LENGTH,GL_PACK_SKIP_ROWS,GL_UNPACK_SKIP_ROWS,GL_PACK_SKIP_PIXELS,GL_UNPACK_SKIP_PIXELS,GL_PACK_SWAP_BYTES,GL_UNPACK_SWAP_BYTES})REAL(glPixelStorei)(key,0);
    REAL(glPixelStorei)(GL_PACK_ALIGNMENT,1);REAL(glPixelStorei)(GL_UNPACK_ALIGNMENT,1);
    for(auto key:{GL_MAP_COLOR,GL_MAP_STENCIL,GL_INDEX_SHIFT,GL_INDEX_OFFSET})REAL(glPixelTransferi)(key,0);
    for(auto key:{GL_RED_SCALE,GL_GREEN_SCALE,GL_BLUE_SCALE,GL_ALPHA_SCALE,GL_DEPTH_SCALE})REAL(glPixelTransferf)(key,1);
    for(auto key:{GL_RED_BIAS,GL_GREEN_BIAS,GL_BLUE_BIAS,GL_ALPHA_BIAS,GL_DEPTH_BIAS})REAL(glPixelTransferf)(key,0);
    GLint z=0,s=0;get(GL_DEPTH_BITS,z);get(GL_STENCIL_BITS,s);
    if(!restore){
        REAL(glReadBuffer)(side);
        REAL(glReadPixels)(0,0,data.w,data.h,GL_RGBA,GL_UNSIGNED_BYTE,data.color.data());
        if(withDepth&&z)REAL(glReadPixels)(0,0,data.w,data.h,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,data.depth.data());
        if(withDepth&&s)REAL(glReadPixels)(0,0,data.w,data.h,GL_STENCIL_INDEX,GL_UNSIGNED_BYTE,data.stencil.data());
    }else{
        for(auto k:{GL_SCISSOR_TEST,GL_ALPHA_TEST,GL_DEPTH_TEST,GL_STENCIL_TEST,GL_BLEND,GL_COLOR_LOGIC_OP,GL_FOG,GL_DITHER})REAL(glDisable)(k);
        auto active=(PFNGLACTIVETEXTUREPROC)raw("glActiveTexture");
        GLint units=1;get(GL_MAX_TEXTURE_UNITS,units);
        for(int i=0;i<units&&active;i++){
            active(GL_TEXTURE0+i);
            for(auto k:{GL_TEXTURE_1D,GL_TEXTURE_2D,GL_TEXTURE_3D,GL_TEXTURE_CUBE_MAP})REAL(glDisable)(k);
        }
        REAL(glDrawBuffer)(side);REAL(glColorMask)(1,1,1,1);
        REAL(glPixelZoom)(1,1);pos(0,0);
        REAL(glDrawPixels)(data.w,data.h,GL_RGBA,GL_UNSIGNED_BYTE,data.color.data());
        REAL(glColorMask)(0,0,0,0);
        if(withDepth&&s){
            REAL(glStencilMask)(~0u);
            REAL(glDrawPixels)(data.w,data.h,GL_STENCIL_INDEX,GL_UNSIGNED_BYTE,data.stencil.data());
        }
        if(withDepth&&z){
            REAL(glEnable)(GL_DEPTH_TEST);REAL(glDepthFunc)(GL_ALWAYS);REAL(glDepthMask)(1);
            REAL(glDrawPixels)(data.w,data.h,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,data.depth.data());
        }
    }
    if(pack)buffer(GL_PIXEL_PACK_BUFFER,pack);
    if(unpack)buffer(GL_PIXEL_UNPACK_BUFFER,unpack);
    REAL(glPopClientAttrib)();REAL(glPopAttrib)();
    if(shader)program(shader);
    if(fbo)bind(GL_FRAMEBUFFER,fbo);
    return true;
}
static bool select68(Surface68& a,HDC dc){
    HWND src=WindowFromDC(a.logical),dst=WindowFromDC(dc);
    if(!src||!dst||GetPixelFormat(dc)!=GetPixelFormat(a.home)){SetLastError(ERROR_INVALID_PIXEL_FORMAT);return false;}
    if(src==dst){a.logical=dc;return true;}
    auto& save=a.saved[src];auto& next=a.saved[dst];
    if(!save.resize(a.logical)||!next.resize(dc))return false;
    RECT r={};if(!GetClientRect(a.origin,&r)||r.right<next.w||r.bottom<next.h){SetLastError(ERROR_NOT_SUPPORTED);return false;}
    if(!pixels68(save,false,true)||!pixels68(next,true,true)){SetLastError(ERROR_NOT_SUPPORTED);return false;}
    a.logical=dc;
    return true;
}
