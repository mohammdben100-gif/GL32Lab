#include "vertex65.hpp"
struct Draw{
 Vertex65 ids;
 bool stipple=false,valid=true;
 struct Saved{I unit;U old;E target=GL_TEXTURE_2D;};Saved saved[16];int used=0;
 Draw(E mode,I first,I n,E indexType=0,const void* indices=nullptr){
 if(traceOn65)trace65("draw","elements-or-arrays",mode,n,indexType);
 if(!enabled())return;
 if(ex().incompleteSamples){error(GL_INVALID_FRAMEBUFFER_OPERATION);valid=false;return;}
 if(current->testProfile==1 && (current->nativeVao?get(GL_VERTEX_ARRAY_BINDING)==0:!current->vao)){
     error();valid=false;return;
 }
 auto& s=ex();auto& g=s.grid;
 if(!s.programs.empty()){
    U p=get(GL_CURRENT_PROGRAM);auto it=s.programs.find(p);
    if(it!=s.programs.end()){
       auto& meta=it->second;
       if((meta.geometry&&mode!=GL_TRIANGLES)||!uploadBlocks(meta)||
         (meta.vertexSlot>=0&&!ids.apply(meta.vertexSlot,first,n,indexType,indices))){error();valid=false;return;}
    }
 }
 if(!s.slots.empty()){
   U p=get(GL_CURRENT_PROGRAM);auto found=s.slots.find(p);
   if(found!=s.slots.end())for(auto& slot:found->second){
     I unit=0;ICD64(GETUNIFORMIV,GetUniformiv)(p,slot.location,&unit);
     if(unit<0||unit>=16||used>=16){error();valid=false;break;}
     ICD64(ACTIVETEXTURE,ActiveTexture)(GL_TEXTURE0+unit);U old=get(GL_TEXTURE_BINDING_2D);
     if(slot.type==4){
       U id=s.ms[3][unit];auto it=s.tex.find(id);if(!id||it==s.tex.end()){error();valid=false;break;}
       saved[used++]={unit,U(get(GL_TEXTURE_BINDING_3D)),GL_TEXTURE_3D};REAL(glBindTexture)(GL_TEXTURE_3D,id);
       auto& im=it->second;ICD64(UNIFORM4F,Uniform4f)(slot.info,im.w,im.h,im.d,0);
     }else if(slot.type==3){
       I w=0,h=0;REAL(glGetTexLevelParameteriv)(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&w);REAL(glGetTexLevelParameteriv)(GL_TEXTURE_2D,0,GL_TEXTURE_HEIGHT,&h);
       ICD64(UNIFORM4F,Uniform4f)(slot.info,w,h,1,1);
     }else{
       auto it=s.tex.find(s.ms[slot.type][unit]);
       if(it==s.tex.end()||it->second.layers.empty()){error();valid=false;break;}
       auto& m=it->second;
       if(slot.integerFormat&&m.format!=slot.integerFormat){error();valid=false;break;}
       saved[used++]={unit,old};
       if(slot.type==1){if(!atlas(m)){error();valid=false;break;}ICD64(UNIFORM4F,Uniform4f)(slot.info,m.w,m.h,m.d,m.n);continue;}
       REAL(glBindTexture)(GL_TEXTURE_2D,m.layers[0]);if(slot.type==2&&!uploadTexture(m)){error();valid=false;break;}
       ICD64(UNIFORM4F,Uniform4f)(slot.info,m.w,m.h,slot.type==2?m.texels:m.x(),m.y());
     }
   }
   if(found!=s.slots.end())ICD64(ACTIVETEXTURE,ActiveTexture)(GL_TEXTURE0+s.unit);
 }
 if(!s.maskEnabled||!g.n||s.mask==~0u)return;
 GLubyte m[128]={};
 for(int y=0;y<32;y++)for(int x=0;x<32;x++)if((s.mask>>((y%g.y())*g.x()+x%g.x()))&1)m[4*(31-y)+x/8]|=128>>(x%8);
 stipple=true;REAL(glPushAttrib)(GL_POLYGON_BIT|GL_POLYGON_STIPPLE_BIT);
 REAL(glPushClientAttrib)(GL_CLIENT_PIXEL_STORE_BIT);
 if(current->pbo)current->bindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
 for(E p:{GL_UNPACK_LSB_FIRST,GL_UNPACK_ROW_LENGTH,GL_UNPACK_SKIP_PIXELS,GL_UNPACK_SKIP_ROWS})REAL(glPixelStorei)(p,0);
 REAL(glPixelStorei)(GL_UNPACK_ALIGNMENT,1);REAL(glPolygonStipple)(m);REAL(glEnable)(GL_POLYGON_STIPPLE);REAL(glPopClientAttrib)();
 }
 ~Draw(){
 if(used){while(used){auto v=saved[--used];ICD64(ACTIVETEXTURE,ActiveTexture)(GL_TEXTURE0+v.unit);REAL(glBindTexture)(v.target,v.old);}
 ICD64(ACTIVETEXTURE,ActiveTexture)(GL_TEXTURE0+ex().unit);}
 if(stipple)REAL(glPopAttrib)();}
};
extern "C" void APIENTRY hook_glDrawArrays(E t,I first,I n){Draw d(t,first,n);if(!d.valid)return;if(enabled()){if(!capture(t,first,n))return error();if(ex().discard)return;}
 PackedPass65 surface(true);if(!surface.valid)return;
 colorPasses(false,[&](){if(enabled()&&first>=0&&indexPath(t))return indexed(t,n,GL_UNSIGNED_INT,nullptr,first);REAL(glDrawArrays)(t,first,n);});}
extern "C" void APIENTRY hook_glDrawElements(E t,I n,E type,const void* p){Draw d(t,0,n,type,p);if(!d.valid)return;if(enabled()){if(ex().capturing)return error();if(ex().discard)return;}
 PackedPass65 surface(true);if(!surface.valid)return;
 colorPasses(false,[&](){if(enabled()&&(ex().restart||indexPath(t)))return indexed(t,n,type,p);REAL(glDrawElements)(t,n,type,p);});}
