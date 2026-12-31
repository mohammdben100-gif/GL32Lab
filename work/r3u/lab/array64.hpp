// Use normalized R coordinates at the centres of 3D slices. Only base
// level is supported because the depth of GL2 mipmaps shrinks with LOD.
struct ArrayScope{
 I previous;
 ArrayScope():previous(get(GL_TEXTURE_BINDING_3D)){REAL(glBindTexture)(GL_TEXTURE_3D,ex().ms[3][ex().unit]);}
 ~ArrayScope(){REAL(glBindTexture)(GL_TEXTURE_3D,previous);}
};
static void APIENTRY TexImage3D(E target,I level,I fmt,I w,I h,I d,I border,E format,E type,const void* data){
 auto fn=ICD64(TEXIMAGE3D,TexImage3D);
 if(target!=GL_TEXTURE_2D_ARRAY)return fn(target,level,fmt,w,h,d,border,format,type,data);
 if(level||border||w<0||h<0||d<0||d>get(GL_MAX_3D_TEXTURE_SIZE))return error(GL_INVALID_VALUE);
 U id=ex().ms[3][ex().unit];if(!id)return error();
 ArrayScope tmp;
 fn(GL_TEXTURE_3D,level,fmt,w,h,d,border,format,type,data);
 I width=0;REAL(glGetTexLevelParameteriv)(GL_TEXTURE_3D,0,GL_TEXTURE_WIDTH,&width);
 if(width==w){auto& im=ex().tex[id];im.w=w;im.h=h;im.d=d;im.format=fmt;}
}
static void APIENTRY TexSubImage3D(E t,I level,I x,I y,I z,I w,I h,I d,E fmt,E type,const void* data){
 auto fn=ICD64(TEXSUBIMAGE3D,TexSubImage3D);
 if(t!=GL_TEXTURE_2D_ARRAY)return fn(t,level,x,y,z,w,h,d,fmt,type,data);
 if(level)return error(GL_INVALID_VALUE);
 ArrayScope tmp;fn(GL_TEXTURE_3D,level,x,y,z,w,h,d,fmt,type,data);
}
extern "C" void APIENTRY hook_glTexParameteri(E t,E key,I v){
 if(canGrid()&&t==GL_TEXTURE_2D_ARRAY){ArrayScope tmp;REAL(glTexParameteri)(GL_TEXTURE_3D,key,v);return;}
 REAL(glTexParameteri)(t,key,v);
}
extern "C" void APIENTRY hook_glGetTexImage(E t,I level,E fmt,E type,void* data){
 if(canGrid()&&t==GL_TEXTURE_2D_ARRAY){ArrayScope tmp;REAL(glGetTexImage)(GL_TEXTURE_3D,level,fmt,type,data);return;}
 REAL(glGetTexImage)(t,level,fmt,type,data);
}
