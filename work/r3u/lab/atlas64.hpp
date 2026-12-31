// Resolve the layer address without a CPU readback. Populate the sampler
// atlas lazily, only after a tracked framebuffer write.
static bool atlas(Image64& im){
 auto& s=ex();if(im.layers.empty()||im.h*im.y()>s.limit/im.d)return false;
 if(!im.atlas){
  REAL(glGenTextures)(1,&im.atlas);REAL(glBindTexture)(GL_TEXTURE_2D,im.atlas);params();
  I pbo=current->pbo?get(GL_PIXEL_UNPACK_BUFFER_BINDING):0;
  if(pbo)current->bindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
  REAL(glTexImage2D)(GL_TEXTURE_2D,0,GL_RGBA8,im.w*im.x(),im.h*im.y()*im.d,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
  if(pbo)current->bindBuffer(GL_PIXEL_UNPACK_BUFFER,pbo);
  im.dirty=true;
 }else REAL(glBindTexture)(GL_TEXTURE_2D,im.atlas);
 if(!im.dirty)return true;
 U f=0;EXT64(GENFRAMEBUFFERS,GenFramebuffers)(1,&f);bind(f);
 bool valid=true;
 for(int k=0;k<im.d;k++){
 U owner=0;E attachment=GL_COLOR_ATTACHMENT0;
 for(auto& fb:s.fb)for(auto& entry:fb.second){
 auto& q=entry.second;
 if(q.rb||q.layer!=k)continue;
 auto it=s.tex.find(q.name);
 if(it!=s.tex.end()&& &it->second==&im){owner=fb.first;attachment=entry.first;}
 }
 // Prefer an existing framebuffer for this layer to avoid reattachment.
 bind(owner?owner:f);
 if(!owner)EXT64(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,im.layers[k],0);
 if(EXT64(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){valid=false;break;}
 I previousRead=get(GL_READ_BUFFER);REAL(glReadBuffer)(attachment);
 REAL(glCopyTexSubImage2D)(GL_TEXTURE_2D,0,0,k*im.h*im.y(),0,0,im.w*im.x(),im.h*im.y());REAL(glReadBuffer)(previousRead);
 }
 bind(s.draw);EXT64(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&f);im.dirty=!valid;return valid;
}