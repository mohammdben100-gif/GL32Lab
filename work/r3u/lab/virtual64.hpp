// Legacy buffers still live on the driver. Temporarily borrow ARRAY_BUFFER
// when a 3.x target is selected and restore the caller's binding afterwards.
static int bank(E t){
 switch(t){case GL_UNIFORM_BUFFER:return 0;case GL_TRANSFORM_FEEDBACK_BUFFER:return 1;case GL_TEXTURE_BUFFER:return 2;default:return -1;}
}
struct BufferScope{
 U prev;bool active;
 BufferScope(U id):prev(current->array),active(prev!=id){if(active)current->bindBuffer(GL_ARRAY_BUFFER,id);}
 ~BufferScope(){if(active)current->bindBuffer(GL_ARRAY_BUFFER,prev);}
};
static I bytes(U b){BufferScope tmp(b);I n=0;current->parameterFn(GL_ARRAY_BUFFER,GL_BUFFER_SIZE,&n);return n;}
static void APIENTRY BindBuffer(E t,U id){
 int b=bank(t);if(b<0)return bindBuffer(t,id);
 if(id){BufferScope tmp(id);}ex().generic[b]=id;
}
static void APIENTRY DeleteBuffers(I n,const U* ids){
 for(I k=0;k<n;k++){
 auto& s=ex();for(auto& b:s.generic)if(b==ids[k])b=0;
 for(auto& bank:s.indexed)for(auto& entry:bank)if(entry.id==ids[k])entry={};
 for(auto& pair:s.tex)if(pair.second.buffer==ids[k])pair.second.buffer=0;
 }
 delBuffers(n,ids);
}
static void APIENTRY BufferData(E t,GLsizeiptr n,const void* p,E usage){
 ex().generation++;int b=bank(t);if(b<0)return wrappedBufferData(t,n,p,usage);
 BufferScope tmp(ex().generic[b]);current->dataFn(GL_ARRAY_BUFFER,n,p,usage);ex().generation++;
}
static void APIENTRY BufferSubData(E t,GLintptr offset,GLsizeiptr n,const void* p){
 int b=bank(t);auto fn=ICD64(BUFFERSUBDATA,BufferSubData);ex().generation++;
 if(b<0)return fn(t,offset,n,p);BufferScope tmp(ex().generic[b]);fn(GL_ARRAY_BUFFER,offset,n,p);
}
static void APIENTRY GetBufferSubData(E t,GLintptr offset,GLsizeiptr n,void* p){
 int b=bank(t);auto fn=ICD64(GETBUFFERSUBDATA,GetBufferSubData);
 if(b<0)return fn(t,offset,n,p);BufferScope tmp(ex().generic[b]);fn(GL_ARRAY_BUFFER,offset,n,p);
}
static void APIENTRY GetBufferParameteriv(E t,E name,I* v){
 int b=bank(t);if(b<0)return rangeParam(t,name,v);BufferScope tmp(ex().generic[b]);current->parameterFn(GL_ARRAY_BUFFER,name,v);
}
static void setRange(E t,U i,U id,GLintptr offset,GLsizeiptr size,bool base){
 int b=bank(t);if(b<0||b==2)return error(GL_INVALID_ENUM);
 if(i>=(b==0?36u:4u))return error(GL_INVALID_VALUE);
 if(b==1&&ex().capturing)return error();
 if(id&&(!ICD64(ISBUFFER,IsBuffer)(id)))return error();
 if(id&&!base&&(offset<0||offset%4||size<=0||(b==1&&size%4)))return error(GL_INVALID_VALUE);
 ex().generic[b]=id;ex().generation++;ex().indexed[b][i]={id,id?offset:0,id?size:0,base};
}
static void APIENTRY BindBufferRange(E t,U i,U id,GLintptr offset,GLsizeiptr size){setRange(t,i,id,offset,size,false);}
static void APIENTRY BindBufferBase(E t,U i,U id){setRange(t,i,id,0,0,true);}
static bool queryBuffer(E name,U i,GLint64* p){
 int b=name==GL_UNIFORM_BUFFER_BINDING||name==GL_UNIFORM_BUFFER_START||name==GL_UNIFORM_BUFFER_SIZE?0:
 name==GL_TRANSFORM_FEEDBACK_BUFFER_BINDING||name==GL_TRANSFORM_FEEDBACK_BUFFER_START||name==GL_TRANSFORM_FEEDBACK_BUFFER_SIZE?1:-1;
 if(b<0)return false;
 if(i>=(b?4u:36u)){error(GL_INVALID_VALUE);return true;}
 auto& q=ex().indexed[b][i];
 if(name==GL_UNIFORM_BUFFER_BINDING||name==GL_TRANSFORM_FEEDBACK_BUFFER_BINDING)*p=q.id;
 else if(name==GL_UNIFORM_BUFFER_START||name==GL_TRANSFORM_FEEDBACK_BUFFER_START)*p=q.offset;
 else *p=q.size;
 return true;
}
static void APIENTRY GetInteger64i_v(E name,U i,GLint64* p){
 if(!queryBuffer(name,i,p))error(GL_INVALID_ENUM);
}
static void APIENTRY TexBuffer(E t,E fmt,U id){
 if(t!=GL_TEXTURE_BUFFER||(fmt!=GL_RGBA8&&fmt!=GL_RGBA32F))return error(GL_INVALID_ENUM);
 auto& s=ex();U name=s.ms[2][s.unit];if(!name||(id&&!ICD64(ISBUFFER,IsBuffer)(id)))return error();
 auto& im=s.tex[name];im.buffer=id;im.format=fmt;im.stamp=0;
 if(!id){im.w=im.h=im.texels=0;return;}
 if(im.layers.empty()){im.layers.resize(1);REAL(glGenTextures)(1,im.layers.data());}
}
static bool uploadTexture(Image64& im){
 if(!im.buffer)return false;
 if(im.stamp==ex().generation)return true;
 I unit=im.format==GL_RGBA8?4:16;
 I pixels=std::min(bytes(im.buffer)/unit,65536);
 if(pixels<=0)return false;
 I w=std::min(pixels,std::min(4096,get(GL_MAX_TEXTURE_SIZE)));
 if(w<=0)return false;
 I h=(pixels+w-1)/w;
 if(!current->pbo)return false;
 I old=get(GL_PIXEL_UNPACK_BUFFER_BINDING);
 REAL(glPushClientAttrib)(GL_CLIENT_PIXEL_STORE_BIT);
 for(E n:{GL_UNPACK_ROW_LENGTH,GL_UNPACK_SKIP_PIXELS,GL_UNPACK_SKIP_ROWS,GL_UNPACK_SWAP_BYTES})REAL(glPixelStorei)(n,0);
 REAL(glPixelStorei)(GL_UNPACK_ALIGNMENT,1);
 E type=im.format==GL_RGBA8?GL_UNSIGNED_BYTE:GL_FLOAT;
 if(im.w!=w||im.h!=h||im.storageFormat!=im.format){
   current->bindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
   params();REAL(glTexImage2D)(GL_TEXTURE_2D,0,im.format,w,h,0,GL_RGBA,type,nullptr);
   im.storageFormat=im.format;
 }
 current->bindBuffer(GL_PIXEL_UNPACK_BUFFER,im.buffer);
 static const auto copy=reinterpret_cast<decltype(&::glTexSubImage2D)>(GetProcAddress(systemDll,"glTexSubImage2D"));
 copy(GL_TEXTURE_2D,0,0,0,w,pixels/w,GL_RGBA,type,nullptr);
 if(pixels%w)copy(GL_TEXTURE_2D,0,0,pixels/w,pixels%w,1,GL_RGBA,type,
                  reinterpret_cast<const void*>(uintptr_t(pixels-pixels%w)*unit));
 current->bindBuffer(GL_PIXEL_UNPACK_BUFFER,old);REAL(glPopClientAttrib)();
 im.w=w;im.h=h;im.texels=pixels;im.stamp=ex().generation;return true;
}
