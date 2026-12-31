#pragma once
namespace gpu {
static void texcoord(E unit,F x,F y=0,F z=0,F w=1){
    if(unit<GL_TEXTURE0||unit>=GL_TEXTURE0+8){fail(GL_INVALID_ENUM);return;}
    c->fixed.uv[unit-GL_TEXTURE0]={x,y,z,w};
}
static void APIENTRY dAlphaFunc(E e,F v){
    if(e<GL_NEVER||e>GL_ALWAYS){fail(GL_INVALID_ENUM);return;}
    c->fixed.alphaFunc=e;c->fixed.alphaRef=std::clamp(v,0.f,1.f);
}
static void APIENTRY dTexEnvi(E t,E p,I v){
    if(t!=GL_TEXTURE_ENV||p!=GL_TEXTURE_ENV_MODE||(v!=GL_MODULATE&&v!=GL_ADD&&v!=GL_REPLACE)){fail(GL_INVALID_ENUM);return;}
    if(c->unit){fail();return;}c->fixed.env=v;
}
static void APIENTRY dTexEnvf(E t,E p,F v){dTexEnvi(t,p,I(v));}
static void APIENTRY dTexEnviv(E t,E p,const I* v){dTexEnvi(t,p,*v);}
static void APIENTRY dTexEnvfv(E t,E p,const F* v){dTexEnvf(t,p,*v);}
static void APIENTRY dGetTexEnviv(E t,E p,I* v){
    if(t!=GL_TEXTURE_ENV||p!=GL_TEXTURE_ENV_MODE){fail(GL_INVALID_ENUM);return;}
    if(c->unit){fail();return;}*v=c->fixed.env;
}
static void APIENTRY dGetTexEnvfv(E t,E p,F* v){I i=0;dGetTexEnviv(t,p,&i);*v=F(i);}
static void APIENTRY dFogf(E p,F v){
    auto& k=c->fixed;
    if(p==GL_FOG_START)k.fogStart=v;
    else if(p==GL_FOG_END)k.fogEnd=v;
    else if(p==GL_FOG_DENSITY){if(v<0){fail(GL_INVALID_VALUE);return;}k.density=v;}
    else if(p==GL_FOG_MODE&&(v==GL_LINEAR||v==GL_EXP||v==GL_EXP2))k.fogMode=E(v);
    else if(p==GL_FOG_COORD_SRC&&(v==GL_FOG_COORD||v==GL_FRAGMENT_DEPTH))k.source=E(v);
    else fail(GL_INVALID_ENUM);
}
static void APIENTRY dFogi(E p,I v){dFogf(p,F(v));}
static void APIENTRY dFogfv(E p,const F* v){if(p!=GL_FOG_COLOR){dFogf(p,*v);return;}for(int i=0;i<4;i++)c->fixed.fogColor[i]=std::clamp(v[i],0.f,1.f);}
static void APIENTRY dFogiv(E p,const I* v){if(p!=GL_FOG_COLOR){dFogi(p,*v);return;}for(int i=0;i<4;i++)c->fixed.fogColor[i]=std::clamp(channel(v[i]),0.f,1.f);}
static void APIENTRY dTexCoord1d(GLdouble x){texcoord(GL_TEXTURE0,F(x));}
static void APIENTRY dTexCoord1dv(const GLdouble* a){texcoord(GL_TEXTURE0,F(a[0]));}
static void APIENTRY dTexCoord1f(GLfloat x){texcoord(GL_TEXTURE0,F(x));}
static void APIENTRY dTexCoord1fv(const GLfloat* a){texcoord(GL_TEXTURE0,F(a[0]));}
static void APIENTRY dTexCoord1i(GLint x){texcoord(GL_TEXTURE0,F(x));}
static void APIENTRY dTexCoord1iv(const GLint* a){texcoord(GL_TEXTURE0,F(a[0]));}
static void APIENTRY dTexCoord1s(GLshort x){texcoord(GL_TEXTURE0,F(x));}
static void APIENTRY dTexCoord1sv(const GLshort* a){texcoord(GL_TEXTURE0,F(a[0]));}
static void APIENTRY dTexCoord2d(GLdouble x,GLdouble y){texcoord(GL_TEXTURE0,F(x),F(y));}
static void APIENTRY dTexCoord2dv(const GLdouble* a){texcoord(GL_TEXTURE0,F(a[0]),F(a[1]));}
static void APIENTRY dTexCoord2f(GLfloat x,GLfloat y){texcoord(GL_TEXTURE0,F(x),F(y));}
static void APIENTRY dTexCoord2fv(const GLfloat* a){texcoord(GL_TEXTURE0,F(a[0]),F(a[1]));}
static void APIENTRY dTexCoord2i(GLint x,GLint y){texcoord(GL_TEXTURE0,F(x),F(y));}
static void APIENTRY dTexCoord2iv(const GLint* a){texcoord(GL_TEXTURE0,F(a[0]),F(a[1]));}
static void APIENTRY dTexCoord2s(GLshort x,GLshort y){texcoord(GL_TEXTURE0,F(x),F(y));}
static void APIENTRY dTexCoord2sv(const GLshort* a){texcoord(GL_TEXTURE0,F(a[0]),F(a[1]));}
static void APIENTRY dTexCoord3d(GLdouble x,GLdouble y,GLdouble z){texcoord(GL_TEXTURE0,F(x),F(y),F(z));}
static void APIENTRY dTexCoord3dv(const GLdouble* a){texcoord(GL_TEXTURE0,F(a[0]),F(a[1]),F(a[2]));}
static void APIENTRY dTexCoord3f(GLfloat x,GLfloat y,GLfloat z){texcoord(GL_TEXTURE0,F(x),F(y),F(z));}
static void APIENTRY dTexCoord3fv(const GLfloat* a){texcoord(GL_TEXTURE0,F(a[0]),F(a[1]),F(a[2]));}
static void APIENTRY dTexCoord3i(GLint x,GLint y,GLint z){texcoord(GL_TEXTURE0,F(x),F(y),F(z));}
static void APIENTRY dTexCoord3iv(const GLint* a){texcoord(GL_TEXTURE0,F(a[0]),F(a[1]),F(a[2]));}
static void APIENTRY dTexCoord3s(GLshort x,GLshort y,GLshort z){texcoord(GL_TEXTURE0,F(x),F(y),F(z));}
static void APIENTRY dTexCoord3sv(const GLshort* a){texcoord(GL_TEXTURE0,F(a[0]),F(a[1]),F(a[2]));}
static void APIENTRY dTexCoord4d(GLdouble x,GLdouble y,GLdouble z,GLdouble w){texcoord(GL_TEXTURE0,F(x),F(y),F(z),F(w));}
static void APIENTRY dTexCoord4dv(const GLdouble* a){texcoord(GL_TEXTURE0,F(a[0]),F(a[1]),F(a[2]),F(a[3]));}
static void APIENTRY dTexCoord4f(GLfloat x,GLfloat y,GLfloat z,GLfloat w){texcoord(GL_TEXTURE0,F(x),F(y),F(z),F(w));}
static void APIENTRY dTexCoord4fv(const GLfloat* a){texcoord(GL_TEXTURE0,F(a[0]),F(a[1]),F(a[2]),F(a[3]));}
static void APIENTRY dTexCoord4i(GLint x,GLint y,GLint z,GLint w){texcoord(GL_TEXTURE0,F(x),F(y),F(z),F(w));}
static void APIENTRY dTexCoord4iv(const GLint* a){texcoord(GL_TEXTURE0,F(a[0]),F(a[1]),F(a[2]),F(a[3]));}
static void APIENTRY dTexCoord4s(GLshort x,GLshort y,GLshort z,GLshort w){texcoord(GL_TEXTURE0,F(x),F(y),F(z),F(w));}
static void APIENTRY dTexCoord4sv(const GLshort* a){texcoord(GL_TEXTURE0,F(a[0]),F(a[1]),F(a[2]),F(a[3]));}
static void APIENTRY dMultiTexCoord1d(E target,GLdouble x){texcoord(target,F(x));}
static void APIENTRY dMultiTexCoord1dv(E target,const GLdouble* a){texcoord(target,F(a[0]));}
static void APIENTRY dMultiTexCoord1f(E target,GLfloat x){texcoord(target,F(x));}
static void APIENTRY dMultiTexCoord1fv(E target,const GLfloat* a){texcoord(target,F(a[0]));}
static void APIENTRY dMultiTexCoord1i(E target,GLint x){texcoord(target,F(x));}
static void APIENTRY dMultiTexCoord1iv(E target,const GLint* a){texcoord(target,F(a[0]));}
static void APIENTRY dMultiTexCoord1s(E target,GLshort x){texcoord(target,F(x));}
static void APIENTRY dMultiTexCoord1sv(E target,const GLshort* a){texcoord(target,F(a[0]));}
static void APIENTRY dMultiTexCoord2d(E target,GLdouble x,GLdouble y){texcoord(target,F(x),F(y));}
static void APIENTRY dMultiTexCoord2dv(E target,const GLdouble* a){texcoord(target,F(a[0]),F(a[1]));}
static void APIENTRY dMultiTexCoord2f(E target,GLfloat x,GLfloat y){texcoord(target,F(x),F(y));}
static void APIENTRY dMultiTexCoord2fv(E target,const GLfloat* a){texcoord(target,F(a[0]),F(a[1]));}
static void APIENTRY dMultiTexCoord2i(E target,GLint x,GLint y){texcoord(target,F(x),F(y));}
static void APIENTRY dMultiTexCoord2iv(E target,const GLint* a){texcoord(target,F(a[0]),F(a[1]));}
static void APIENTRY dMultiTexCoord2s(E target,GLshort x,GLshort y){texcoord(target,F(x),F(y));}
static void APIENTRY dMultiTexCoord2sv(E target,const GLshort* a){texcoord(target,F(a[0]),F(a[1]));}
static void APIENTRY dMultiTexCoord3d(E target,GLdouble x,GLdouble y,GLdouble z){texcoord(target,F(x),F(y),F(z));}
static void APIENTRY dMultiTexCoord3dv(E target,const GLdouble* a){texcoord(target,F(a[0]),F(a[1]),F(a[2]));}
static void APIENTRY dMultiTexCoord3f(E target,GLfloat x,GLfloat y,GLfloat z){texcoord(target,F(x),F(y),F(z));}
static void APIENTRY dMultiTexCoord3fv(E target,const GLfloat* a){texcoord(target,F(a[0]),F(a[1]),F(a[2]));}
static void APIENTRY dMultiTexCoord3i(E target,GLint x,GLint y,GLint z){texcoord(target,F(x),F(y),F(z));}
static void APIENTRY dMultiTexCoord3iv(E target,const GLint* a){texcoord(target,F(a[0]),F(a[1]),F(a[2]));}
static void APIENTRY dMultiTexCoord3s(E target,GLshort x,GLshort y,GLshort z){texcoord(target,F(x),F(y),F(z));}
static void APIENTRY dMultiTexCoord3sv(E target,const GLshort* a){texcoord(target,F(a[0]),F(a[1]),F(a[2]));}
static void APIENTRY dMultiTexCoord4d(E target,GLdouble x,GLdouble y,GLdouble z,GLdouble w){texcoord(target,F(x),F(y),F(z),F(w));}
static void APIENTRY dMultiTexCoord4dv(E target,const GLdouble* a){texcoord(target,F(a[0]),F(a[1]),F(a[2]),F(a[3]));}
static void APIENTRY dMultiTexCoord4f(E target,GLfloat x,GLfloat y,GLfloat z,GLfloat w){texcoord(target,F(x),F(y),F(z),F(w));}
static void APIENTRY dMultiTexCoord4fv(E target,const GLfloat* a){texcoord(target,F(a[0]),F(a[1]),F(a[2]),F(a[3]));}
static void APIENTRY dMultiTexCoord4i(E target,GLint x,GLint y,GLint z,GLint w){texcoord(target,F(x),F(y),F(z),F(w));}
static void APIENTRY dMultiTexCoord4iv(E target,const GLint* a){texcoord(target,F(a[0]),F(a[1]),F(a[2]),F(a[3]));}
static void APIENTRY dMultiTexCoord4s(E target,GLshort x,GLshort y,GLshort z,GLshort w){texcoord(target,F(x),F(y),F(z),F(w));}
static void APIENTRY dMultiTexCoord4sv(E target,const GLshort* a){texcoord(target,F(a[0]),F(a[1]),F(a[2]),F(a[3]));}
static void APIENTRY dFogCoordd(GLdouble x){c->fixed.aux[3]=F(x);}
static void APIENTRY dFogCoorddv(const GLdouble* a){c->fixed.aux[3]=F(a[0]);}
static void APIENTRY dFogCoordf(GLfloat x){c->fixed.aux[3]=F(x);}
static void APIENTRY dFogCoordfv(const GLfloat* a){c->fixed.aux[3]=F(a[0]);}
static void APIENTRY dSecondaryColor3b(GLbyte x,GLbyte y,GLbyte z){c->fixed.aux[0]=channel(x);c->fixed.aux[1]=channel(y);c->fixed.aux[2]=channel(z);}
static void APIENTRY dSecondaryColor3bv(const GLbyte* a){c->fixed.aux[0]=channel(a[0]);c->fixed.aux[1]=channel(a[1]);c->fixed.aux[2]=channel(a[2]);}
static void APIENTRY dSecondaryColor3d(GLdouble x,GLdouble y,GLdouble z){c->fixed.aux[0]=channel(x);c->fixed.aux[1]=channel(y);c->fixed.aux[2]=channel(z);}
static void APIENTRY dSecondaryColor3dv(const GLdouble* a){c->fixed.aux[0]=channel(a[0]);c->fixed.aux[1]=channel(a[1]);c->fixed.aux[2]=channel(a[2]);}
static void APIENTRY dSecondaryColor3f(GLfloat x,GLfloat y,GLfloat z){c->fixed.aux[0]=channel(x);c->fixed.aux[1]=channel(y);c->fixed.aux[2]=channel(z);}
static void APIENTRY dSecondaryColor3fv(const GLfloat* a){c->fixed.aux[0]=channel(a[0]);c->fixed.aux[1]=channel(a[1]);c->fixed.aux[2]=channel(a[2]);}
static void APIENTRY dSecondaryColor3i(GLint x,GLint y,GLint z){c->fixed.aux[0]=channel(x);c->fixed.aux[1]=channel(y);c->fixed.aux[2]=channel(z);}
static void APIENTRY dSecondaryColor3iv(const GLint* a){c->fixed.aux[0]=channel(a[0]);c->fixed.aux[1]=channel(a[1]);c->fixed.aux[2]=channel(a[2]);}
static void APIENTRY dSecondaryColor3s(GLshort x,GLshort y,GLshort z){c->fixed.aux[0]=channel(x);c->fixed.aux[1]=channel(y);c->fixed.aux[2]=channel(z);}
static void APIENTRY dSecondaryColor3sv(const GLshort* a){c->fixed.aux[0]=channel(a[0]);c->fixed.aux[1]=channel(a[1]);c->fixed.aux[2]=channel(a[2]);}
static void APIENTRY dSecondaryColor3ub(GLubyte x,GLubyte y,GLubyte z){c->fixed.aux[0]=channel(x);c->fixed.aux[1]=channel(y);c->fixed.aux[2]=channel(z);}
static void APIENTRY dSecondaryColor3ubv(const GLubyte* a){c->fixed.aux[0]=channel(a[0]);c->fixed.aux[1]=channel(a[1]);c->fixed.aux[2]=channel(a[2]);}
static void APIENTRY dSecondaryColor3ui(GLuint x,GLuint y,GLuint z){c->fixed.aux[0]=channel(x);c->fixed.aux[1]=channel(y);c->fixed.aux[2]=channel(z);}
static void APIENTRY dSecondaryColor3uiv(const GLuint* a){c->fixed.aux[0]=channel(a[0]);c->fixed.aux[1]=channel(a[1]);c->fixed.aux[2]=channel(a[2]);}
static void APIENTRY dSecondaryColor3us(GLushort x,GLushort y,GLushort z){c->fixed.aux[0]=channel(x);c->fixed.aux[1]=channel(y);c->fixed.aux[2]=channel(z);}
static void APIENTRY dSecondaryColor3usv(const GLushort* a){c->fixed.aux[0]=channel(a[0]);c->fixed.aux[1]=channel(a[1]);c->fixed.aux[2]=channel(a[2]);}
}
