// The legacy ICD can draw to a depth renderbuffer or a stencil renderbuffer
// separately, but rejects their combination. A WGL pixel buffer can actually
// supply D24S8. Use a shared context because the old ICD cannot migrate a
// single HGLRC between the window and the pbuffer. No GL version override.
struct Packed65{
 HANDLE pb=nullptr;HDC dc=nullptr;HGLRC rc=nullptr;
 using Release=int(WINAPI*)(HANDLE,HDC);
 using Destroy=BOOL(WINAPI*)(HANDLE);
 Release release=nullptr;Destroy destroy=nullptr;
 I w=0,h=0;
 ~Packed65(){
     if(rc)REAL(wglDeleteContext)(rc);
     if(dc)release(pb,dc);
     if(pb)destroy(pb);
 }
 bool allocate(Grid64 shape){
    using Make=HANDLE(WINAPI*)(HDC,int,int,int,const int*);
    using GetDC65=HDC(WINAPI*)(HANDLE);
    auto make=(Make)raw("wglCreatePbufferARB");
    auto target=(GetDC65)raw("wglGetPbufferDCARB");
    release=(Release)raw("wglReleasePbufferDCARB");
    destroy=(Destroy)raw("wglDestroyPbufferARB");
    auto home=REAL(wglGetCurrentDC)();
    if(!make||!target||!release||!destroy||!home)return false;
    w=shape.w*shape.x();h=shape.h*shape.y();
    int attributes[]={0};
    pb=make(home,current->pixel,w,h,attributes);if(!pb)return false;
    dc=target(pb);if(!dc)return false;
    rc=REAL(wglCreateContext)(dc);if(!rc)return false;
    if(!REAL(wglShareLists)(current->rc,rc))return false;
    if(!REAL(wglMakeCurrent)(dc,rc))return false;
    bool valid=get(GL_DEPTH_BITS)==24&&get(GL_STENCIL_BITS)==8&&get(GL_ALPHA_BITS)==8;
    if(!REAL(wglMakeCurrent)(home,current->rc))return false;
    return valid;
 }
};
// On this ICD even a successful release/destroy pair grows USER/GDI object
// counts. Bound retention to one modest, unowned auxiliary surface per RC.
static void retirePacked65(U id){
 auto& s=ex();auto p=s.packed.find(id);if(p==s.packed.end())return;
 if(p->second&&int64_t(p->second->w)*p->second->h<=2048*2048)
    s.idleD24S8=std::move(p->second);
 s.packed.erase(p);
}
static bool packedLayout(U f,U& rb,U& tex){
 auto& s=ex();auto found=s.fb.find(f);
 if(!f||found==s.fb.end()||found->second.size()!=3)return false;
 auto& fb=found->second;
 auto z=fb.find(GL_DEPTH_ATTACHMENT),st=fb.find(GL_STENCIL_ATTACHMENT),color=fb.find(GL_COLOR_ATTACHMENT0);
 if(z==fb.end()||st==fb.end()||color==fb.end()||!z->second.rb||!st->second.rb||
    st->second.name!=z->second.name||!s.stencil.count(z->second.name)||color->second.rb)return false;
 rb=z->second.name;
 auto it=s.tex.find(color->second.name);if(it==s.tex.end())return false;
 if(!s.rb.count(rb))return false;
 auto& im=it->second;auto& depth=s.rb.at(rb);
 if((im.target!=GL_TEXTURE_2D_MULTISAMPLE&&im.target!=GL_TEXTURE_2D_MULTISAMPLE_ARRAY)||
    im.w!=depth.w||im.h!=depth.h||im.n!=depth.n||!im.fixed||im.format!=GL_RGBA8||
    U(color->second.layer)>=im.layers.size())return false;
 tex=im.layers[color->second.layer];return true;
}
// Logical depth/stencil attachments are backed by the auxiliary drawable.
// Detach only the unsupported pair, preserving the original color texture.
static bool realizePacked(U f){
 U id=0,tex=0;if(!packedLayout(f,id,tex))return false;
 auto& s=ex();auto& surface=s.packed[id];
 auto put=EXT64(FRAMEBUFFERRENDERBUFFER,FramebufferRenderbuffer);
 auto restore=[&](){
    put(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,id);
    put(GL_FRAMEBUFFER,GL_STENCIL_ATTACHMENT,GL_RENDERBUFFER,s.stencil.at(id));
 };
 put(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,0);
 put(GL_FRAMEBUFFER,GL_STENCIL_ATTACHMENT,GL_RENDERBUFFER,0);
 if(EXT64(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){restore();return false;}
 if(!surface){
    auto g=s.rb.at(id);
    if(s.idleD24S8&&s.idleD24S8->w==g.w*g.x()&&s.idleD24S8->h==g.h*g.y()){
       surface=std::move(s.idleD24S8);
    }else{
       auto next=std::make_shared<Packed65>();if(!next->allocate(g)){restore();return false;}
       surface=next;
    }
 }
 if(auto e=REAL(glGetError)()){if(traceOn65)trace65("pbuffer","allocation",e);error(e);}
 s.packedFrames[f]=id;
 return true;
}
static void detachPacked(U f){
 auto& s=ex();auto it=s.packedFrames.find(f);if(it==s.packedFrames.end())return;
 auto id=it->second;s.packedFrames.erase(it);
 if(!s.stencil.count(id))return;
 auto put=EXT64(FRAMEBUFFERRENDERBUFFER,FramebufferRenderbuffer);
 put(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,id);
 put(GL_FRAMEBUFFER,GL_STENCIL_ATTACHMENT,GL_RENDERBUFFER,s.stencil.at(id));
}
#define SYS65(fn) reinterpret_cast<decltype(&::fn)>(GetProcAddress(systemDll,#fn))
struct PackedPass65 {
 HDC home=nullptr;U tex=0;Packed65* surface=nullptr;
 bool valid=true;bool write=false;
 explicit PackedPass65(bool drawing,U clearMask=0){
    if(!enabled()||ex().stencil.empty()||!ex().draw)return;
    auto& s=ex();U id=0;
    if(!packedLayout(s.draw,id,tex)){
       if(s.packedFrames.count(s.draw)){error(GL_INVALID_FRAMEBUFFER_OPERATION);valid=false;}
       return;
    }
    if(!s.packedFrames.count(s.draw)){
       if(EXT64(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_UNSUPPORTED)return;
       if(!realizePacked(s.draw)){error(GL_INVALID_FRAMEBUFFER_OPERATION);valid=false;return;}
    }
    surface=s.packed.at(id).get();
    U program=get(GL_CURRENT_PROGRAM);auto use=ICD64(USEPROGRAM,UseProgram);
    if(drawing&&(!program||s.independent||current->nativeVao||s.capturing||
        (s.programs.count(program)&&s.programs.at(program).vertexSlot>=0))){
        error();valid=false;return;
    }
    // Snapshot the translated state from the real ICD, including stipple
    // generated by the sample mask. All changes below use the helper RC.
    I viewport[4],box[4];F color[4],range[2];GLboolean rgba[4];
    REAL(glGetIntegerv)(GL_VIEWPORT,viewport);REAL(glGetIntegerv)(GL_SCISSOR_BOX,box);
    REAL(glGetFloatv)(GL_COLOR_CLEAR_VALUE,color);REAL(glGetFloatv)(GL_DEPTH_RANGE,range);
    REAL(glGetBooleanv)(GL_COLOR_WRITEMASK,rgba);
    I stencil=get(GL_STENCIL_CLEAR_VALUE),zWrite=get(GL_DEPTH_WRITEMASK),zFunc=get(GL_DEPTH_FUNC);
    GLdouble clearDepth=0;REAL(glGetDoublev)(GL_DEPTH_CLEAR_VALUE,&clearDepth);
    I winding=get(GL_FRONT_FACE),cull=get(GL_CULL_FACE_MODE);
    I blend[]={get(GL_BLEND_SRC_RGB),get(GL_BLEND_DST_RGB),get(GL_BLEND_SRC_ALPHA),get(GL_BLEND_DST_ALPHA),
               get(GL_BLEND_EQUATION_RGB),get(GL_BLEND_EQUATION_ALPHA)};
    F blendColor[4];REAL(glGetFloatv)(GL_BLEND_COLOR,blendColor);
    I st[2][7]={{get(GL_STENCIL_FUNC),get(GL_STENCIL_REF),get(GL_STENCIL_VALUE_MASK),get(GL_STENCIL_WRITEMASK),get(GL_STENCIL_FAIL),get(GL_STENCIL_PASS_DEPTH_FAIL),get(GL_STENCIL_PASS_DEPTH_PASS)},
      {get(GL_STENCIL_BACK_FUNC),get(GL_STENCIL_BACK_REF),get(GL_STENCIL_BACK_VALUE_MASK),get(GL_STENCIL_BACK_WRITEMASK),get(GL_STENCIL_BACK_FAIL),get(GL_STENCIL_BACK_PASS_DEPTH_FAIL),get(GL_STENCIL_BACK_PASS_DEPTH_PASS)}};
    for(int i=0;i<2;++i){
      auto& a=s.stencilArgs[i];
      st[i][1]=std::clamp(a.ref,0,255);st[i][2]=a.read&255;st[i][3]=a.write&255;
    }
    const E caps[]={GL_STENCIL_TEST,GL_DEPTH_TEST,GL_SCISSOR_TEST,GL_BLEND,GL_CULL_FACE,GL_DITHER,GL_POLYGON_STIPPLE};
    bool values[std::size(caps)];
    for(size_t j=0;j<std::size(caps);++j)values[j]=!!REAL(glIsEnabled)(caps[j]);
    GLubyte bits[128]={};
    if(values[6]){
       REAL(glPushClientAttrib)(GL_CLIENT_PIXEL_STORE_BIT);
       if(current->pbo)current->bindBuffer(GL_PIXEL_PACK_BUFFER,0);
       for(E field:{GL_PACK_ROW_LENGTH,GL_PACK_SKIP_ROWS,GL_PACK_SKIP_PIXELS,GL_PACK_LSB_FIRST})REAL(glPixelStorei)(field,0);
       REAL(glPixelStorei)(GL_PACK_ALIGNMENT,1);REAL(glGetPolygonStipple)(bits);REAL(glPopClientAttrib)();
    }
    U original=get(GL_ACTIVE_TEXTURE);auto active=ICD64(ACTIVETEXTURE,ActiveTexture);
    U bound[16][4]{};int units=drawing?std::min(16,get(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS)):0;
    for(int i=0;i<units;i++){
       active(GL_TEXTURE0+i);bound[i][0]=get(GL_TEXTURE_BINDING_1D);bound[i][1]=get(GL_TEXTURE_BINDING_2D);
       bound[i][2]=get(GL_TEXTURE_BINDING_3D);bound[i][3]=get(GL_TEXTURE_BINDING_CUBE_MAP);
    }
    active(original);
    write=(drawing||bool(clearMask&GL_COLOR_BUFFER_BIT))&&get(GL_DRAW_BUFFER0)!=GL_NONE;
    auto d=REAL(wglGetCurrentDC)();SYS65(glFinish)();
    if(auto e=REAL(glGetError)()){if(traceOn65)trace65("pbuffer","source",e);error(e);}
    if(!REAL(wglMakeCurrent)(surface->dc,surface->rc)){valid=false;error();return;}
    home=d;
    if(traceOn65)trace65("pbuffer","bind",get(GL_FRAMEBUFFER_BINDING),drawing,clearMask);
    if(traceOn65){
       trace65("pbuffer","flags",values[0],values[1],values[6]);
       trace65("pbuffer","stencil",st[0][0],st[0][1],st[0][2]);
       trace65("pbuffer","ops",st[0][3],st[0][6],st[1][6]);
    }
    active(GL_TEXTURE0);
    if(write){
       use(0);for(auto cap:caps)REAL(glDisable)(cap);
       REAL(glColorMask)(1,1,1,1);REAL(glViewport)(0,0,surface->w,surface->h);
       REAL(glBindTexture)(GL_TEXTURE_2D,tex);REAL(glEnable)(GL_TEXTURE_2D);
       SYS65(glTexEnvi)(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_REPLACE);
       REAL(glBegin)(GL_QUADS);
       REAL(glTexCoord2f)(0,0);REAL(glVertex2f)(-1,-1);REAL(glTexCoord2f)(1,0);REAL(glVertex2f)(1,-1);
       REAL(glTexCoord2f)(1,1);REAL(glVertex2f)(1,1);REAL(glTexCoord2f)(0,1);REAL(glVertex2f)(-1,1);REAL(glEnd)();
       REAL(glDisable)(GL_TEXTURE_2D);
    }
    for(size_t j=0;j<std::size(caps);++j)(values[j]?REAL(glEnable):REAL(glDisable))(caps[j]);
    if(values[6])REAL(glPolygonStipple)(bits);
    REAL(glViewport)(viewport[0],viewport[1],viewport[2],viewport[3]);
    REAL(glScissor)(box[0],box[1],box[2],box[3]);
    REAL(glClearColor)(color[0],color[1],color[2],color[3]);REAL(glClearDepth)(clearDepth);REAL(glClearStencil)(stencil);
    REAL(glColorMask)(write&&rgba[0],write&&rgba[1],write&&rgba[2],write&&rgba[3]);
    SYS65(glDepthMask)(zWrite);SYS65(glDepthFunc)(zFunc);SYS65(glDepthRange)(range[0],range[1]);
    SYS65(glFrontFace)(winding);SYS65(glCullFace)(cull);
    ICD64(BLENDFUNCSEPARATE,BlendFuncSeparate)(blend[0],blend[1],blend[2],blend[3]);
    ICD64(BLENDEQUATIONSEPARATE,BlendEquationSeparate)(blend[4],blend[5]);
    ICD64(BLENDCOLOR,BlendColor)(blendColor[0],blendColor[1],blendColor[2],blendColor[3]);
    for(int i=0;i<2;i++){
        E face=i?GL_BACK:GL_FRONT;
        ICD64(STENCILFUNCSEPARATE,StencilFuncSeparate)(face,st[i][0],st[i][1],st[i][2]);
        ICD64(STENCILMASKSEPARATE,StencilMaskSeparate)(face,st[i][3]);
        ICD64(STENCILOPSEPARATE,StencilOpSeparate)(face,st[i][4],st[i][5],st[i][6]);
    }
    if(drawing){
       for(int i=0;i<units;i++){
         active(GL_TEXTURE0+i);REAL(glBindTexture)(GL_TEXTURE_1D,bound[i][0]);REAL(glBindTexture)(GL_TEXTURE_2D,bound[i][1]);
         REAL(glBindTexture)(GL_TEXTURE_3D,bound[i][2]);REAL(glBindTexture)(GL_TEXTURE_CUBE_MAP,bound[i][3]);
       }
       active(GL_TEXTURE0);use(program);
       auto& v=*current->bound;
       for(int i=0;i<current->count;++i){
          auto& a=v.a[i];if(!a.enabled){current->disable(i);continue;}
          current->bindBuffer(GL_ARRAY_BUFFER,a.vbo);current->pointer(i,a.size,a.type,a.normalized,a.stride,a.offset);current->enable(i);
       }
       current->bindBuffer(GL_ELEMENT_ARRAY_BUFFER,v.element);
    }
    E e=REAL(glGetError)();if(e){if(traceOn65)trace65("pbuffer","mirror",e);valid=false;error(e);}
 }
 ~PackedPass65(){
    if(!home)return;
    if(write&&valid){
       ICD64(ACTIVETEXTURE,ActiveTexture)(GL_TEXTURE0);REAL(glBindTexture)(GL_TEXTURE_2D,tex);
       REAL(glCopyTexSubImage2D)(GL_TEXTURE_2D,0,0,0,0,0,surface->w,surface->h);
    }
    // Release all references to shared names in the helper RC. Otherwise it
    // can keep deleted textures, EBOs or attribute buffers alive while idle.
    ICD64(USEPROGRAM,UseProgram)(0);
    auto active=ICD64(ACTIVETEXTURE,ActiveTexture);
    for(int i=std::min(16,get(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS))-1;i>=0;i--){
       active(GL_TEXTURE0+i);
       for(E t:{GL_TEXTURE_1D,GL_TEXTURE_2D,GL_TEXTURE_3D,GL_TEXTURE_CUBE_MAP})REAL(glBindTexture)(t,0);
    }
    current->bindBuffer(GL_ARRAY_BUFFER,0);current->bindBuffer(GL_ELEMENT_ARRAY_BUFFER,0);
    for(int i=0;i<current->count;++i){
       if(!current->bound->a[i].enabled)continue;
       current->disable(i);current->pointer(i,4,GL_FLOAT,GL_FALSE,0,nullptr);
    }
    SYS65(glFinish)();
    if(auto e=REAL(glGetError)()){if(traceOn65)trace65("pbuffer","commit",e);error(e);}
    if(!REAL(wglMakeCurrent)(home,current->rc))error();
    if(traceOn65)trace65("pbuffer","restore",get(GL_FRAMEBUFFER_BINDING));
 }
};
#undef SYS65
