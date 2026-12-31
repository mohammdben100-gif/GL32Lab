namespace bridge{
// On Intel 8.15.10.2057 the native unsigned conversion scales 1 to
// 4294965000, and feeding UINT_MAX yields a float greater than 1. Use the
// driver's actual float map for normalized channels. Integer index and
// stencil tables, invalid enums and pixel buffer offsets stay with the ICD.
static bool normalizedMap65(E map,E buffer){
 return canGrid()&&map>=GL_PIXEL_MAP_I_TO_R&&map<=GL_PIXEL_MAP_A_TO_A&&
        (!current->pbo||!get(buffer));
}
extern "C" void APIENTRY hook_glPixelMapuiv(E map,I size,const U* data){
 if(!data||!normalizedMap65(map,GL_PIXEL_UNPACK_BUFFER_BINDING)||size<=0||
    size>get(GL_MAX_PIXEL_MAP_TABLE)||(map<=GL_PIXEL_MAP_I_TO_A&&(size&(size-1)))){
    REAL(glPixelMapuiv)(map,size,data);return;
 }
 auto set=reinterpret_cast<decltype(&::glPixelMapfv)>(GetProcAddress(systemDll,"glPixelMapfv"));
 std::vector<F> values(size);
 for(I i=0;i<size;++i)values[i]=F(double(data[i])/4294967295.0);
 set(map,size,values.data());
}
extern "C" void APIENTRY hook_glGetPixelMapuiv(E map,U* data){
 if(!data||!normalizedMap65(map,GL_PIXEL_PACK_BUFFER_BINDING)){
    REAL(glGetPixelMapuiv)(map,data);return;
 }
 I n=get(GL_PIXEL_MAP_I_TO_R_SIZE+(map-GL_PIXEL_MAP_I_TO_R));
 if(n<=0){REAL(glGetPixelMapuiv)(map,data);return;}
 auto load=reinterpret_cast<decltype(&::glGetPixelMapfv)>(GetProcAddress(systemDll,"glGetPixelMapfv"));
 std::vector<F> values(n);
 load(map,values.data());
 for(I i=0;i<n;++i){
    double x=values[i];
    data[i]=!(x>0)?0:x>=1?~0u:U(x*4294967295.0+0.5);
 }
}
// The Intel ICD masks these arguments down to zero on color-only FBOs.
// Keep the original values for the D24S8 auxiliary drawable.
static void stencilArgs65(E face,E fn,I ref,U mask,bool writing){
 if(!canGrid()||(!writing&&(fn<GL_NEVER||fn>GL_ALWAYS)))return;
 for(int i=0;i<2;++i)if(face==GL_FRONT_AND_BACK||face==(i?GL_BACK:GL_FRONT)){
    auto& a=ex().stencilArgs[i];
    if(writing)a.write=mask;
    else {a.ref=ref;a.read=mask;}
 }
}
extern "C" void APIENTRY hook_glStencilFunc(E fn,I ref,U mask){
 REAL(glStencilFunc)(fn,ref,mask);stencilArgs65(GL_FRONT_AND_BACK,fn,ref,mask,false);
}
extern "C" void APIENTRY hook_glStencilMask(U mask){
 REAL(glStencilMask)(mask);stencilArgs65(GL_FRONT_AND_BACK,0,0,mask,true);
}
static void APIENTRY StencilFuncSeparate(E face,E fn,I ref,U mask){
 ICD64(STENCILFUNCSEPARATE,StencilFuncSeparate)(face,fn,ref,mask);
 stencilArgs65(face,fn,ref,mask,false);
}
static void APIENTRY StencilMaskSeparate(E face,U mask){
 ICD64(STENCILMASKSEPARATE,StencilMaskSeparate)(face,mask);
 stencilArgs65(face,0,0,mask,true);
}
extern "C" void APIENTRY hook_glEnable(E t){if(enabled()&&t==GL_SAMPLE_MASK){ex().maskEnabled=true;return;}if(enabled()&&t==GL_PRIMITIVE_RESTART){ex().restart=true;return;}if(enabled()&&t==GL_BLEND){for(auto& b:ex().blend)b=true;updateColor();}if(enabled()&&t==GL_RASTERIZER_DISCARD){ex().discard=true;return;}REAL(glEnable)(t);}
extern "C" void APIENTRY hook_glDisable(E t){if(enabled()&&t==GL_SAMPLE_MASK){ex().maskEnabled=false;return;}if(enabled()&&t==GL_PRIMITIVE_RESTART){ex().restart=false;return;}if(enabled()&&t==GL_BLEND){for(auto& b:ex().blend)b=false;updateColor();}if(enabled()&&t==GL_RASTERIZER_DISCARD){ex().discard=false;return;}REAL(glDisable)(t);}
extern "C" B APIENTRY hook_glIsEnabled(E t){if(enabled()&&t==GL_SAMPLE_MASK)return ex().maskEnabled;if(enabled()&&t==GL_PRIMITIVE_RESTART)return ex().restart;if(enabled()&&t==GL_RASTERIZER_DISCARD)return ex().discard;return REAL(glIsEnabled)(t);}
extern "C" void APIENTRY hook_glColorMask(B a,B b,B c,B d){if(enabled()){for(auto& row:ex().colors)row={B(!!a),B(!!b),B(!!c),B(!!d)};updateColor();}REAL(glColorMask)(a,b,c,d);}
extern "C" void APIENTRY hook_glTexImage2D(E t,I l,I f,I w,I h,I b,E format,E type,const void* p){
 if(canGrid()&&t==GL_TEXTURE_2D&&!l){
   U id=get(GL_TEXTURE_BINDING_2D);
   if(integer8(f)){
      if(w<0||h<0||b)return error(GL_INVALID_VALUE);
      if(format!=GL_RGBA_INTEGER||(f==GL_RGBA8I?type!=GL_BYTE:type!=GL_UNSIGNED_BYTE))return error();
      if(!id||(current->pbo&&get(GL_PIXEL_UNPACK_BUFFER_BINDING)))return error();
      std::vector<GLubyte> bytes;
      if(p&&f==GL_RGBA8I){
         if(get(GL_UNPACK_ROW_LENGTH)||get(GL_UNPACK_SKIP_ROWS)||get(GL_UNPACK_SKIP_PIXELS))return error();
         if(w>get(GL_MAX_TEXTURE_SIZE)||h>get(GL_MAX_TEXTURE_SIZE))return error(GL_INVALID_VALUE);
         I a=get(GL_UNPACK_ALIGNMENT);size_t stride=(size_t(w)*4+a-1)&~size_t(a-1);
         bytes.resize(stride*h);
         for(I y=0;y<h;y++)for(I x=0;x<4*w;x++)
           bytes[y*stride+x]=static_cast<const GLubyte*>(p)[y*stride+x]^128;
         p=bytes.data();
      }
      REAL(glTexImage2D)(t,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,p);
      E err=REAL(glGetError)();if(err)return error(err);
      auto& im=ex().tex[id];im.target=t;im.format=f;im.w=w;im.h=h;im.n=0;
      update();return;
   }
   auto it=ex().tex.find(id);if(it!=ex().tex.end()&&it->second.target==t)ex().tex.erase(it);
 }
 REAL(glTexImage2D)(t,l,f,w,h,b,format,type,p);
}
extern "C" void APIENTRY hook_glViewport(I x,I y,I w,I h){
 if(canGrid()&&w>=0&&h>=0){init();auto& s=ex();auto p=s.viewport;p[0]=x;p[1]=y;p[2]=w;p[3]=h;x*=s.grid.x();y*=s.grid.y();w*=s.grid.x();h*=s.grid.y();}
 REAL(glViewport)(x,y,w,h);}
extern "C" void APIENTRY hook_glScissor(I x,I y,I w,I h){
 if(canGrid()&&w>=0&&h>=0){init();auto& s=ex();auto p=s.scissor;p[0]=x;p[1]=y;p[2]=w;p[3]=h;x*=s.grid.x();y*=s.grid.y();w*=s.grid.x();h*=s.grid.y();}
 REAL(glScissor)(x,y,w,h);}
extern "C" void APIENTRY hook_glReadPixels(I x,I y,I w,I h,E fmt,E ty,void* p){
 if(canGrid()){
   Select tmp(GL_READ_FRAMEBUFFER);if(grid(ex().read).n)return error();
   E f=colorFormat65(ex().read,get(GL_READ_BUFFER));
   if(integer8(f)){
      if(w<0||h<0)return error(GL_INVALID_VALUE);
      if(fmt!=GL_RGBA_INTEGER||(f==GL_RGBA8I?ty!=GL_BYTE:ty!=GL_UNSIGNED_BYTE))return error();
      if(f==GL_RGBA8I&&(!p||(current->pbo&&get(GL_PIXEL_PACK_BUFFER_BINDING))))return error();
      REAL(glReadPixels)(x,y,w,h,GL_RGBA,GL_UNSIGNED_BYTE,p);
      if(f==GL_RGBA8I){
          E err=REAL(glGetError)();if(err)return error(err);
          I a=get(GL_PACK_ALIGNMENT),len=get(GL_PACK_ROW_LENGTH);
          size_t stride=(size_t(len?len:w)*4+a-1)&~size_t(a-1);
          auto first=static_cast<GLubyte*>(p)+stride*get(GL_PACK_SKIP_ROWS)+size_t(get(GL_PACK_SKIP_PIXELS))*4;
          for(I r=0;r<h;r++)for(size_t k=0;k<size_t(w)*4;k++)first[stride*r+k]^=128;
      }
      return;
   }
   REAL(glReadPixels)(x,y,w,h,fmt,ty,p);return;
 }
 REAL(glReadPixels)(x,y,w,h,fmt,ty,p);}
extern "C" void APIENTRY hook_glBindTexture(E t,U id){
 if(bind68(t,id))return;
 if(canGrid()&&slot(t)>=0){
 auto& s=ex();if(id){auto& im=s.tex[id];if(im.target&&im.target!=t)return error();im.target=t;
 E real=t==GL_TEXTURE_2D_ARRAY?GL_TEXTURE_3D:GL_TEXTURE_2D;
 U old=get(real==GL_TEXTURE_2D?GL_TEXTURE_BINDING_2D:GL_TEXTURE_BINDING_3D);REAL(glBindTexture)(real,id);REAL(glBindTexture)(real,old);}
 s.ms[slot(t)][s.unit]=id;return;}
 REAL(glBindTexture)(t,id);
}
extern "C" void APIENTRY hook_glDeleteTextures(I n,const U* ids){
 if(enabled())for(I k=0;k<n;k++){
 auto& s=ex();s.borders.erase(ids[k]);auto it=s.tex.find(ids[k]);if(it==s.tex.end())continue;
 if(it->second.atlas)REAL(glDeleteTextures)(1,&it->second.atlas);auto& v=it->second.layers;if(!v.empty())REAL(glDeleteTextures)(v.size(),v.data());s.tex.erase(it);
 for(auto& list:s.ms)for(auto& t:list)if(t==ids[k])t=0;update();}
 if(!delete68(n,ids))REAL(glDeleteTextures)(n,ids);
}
extern "C" void APIENTRY hook_glGetTexLevelParameteriv(E t,I level,E name,I* p){
 if(canGrid()&&t==GL_TEXTURE_2D&&!level&&name==GL_TEXTURE_INTERNAL_FORMAT){
    auto it=ex().tex.find(get(GL_TEXTURE_BINDING_2D));
    if(it!=ex().tex.end()&&integer8(it->second.format)){*p=it->second.format;return;}
 }
 if(canGrid()&&slot(t)>=0){
 if(level)return error(GL_INVALID_VALUE);
 auto& s=ex();auto& im=s.tex[s.ms[slot(t)][s.unit]];
 if(t==GL_TEXTURE_BUFFER){
    if(name==GL_TEXTURE_WIDTH){*p=im.buffer?std::min(65536,bytes(im.buffer)/(im.format==GL_RGBA8?4:16)):0;return;}
    if(name==GL_TEXTURE_BUFFER_DATA_STORE_BINDING){*p=im.buffer;return;}
 }
 switch(name){
 case GL_TEXTURE_WIDTH:*p=im.w;return;case GL_TEXTURE_HEIGHT:*p=im.h;return;case GL_TEXTURE_DEPTH:*p=im.d;return;
 case GL_TEXTURE_INTERNAL_FORMAT:*p=im.format;return;case GL_TEXTURE_SAMPLES:*p=im.n;return;case GL_TEXTURE_FIXED_SAMPLE_LOCATIONS:*p=im.fixed;return;
 default:return error(GL_INVALID_ENUM);}}
 REAL(glGetTexLevelParameteriv)(t,level,name,p);
}
}
static bool query64(GLenum n,GLint* p){
 using namespace bridge;auto& s=ex();
 if(!canGrid())return false;
 switch(n){
 case GL_PROVOKING_VERTEX:*p=s.provoking;break;case GL_PRIMITIVE_RESTART_INDEX:*p=s.restartIndex;break;
 case GL_UNIFORM_BUFFER_BINDING:*p=s.generic[0];break;case GL_TRANSFORM_FEEDBACK_BUFFER_BINDING:*p=s.generic[1];break;
 case GL_TEXTURE_BUFFER_BINDING:*p=s.generic[2];break;case GL_TEXTURE_BINDING_BUFFER:*p=s.ms[2][s.unit];break;
 case GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT:*p=4;break;
 case GL_MAX_UNIFORM_BUFFER_BINDINGS:*p=36;break;
 case GL_MAX_TEXTURE_BUFFER_SIZE:if(!current->pbo||get(GL_MAX_TEXTURE_SIZE)<256)return false;*p=65536;break;
 case GL_MAX_ARRAY_TEXTURE_LAYERS:*p=get(GL_MAX_3D_TEXTURE_SIZE);break;
 case GL_TEXTURE_BINDING_2D_ARRAY:*p=s.ms[3][s.unit];break;
 case GL_MAX_UNIFORM_BLOCK_SIZE:*p=4*std::min(get(GL_MAX_VERTEX_UNIFORM_COMPONENTS),get(GL_MAX_FRAGMENT_UNIFORM_COMPONENTS));break;
 case GL_MAX_SAMPLES:case GL_MAX_COLOR_TEXTURE_SAMPLES:*p=8;break;
 case GL_DRAW_FRAMEBUFFER_BINDING:*p=s.draw;break;case GL_READ_FRAMEBUFFER_BINDING:*p=s.read;break;
 case GL_SAMPLE_BUFFERS:case GL_SAMPLES:if(!s.draw)return false;*p=n==GL_SAMPLES?s.grid.n:!!s.grid.n;break;
 case GL_MAX_SAMPLE_MASK_WORDS:*p=1;break;
 case GL_TEXTURE_BINDING_2D_MULTISAMPLE:*p=s.ms[0][s.unit];break;
 case GL_TEXTURE_BINDING_2D_MULTISAMPLE_ARRAY:*p=s.ms[1][s.unit];break;
 case GL_VIEWPORT:case GL_SCISSOR_BOX:if(!s.grid.n)return false;memcpy(p,n==GL_VIEWPORT?s.viewport:s.scissor,4*sizeof(I));break;
 default:return false;
 }
 return true;
}
static void install64(){
 using namespace bridge;if(!canGrid())return;
#define ROUTE(x) current->funcs["gl" #x]=(PROC)&bridge::x;
 ROUTE(BindFramebuffer) ROUTE(DeleteFramebuffers) ROUTE(CheckFramebufferStatus)
 ROUTE(StencilFuncSeparate) ROUTE(StencilMaskSeparate)
 ROUTE(FramebufferRenderbuffer) ROUTE(RenderbufferStorageMultisample) ROUTE(RenderbufferStorage)
 ROUTE(GetRenderbufferParameteriv) ROUTE(DeleteRenderbuffers) ROUTE(GetMultisamplefv)
 ROUTE(SampleMaski) ROUTE(ActiveTexture) ROUTE(TexImage2DMultisample) ROUTE(TexImage3DMultisample)
 ROUTE(FramebufferTexture2D) ROUTE(FramebufferTextureLayer) ROUTE(FramebufferTexture) ROUTE(BlitFramebuffer)
 ROUTE(GetIntegeri_v) ROUTE(GetBooleani_v)
 ROUTE(ClearBufferiv)
ROUTE(VertexAttribIPointer) ROUTE(GetVertexAttribIiv) ROUTE(GetVertexAttribIuiv) ROUTE(GetUniformuiv) ROUTE(ColorMaski) ROUTE(Enablei) ROUTE(Disablei) ROUTE(IsEnabledi) ROUTE(PrimitiveRestartIndex) ROUTE(ProvokingVertex) ROUTE(TexParameterIiv) ROUTE(TexParameterIuiv) ROUTE(GetTexParameterIiv) ROUTE(GetTexParameterIuiv) ROUTE(ClearBufferuiv) ROUTE(VertexAttribI1iv) ROUTE(VertexAttribI1i) ROUTE(VertexAttribI2iv) ROUTE(VertexAttribI2i) ROUTE(VertexAttribI3iv) ROUTE(VertexAttribI3i) ROUTE(VertexAttribI4iv) ROUTE(VertexAttribI4i) ROUTE(VertexAttribI1uiv) ROUTE(VertexAttribI1ui) ROUTE(VertexAttribI2uiv) ROUTE(VertexAttribI2ui) ROUTE(VertexAttribI3uiv) ROUTE(VertexAttribI3ui) ROUTE(VertexAttribI4uiv) ROUTE(VertexAttribI4ui) ROUTE(VertexAttribI4bv) ROUTE(VertexAttribI4ubv) ROUTE(VertexAttribI4sv) ROUTE(VertexAttribI4usv) ROUTE(Uniform1uiv) ROUTE(Uniform1ui) ROUTE(Uniform2uiv) ROUTE(Uniform2ui) ROUTE(Uniform3uiv) ROUTE(Uniform3ui) ROUTE(Uniform4uiv) ROUTE(Uniform4ui)
ROUTE(BindBuffer) ROUTE(DeleteBuffers) ROUTE(BufferData) ROUTE(BufferSubData) ROUTE(GetBufferSubData) ROUTE(GetBufferParameteriv) ROUTE(BindBufferRange) ROUTE(BindBufferBase) ROUTE(GetInteger64i_v) ROUTE(TexBuffer) ROUTE(GetUniformIndices) ROUTE(GetActiveUniformName) ROUTE(GetActiveUniformsiv) ROUTE(GetUniformBlockIndex) ROUTE(GetActiveUniformBlockiv) ROUTE(GetActiveUniformBlockName) ROUTE(UniformBlockBinding) ROUTE(GetProgramiv) ROUTE(TransformFeedbackVaryings) ROUTE(GetTransformFeedbackVarying) ROUTE(BeginTransformFeedback) ROUTE(EndTransformFeedback)
ROUTE(FramebufferTexture3D) ROUTE(GetFramebufferAttachmentParameteriv)
 ROUTE(TexImage3D) ROUTE(TexSubImage3D)
#undef ROUTE
}
