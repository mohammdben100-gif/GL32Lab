// EXT_framebuffer_object rejects this driver's RGBA8 3D attachment.
// Render into a 2D image and copy only the modified slice on a target change.
static void flushSlices(U fb){
 auto& s=ex();auto it=s.fb.find(fb);if(it==s.fb.end())return;
 for(auto& obj:it->second){
 auto& a=obj.second;if(!a.copy)continue;
 I previous=get(GL_TEXTURE_BINDING_3D);REAL(glBindTexture)(GL_TEXTURE_3D,a.name);
 I w=0,h=0;REAL(glGetTexLevelParameteriv)(GL_TEXTURE_3D,a.level,GL_TEXTURE_WIDTH,&w);
 REAL(glGetTexLevelParameteriv)(GL_TEXTURE_3D,a.level,GL_TEXTURE_HEIGHT,&h);
 I read=get(GL_READ_BUFFER);REAL(glReadBuffer)(obj.first);
 ICD64(COPYTEXSUBIMAGE3D,CopyTexSubImage3D)(GL_TEXTURE_3D,a.level,0,0,a.layer,0,0,w,h);
 REAL(glReadBuffer)(read);REAL(glBindTexture)(GL_TEXTURE_3D,previous);
 }
}
static void APIENTRY FramebufferTexture3D(E t,E a,E tt,U id,I level,I k){
 if(!target(t)||tt!=GL_TEXTURE_3D)return error(GL_INVALID_ENUM);
 if(!id)return FramebufferTexture2D(t,a,GL_TEXTURE_2D,0,0);
 if(!which(t)||!REAL(glIsTexture)(id)||a<GL_COLOR_ATTACHMENT0||a>=GL_COLOR_ATTACHMENT0+U(current->maxDraw))return error();
 if(level<0||k<0)return error(GL_INVALID_VALUE);
 Select swap(t);flushSlices(which(t));I old3=get(GL_TEXTURE_BINDING_3D),old2=get(GL_TEXTURE_BINDING_2D);
 REAL(glBindTexture)(GL_TEXTURE_3D,id);
 auto dim=[&](E name){I x=0;REAL(glGetTexLevelParameteriv)(GL_TEXTURE_3D,level,name,&x);return x;};
 int w=dim(GL_TEXTURE_WIDTH),h=dim(GL_TEXTURE_HEIGHT),d=dim(GL_TEXTURE_DEPTH),fmt=dim(GL_TEXTURE_INTERNAL_FORMAT);
 if(w<=0||h<=0||k>=d||uint64_t(w)*h*d>16777216||(fmt!=GL_RGBA8&&fmt!=GL_RGBA)){
 REAL(glBindTexture)(GL_TEXTURE_3D,old3);return error(k>=d?GL_INVALID_VALUE:GL_INVALID_OPERATION);}
 std::vector<GLubyte> data(size_t(w)*h*d*4);
 REAL(glPushClientAttrib)(GL_CLIENT_PIXEL_STORE_BIT);
 if(current->pbo){current->bindBuffer(GL_PIXEL_PACK_BUFFER,0);current->bindBuffer(GL_PIXEL_UNPACK_BUFFER,0);}
 for(E p:{GL_PACK_ROW_LENGTH,GL_PACK_SKIP_PIXELS,GL_PACK_SKIP_ROWS,GL_PACK_SKIP_IMAGES,GL_PACK_IMAGE_HEIGHT,GL_UNPACK_ROW_LENGTH,GL_UNPACK_SKIP_PIXELS,GL_UNPACK_SKIP_ROWS})REAL(glPixelStorei)(p,0);
 REAL(glPixelStorei)(GL_PACK_ALIGNMENT,1);REAL(glPixelStorei)(GL_UNPACK_ALIGNMENT,1);
 REAL(glGetTexImage)(GL_TEXTURE_3D,level,GL_RGBA,GL_UNSIGNED_BYTE,data.data());REAL(glBindTexture)(GL_TEXTURE_3D,old3);
 U tex=0;REAL(glGenTextures)(1,&tex);REAL(glBindTexture)(GL_TEXTURE_2D,tex);params();
 REAL(glTexImage2D)(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,data.data()+size_t(w)*h*k*4);
 REAL(glBindTexture)(GL_TEXTURE_2D,old2);REAL(glPopClientAttrib)();
 EXT64(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,a,GL_TEXTURE_2D,tex,0);
 attach(t,a,{id,false,k,tex,level});
}
static void APIENTRY GetFramebufferAttachmentParameteriv(E t,E a,E name,I* p){
 if(!target(t))return error(GL_INVALID_ENUM);auto& m=ex().fb[which(t)];auto it=m.find(a);
 if(a==GL_DEPTH_STENCIL_ATTACHMENT){
    it=m.find(GL_DEPTH_ATTACHMENT);auto st=m.find(GL_STENCIL_ATTACHMENT);
    if((it==m.end())!=(st==m.end())||(it!=m.end()&&(it->second.name!=st->second.name||it->second.rb!=st->second.rb)))return error();
    a=GL_DEPTH_ATTACHMENT;
 }
 if(it!=m.end()&&it->second.rb&&name==GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME){*p=it->second.name;return;}
 if(it!=m.end()&&!it->second.rb){
 if(name==GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME){*p=it->second.name;return;}
 if(name==GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LAYER){*p=it->second.layer;return;}
 if(name==GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL){*p=it->second.level;return;}}
 Select swap(t);EXT64(GETFRAMEBUFFERATTACHMENTPARAMETERIV,GetFramebufferAttachmentParameteriv)(GL_FRAMEBUFFER,a,name,p);
}
