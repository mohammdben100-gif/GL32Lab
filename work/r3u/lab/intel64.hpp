#pragma once
namespace bridge {
using U=GLuint;using I=GLint;using E=GLenum;using B=GLboolean;using F=GLfloat;
static Extra64& ex(){return current->ex;}
static bool enabled(){return current&&!current->nativeProfile&&!dxMode;}
static void error(E e=GL_INVALID_OPERATION){current->err(e);}
static I get(E e){I v=0;REAL(glGetIntegerv)(e,&v);return v;}
#define EXT64(t,n) ((PFNGL##t##PROC)current->funcs.at("gl" #n "EXT"))
#define ICD64(t,n) ((PFNGL##t##PROC)raw("gl" #n))
static bool canGrid(){return enabled()&&current->stats.framebuffer&&!current->nativeFbo;}
static bool target(E t){return t==GL_FRAMEBUFFER||t==GL_DRAW_FRAMEBUFFER||t==GL_READ_FRAMEBUFFER;}
static void bind(U f){EXT64(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,f);}
static Grid64 image(Attach64 a){
 if(a.rb){auto i=ex().rb.find(a.name);if(i!=ex().rb.end())return i->second;}
 else{auto i=ex().tex.find(a.name);if(i!=ex().tex.end())return i->second;}
 return {};
}
static Grid64 grid(U f){
 auto it=ex().fb.find(f);if(it!=ex().fb.end())for(auto& p:it->second){auto g=image(p.second);if(g.n)return g;}
 return {};
}
static void init(){
 auto& s=ex();if(s.initialized)return;
 REAL(glGetIntegerv)(GL_VIEWPORT,s.viewport);REAL(glGetIntegerv)(GL_SCISSOR_BOX,s.scissor);
 s.limit=get(GL_MAX_TEXTURE_SIZE);s.initialized=true;
}
static bool samplesMismatch(U f){
 auto& s=ex();auto it=s.fb.find(f);if(it==s.fb.end())return false;
 int n=-1,fixed=-1;
 for(auto& pair:it->second){
    auto g=image(pair.second);
    if(n>=0&&n!=g.n)return true;
    int location=pair.second.rb?1:!!g.fixed;
    if(g.n&&fixed>=0&&fixed!=location)return true;
    n=g.n;fixed=location;
 }
 return false;
}
static void update(){
 auto& s=ex();Grid64 g=grid(s.draw);bool resize=g.x()!=s.grid.x()||g.y()!=s.grid.y();s.grid=g;
 s.incompleteSamples=samplesMismatch(s.draw);
 if(!resize)return;
 auto v=s.viewport,q=s.scissor;
 REAL(glViewport)(v[0]*g.x(),v[1]*g.y(),v[2]*g.x(),v[3]*g.y());
 REAL(glScissor)(q[0]*g.x(),q[1]*g.y(),q[2]*g.x(),q[3]*g.y());
}
static void flushSlices(U fb);
static void invalidateAtlas(U fb){
 if(!fb)return;
 auto& s=ex();auto it=s.fb.find(fb);if(it==s.fb.end())return;
 for(auto& a:it->second)if(!a.second.rb){auto t=s.tex.find(a.second.name);if(t!=s.tex.end()){
 auto& im=t->second;
 if(im.atlas&&!im.dirty&&fb==s.draw){
 // Commit before switching away from the render target.
 I read=get(GL_READ_BUFFER),old=get(GL_TEXTURE_BINDING_2D);
 REAL(glReadBuffer)(a.first);REAL(glBindTexture)(GL_TEXTURE_2D,im.atlas);
 REAL(glCopyTexSubImage2D)(GL_TEXTURE_2D,0,0,a.second.layer*im.h*im.y(),0,0,im.w*im.x(),im.h*im.y());
 REAL(glBindTexture)(GL_TEXTURE_2D,old);REAL(glReadBuffer)(read);
 }else im.dirty=true;
 }}
}
static void APIENTRY BindFramebuffer(E t,U f){
 if(!target(t))return error(GL_INVALID_ENUM);
 init();auto& s=ex();
 if(t!=GL_READ_FRAMEBUFFER){if(f!=s.draw){invalidateAtlas(s.draw);flushSlices(s.draw);}bind(f);s.draw=f;update();}
 if(t!=GL_DRAW_FRAMEBUFFER)s.read=f;
}
static void APIENTRY DeleteFramebuffers(I n,const U* ids){
 auto& s=ex();
 for(I k=0;k<n;k++)if(ids[k]){
 if(ids[k]==s.draw)flushSlices(s.draw);
 auto it=s.fb.find(ids[k]);if(it!=s.fb.end())for(auto& x:it->second)if(x.second.copy)REAL(glDeleteTextures)(1,&x.second.copy);}
 EXT64(DELETEFRAMEBUFFERS,DeleteFramebuffers)(n,ids);
 for(I i=0;i<n;i++){s.fb.erase(ids[i]);s.packedFrames.erase(ids[i]);if(s.read==ids[i])s.read=0;if(s.draw==ids[i])s.draw=0;}update();
}
struct Select{
 bool swap;
 Select(E t):swap(t==GL_READ_FRAMEBUFFER&&ex().draw!=ex().read){if(swap)bind(ex().read);}
 ~Select(){if(swap)bind(ex().draw);}
};
static U which(E t){return t==GL_READ_FRAMEBUFFER?ex().read:ex().draw;}
#include "packed65.hpp"
static E APIENTRY CheckFramebufferStatus(E t){
 if(!target(t)){error(GL_INVALID_ENUM);return 0;}
 Select tmp(t);
 if(samplesMismatch(which(t)))return GL_FRAMEBUFFER_INCOMPLETE_MULTISAMPLE;
 U rb=0,tex=0;
 if(ex().packedFrames.count(which(t))&&!packedLayout(which(t),rb,tex))return GL_FRAMEBUFFER_UNSUPPORTED;
 E result=EXT64(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER);
 if(result==GL_FRAMEBUFFER_UNSUPPORTED&&realizePacked(which(t)))return GL_FRAMEBUFFER_COMPLETE;
 return result;
}
static void attach(E t,E a,Attach64 obj){
 invalidateAtlas(which(t));auto& map=ex().fb[which(t)];if(map.count(a)&&map.at(a).copy)REAL(glDeleteTextures)(1,&map.at(a).copy);if(obj.name)map[a]=obj;else map.erase(a);update();
}
static void APIENTRY FramebufferRenderbuffer(E t,E a,E r,U id){
 if(!target(t)||r!=GL_RENDERBUFFER)return error(GL_INVALID_ENUM);
 if(!which(t)|| (id&&!EXT64(ISRENDERBUFFER,IsRenderbuffer)(id)))return error();
 Select tmp(t);
 detachPacked(which(t));
 auto put=[&](E point){
   U real=id;
   auto found=ex().stencil.find(id);
   if(point==GL_STENCIL_ATTACHMENT&&found!=ex().stencil.end())real=found->second;
   EXT64(FRAMEBUFFERRENDERBUFFER,FramebufferRenderbuffer)(GL_FRAMEBUFFER,point,r,real);
   attach(t,point,{id,true});
 };
 if(a==GL_DEPTH_STENCIL_ATTACHMENT){put(GL_DEPTH_ATTACHMENT);put(GL_STENCIL_ATTACHMENT);}
 else put(a);
}
static int roundSamples(I n){return n<=2?n:n<=4?4:8;}
static bool sizeOK(Grid64 g){
 init();if(g.w<0||g.h<0||g.n<0||g.d<1||g.d>256||g.w>ex().limit/g.x()||g.h>ex().limit/g.y()){error(GL_INVALID_VALUE);return false;}
 if(g.n>8){error();return false;}return true;
}
static void APIENTRY RenderbufferStorageMultisample(E t,I n,E fmt,I w,I h){
 if(t!=GL_RENDERBUFFER)return error(GL_INVALID_ENUM);
 Grid64 g{w,h,roundSamples(n),1,fmt};if(n>8)return error();if(!sizeOK(g))return;
 U id=get(GL_RENDERBUFFER_BINDING);if(!id)return error();
 auto& s=ex();
 auto create=EXT64(RENDERBUFFERSTORAGE,RenderbufferStorage);
 auto select=EXT64(BINDRENDERBUFFER,BindRenderbuffer);
 auto destroy=EXT64(DELETERENDERBUFFERS,DeleteRenderbuffers);
 // On EXT-only hardware the packed token may be rejected. Querying the
 // undefined allocation crashes some ICDs. Validate each operation first.
 auto failed=[](){
    auto e=REAL(glGetError)();if(!e)return false;
    error(e);return true;
 };
 failed(); // preserve an earlier ICD error in the layer's pending slot
 const bool split=fmt==GL_DEPTH24_STENCIL8||fmt==GL_DEPTH_STENCIL;
 U extra=0;
 if(split){
    auto& pool=s.freeStencil;
    auto slot=std::find_if(pool.begin(),pool.end(),[&](const auto& p){
        return p.w==w*g.x()&&p.h==h*g.y();
    });
    if(slot!=pool.end()){
       extra=slot->id;pool.erase(slot);
    }else{
       EXT64(GENRENDERBUFFERS,GenRenderbuffers)(1,&extra);
       if(failed()||!extra)return;
       select(t,extra);
       create(t,GL_STENCIL_INDEX8,w*g.x(),h*g.y());
       select(t,id);
       if(failed()){destroy(1,&extra);return;}
    }
 }
 create(t,split?GL_DEPTH_COMPONENT24:fmt,w*g.x(),h*g.y());
 if(failed()){if(extra)destroy(1,&extra);return;}
 I width=0;EXT64(GETRENDERBUFFERPARAMETERIV,GetRenderbufferParameteriv)(t,GL_RENDERBUFFER_WIDTH,&width);
 if(failed()||width!=w*g.x()){if(extra)destroy(1,&extra);return error(GL_OUT_OF_MEMORY);}
 auto old=s.stencil.find(id);
 if(split||old!=s.stencil.end()){
   for(auto& pair:s.fb){
      if(s.packedFrames.count(pair.first)&&s.packedFrames.at(pair.first)==id){bind(pair.first);detachPacked(pair.first);}
      auto it=pair.second.find(GL_STENCIL_ATTACHMENT);
      if(it!=pair.second.end()&&it->second.rb&&it->second.name==id){
        bind(pair.first);
        EXT64(FRAMEBUFFERRENDERBUFFER,FramebufferRenderbuffer)(GL_FRAMEBUFFER,GL_STENCIL_ATTACHMENT,t,split?extra:id);
      }
   }
   bind(s.draw);
   if(old!=s.stencil.end()){destroy(1,&old->second);s.stencil.erase(old);}
   if(split)s.stencil[id]=extra;
   retirePacked65(id);
 }
 s.rb[id]=g;update();
}
static void APIENTRY RenderbufferStorage(E t,E fmt,I w,I h){RenderbufferStorageMultisample(t,0,fmt,w,h);}
static void APIENTRY GetRenderbufferParameteriv(E t,E name,I* p){
 if(t==GL_RENDERBUFFER){
 auto id=get(GL_RENDERBUFFER_BINDING);auto it=ex().rb.find(id);
 if(it!=ex().rb.end()){auto g=it->second;
 if(ex().stencil.count(id)){
    if(name==GL_RENDERBUFFER_INTERNAL_FORMAT){*p=g.format;return;}
    if(name==GL_RENDERBUFFER_STENCIL_SIZE){
       auto select=EXT64(BINDRENDERBUFFER,BindRenderbuffer);select(t,ex().stencil.at(id));
       EXT64(GETRENDERBUFFERPARAMETERIV,GetRenderbufferParameteriv)(t,name,p);select(t,id);return;
    }
 }
 if(name==GL_RENDERBUFFER_SAMPLES){*p=g.n;return;}
 if(name==GL_RENDERBUFFER_WIDTH){*p=g.w;return;}if(name==GL_RENDERBUFFER_HEIGHT){*p=g.h;return;}}}
 EXT64(GETRENDERBUFFERPARAMETERIV,GetRenderbufferParameteriv)(t,name,p);
}
// Intel 8.15.10.2057 grows private memory with every STENCIL_INDEX8 storage
// call, even on an existing renderbuffer. Only recycle internal, unreferenced
// planes with exact dimensions. Bound to four planes and 4M pixels per RC.
static bool recycleStencil65(U name,U extra){
 auto& s=ex();
 auto it=s.rb.find(name);if(it==s.rb.end()||s.freeStencil.size()>=4)return false;
 for(auto& f:s.fb)for(auto& a:f.second)
    if(a.second.rb&&a.second.name==name)return false;
 auto g=it->second;I w=g.w*g.x(),h=g.h*g.y();
 if(w<1||h<1)return false;
 int64_t pixels=int64_t(w)*h;
 for(auto& p:s.freeStencil)pixels+=int64_t(p.w)*p.h;
 if(pixels>4194304)return false;
 s.freeStencil.push_back({extra,w,h});return true;
}
static void APIENTRY DeleteRenderbuffers(I n,const U* ids){
 EXT64(DELETERENDERBUFFERS,DeleteRenderbuffers)(n,ids);
 for(I i=0;i<n;++i){
   auto& s=ex();
   retirePacked65(ids[i]);
   for(auto it=s.packedFrames.begin();it!=s.packedFrames.end();)
      if(it->second==ids[i])it=s.packedFrames.erase(it);else ++it;
   auto st=s.stencil.find(ids[i]);
   if(st!=s.stencil.end()){
      if(!recycleStencil65(ids[i],st->second))EXT64(DELETERENDERBUFFERS,DeleteRenderbuffers)(1,&st->second);
      s.stencil.erase(st);
   }
   s.rb.erase(ids[i]);
   for(auto f:{s.draw,s.read}){
      auto b=s.fb.find(f);if(b==s.fb.end())continue;
      for(auto it=b->second.begin();it!=b->second.end();)
         if(it->second.rb&&it->second.name==ids[i])it=b->second.erase(it);else ++it;
   }
 }
 update();
}
static void APIENTRY GetMultisamplefv(E name,U i,F* p){
 if(name!=GL_SAMPLE_POSITION)return error(GL_INVALID_ENUM);
 Grid64 g=ex().grid;if(i>=U(g.n))return error(GL_INVALID_VALUE);
 p[0]=(i%g.x()+.5f)/g.x();p[1]=(i/g.x()+.5f)/g.y();
}
static void APIENTRY SampleMaski(U i,U mask){if(i)return error(GL_INVALID_VALUE);ex().mask=mask;}
static int slot(E t){return t==GL_TEXTURE_2D_MULTISAMPLE?0:t==GL_TEXTURE_2D_MULTISAMPLE_ARRAY?1:t==GL_TEXTURE_BUFFER?2:t==GL_TEXTURE_2D_ARRAY?3:-1;}
static void APIENTRY ActiveTexture(E unit){
 ICD64(ACTIVETEXTURE,ActiveTexture)(unit);
 if(unit>=GL_TEXTURE0&&unit-GL_TEXTURE0<64&&unit-GL_TEXTURE0<U(get(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS)))ex().unit=unit-GL_TEXTURE0;
}
static void params(){
 for(E n:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})REAL(glTexParameteri)(GL_TEXTURE_2D,n,GL_NEAREST);
 for(E n:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})REAL(glTexParameteri)(GL_TEXTURE_2D,n,GL_CLAMP_TO_EDGE);
}
static void APIENTRY TexImage3DMultisample(E t,I n,E fmt,I w,I h,I d,B fixed);
static void storage(E t,I n,E fmt,I w,I h,I d,B fixed){
 if(n<=0||w<=0||h<=0)return error(GL_INVALID_VALUE);
 if(n>8)return error();
 Grid64 g{w,h,roundSamples(n),d,fmt,fixed};if(!sizeOK(g))return;
 if(fmt!=GL_RGBA8&&fmt!=GL_RGB8&&fmt!=GL_RGBA&&fmt!=GL_RGB&&fmt!=GL_RGBA8UI&&fmt!=GL_RGBA8I)return error(GL_INVALID_ENUM);
 auto& s=ex();U id=s.ms[slot(t)][s.unit];if(!id)return error();auto& im=s.tex[id];
 U old=get(GL_TEXTURE_BINDING_2D),pbo=current->pbo?get(GL_PIXEL_UNPACK_BUFFER_BINDING):0;
 if(pbo)current->bindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
 std::vector<U> layers(d);
 REAL(glGenTextures)(d,layers.data());
 bool good=true;
 for(auto j:layers){
 REAL(glBindTexture)(GL_TEXTURE_2D,j);params();
 REAL(glTexImage2D)(GL_TEXTURE_2D,0,fmt==GL_RGB8||fmt==GL_RGB?GL_RGB8:GL_RGBA8,w*g.x(),h*g.y(),0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
 I width=0;REAL(glGetTexLevelParameteriv)(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&width);if(width!=w*g.x()){good=false;break;}
 }
 REAL(glBindTexture)(GL_TEXTURE_2D,old);if(pbo)current->bindBuffer(GL_PIXEL_UNPACK_BUFFER,pbo);
 if(!good){REAL(glDeleteTextures)(d,layers.data());return error(GL_OUT_OF_MEMORY);}
 if(im.atlas){REAL(glDeleteTextures)(1,&im.atlas);im.atlas=0;}std::swap(layers,im.layers);static_cast<Grid64&>(im)=g;
 for(auto& fb:s.fb)for(auto& a:fb.second)if(!a.second.rb&&a.second.name==id){
 bind(fb.first);I k=a.second.layer;
 EXT64(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,a.first,GL_TEXTURE_2D,k<d?im.layers[k]:0,0);
 }
 bind(s.draw);if(!layers.empty())REAL(glDeleteTextures)(layers.size(),layers.data());update();
}
static void APIENTRY TexImage2DMultisample(E t,I n,E fmt,I w,I h,B fixed){
 if(t!=GL_TEXTURE_2D_MULTISAMPLE)return error(GL_INVALID_ENUM);storage(t,n,fmt,w,h,1,fixed);
}
static void APIENTRY TexImage3DMultisample(E t,I n,E fmt,I w,I h,I d,B fixed){
 if(t!=GL_TEXTURE_2D_MULTISAMPLE_ARRAY)return error(GL_INVALID_ENUM);storage(t,n,fmt,w,h,d,fixed);
}
static void APIENTRY FramebufferTexture2D(E t,E a,E tt,U id,I level){
 if(!target(t))return error(GL_INVALID_ENUM);if(!which(t))return error();
 Select tmp(t);detachPacked(which(t));U real=id;
 if(tt==GL_TEXTURE_2D_MULTISAMPLE){
 if(level!=0)return error(GL_INVALID_VALUE);
 if(id){auto it=ex().tex.find(id);if(it==ex().tex.end()||it->second.target!=tt||it->second.layers.empty())return error();real=it->second.layers[0];}
 tt=GL_TEXTURE_2D;
 }
 EXT64(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,a,tt,real,level);
 attach(t,a,{id,false,0,0,level});
}
#include "array64.hpp"
#include "slice64.hpp"
static void APIENTRY FramebufferTextureLayer(E t,E a,U id,I level,I k){
 if(!target(t))return error(GL_INVALID_ENUM);
 if(!id)return FramebufferTexture2D(t,a,GL_TEXTURE_2D,0,0);
 auto it=ex().tex.find(id);if(it==ex().tex.end()||it->second.target==GL_TEXTURE_2D_ARRAY)return FramebufferTexture3D(t,a,GL_TEXTURE_3D,id,level,k);if(it->second.target!=GL_TEXTURE_2D_MULTISAMPLE_ARRAY)return error();
 if(level||k<0||k>=it->second.d)return error(GL_INVALID_VALUE);
 if(!which(t)||it->second.layers.empty())return error();
 Select tmp(t);detachPacked(which(t));EXT64(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,a,GL_TEXTURE_2D,it->second.layers[k],0);
 attach(t,a,{id,false,k});
}
static void APIENTRY FramebufferTexture(E t,E a,U id,I level){
 auto it=ex().tex.find(id);if(it!=ex().tex.end()&&it->second.d>1)return error();
 FramebufferTexture2D(t,a,it==ex().tex.end()?GL_TEXTURE_2D:it->second.target,id,level);
}
#include "resolve64.hpp"
#include "indexedcolor64.hpp"
#include "integer64.hpp"
#include "virtual64.hpp"
#include "block64.hpp"
#include "feedback64.hpp"
#include "attributes64.hpp"
#include "index64.hpp"
#include "atlas64.hpp"
#include "draw64.hpp"
}
#include "exports64.hpp"
