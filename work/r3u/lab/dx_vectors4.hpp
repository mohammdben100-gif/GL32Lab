#pragma once
namespace gpu {
static void APIENTRY dIndexd(GLdouble x){c->compat.old.index=F(x);}
static void APIENTRY dIndexdv(const GLdouble* a){c->compat.old.index=F(a[0]);}
static void APIENTRY dIndexf(GLfloat x){c->compat.old.index=F(x);}
static void APIENTRY dIndexfv(const GLfloat* a){c->compat.old.index=F(a[0]);}
static void APIENTRY dIndexi(GLint x){c->compat.old.index=F(x);}
static void APIENTRY dIndexiv(const GLint* a){c->compat.old.index=F(a[0]);}
static void APIENTRY dIndexs(GLshort x){c->compat.old.index=F(x);}
static void APIENTRY dIndexsv(const GLshort* a){c->compat.old.index=F(a[0]);}
static void APIENTRY dNormal3b(GLbyte x,GLbyte y,GLbyte z){normal4({channel(x),channel(y),channel(z),0});}
static void APIENTRY dNormal3bv(const GLbyte* a){normal4({channel(a[0]),channel(a[1]),channel(a[2]),0});}
static void APIENTRY dNormal3d(GLdouble x,GLdouble y,GLdouble z){normal4({channel(x),channel(y),channel(z),0});}
static void APIENTRY dNormal3dv(const GLdouble* a){normal4({channel(a[0]),channel(a[1]),channel(a[2]),0});}
static void APIENTRY dNormal3f(GLfloat x,GLfloat y,GLfloat z){normal4({channel(x),channel(y),channel(z),0});}
static void APIENTRY dNormal3fv(const GLfloat* a){normal4({channel(a[0]),channel(a[1]),channel(a[2]),0});}
static void APIENTRY dNormal3i(GLint x,GLint y,GLint z){normal4({channel(x),channel(y),channel(z),0});}
static void APIENTRY dNormal3iv(const GLint* a){normal4({channel(a[0]),channel(a[1]),channel(a[2]),0});}
static void APIENTRY dNormal3s(GLshort x,GLshort y,GLshort z){normal4({channel(x),channel(y),channel(z),0});}
static void APIENTRY dNormal3sv(const GLshort* a){normal4({channel(a[0]),channel(a[1]),channel(a[2]),0});}
static void APIENTRY dRasterPos2d(GLdouble x,GLdouble y){raster4(false,F(x),F(y));}
static void APIENTRY dRasterPos2dv(const GLdouble* a){raster4(false,F(a[0]),F(a[1]));}
static void APIENTRY dRasterPos2f(GLfloat x,GLfloat y){raster4(false,F(x),F(y));}
static void APIENTRY dRasterPos2fv(const GLfloat* a){raster4(false,F(a[0]),F(a[1]));}
static void APIENTRY dRasterPos2i(GLint x,GLint y){raster4(false,F(x),F(y));}
static void APIENTRY dRasterPos2iv(const GLint* a){raster4(false,F(a[0]),F(a[1]));}
static void APIENTRY dRasterPos2s(GLshort x,GLshort y){raster4(false,F(x),F(y));}
static void APIENTRY dRasterPos2sv(const GLshort* a){raster4(false,F(a[0]),F(a[1]));}
static void APIENTRY dRasterPos3d(GLdouble x,GLdouble y,GLdouble z){raster4(false,F(x),F(y),F(z));}
static void APIENTRY dRasterPos3dv(const GLdouble* a){raster4(false,F(a[0]),F(a[1]),F(a[2]));}
static void APIENTRY dRasterPos3f(GLfloat x,GLfloat y,GLfloat z){raster4(false,F(x),F(y),F(z));}
static void APIENTRY dRasterPos3fv(const GLfloat* a){raster4(false,F(a[0]),F(a[1]),F(a[2]));}
static void APIENTRY dRasterPos3i(GLint x,GLint y,GLint z){raster4(false,F(x),F(y),F(z));}
static void APIENTRY dRasterPos3iv(const GLint* a){raster4(false,F(a[0]),F(a[1]),F(a[2]));}
static void APIENTRY dRasterPos3s(GLshort x,GLshort y,GLshort z){raster4(false,F(x),F(y),F(z));}
static void APIENTRY dRasterPos3sv(const GLshort* a){raster4(false,F(a[0]),F(a[1]),F(a[2]));}
static void APIENTRY dRasterPos4d(GLdouble x,GLdouble y,GLdouble z,GLdouble w){raster4(false,F(x),F(y),F(z),F(w));}
static void APIENTRY dRasterPos4dv(const GLdouble* a){raster4(false,F(a[0]),F(a[1]),F(a[2]),F(a[3]));}
static void APIENTRY dRasterPos4f(GLfloat x,GLfloat y,GLfloat z,GLfloat w){raster4(false,F(x),F(y),F(z),F(w));}
static void APIENTRY dRasterPos4fv(const GLfloat* a){raster4(false,F(a[0]),F(a[1]),F(a[2]),F(a[3]));}
static void APIENTRY dRasterPos4i(GLint x,GLint y,GLint z,GLint w){raster4(false,F(x),F(y),F(z),F(w));}
static void APIENTRY dRasterPos4iv(const GLint* a){raster4(false,F(a[0]),F(a[1]),F(a[2]),F(a[3]));}
static void APIENTRY dRasterPos4s(GLshort x,GLshort y,GLshort z,GLshort w){raster4(false,F(x),F(y),F(z),F(w));}
static void APIENTRY dRasterPos4sv(const GLshort* a){raster4(false,F(a[0]),F(a[1]),F(a[2]),F(a[3]));}
static void APIENTRY dIndexub(GLubyte x){c->compat.old.index=F(x);}
static void APIENTRY dIndexubv(const GLubyte* a){c->compat.old.index=F(a[0]);}
static void APIENTRY dWindowPos2d(GLdouble x,GLdouble y){raster4(true,F(x),F(y));}
static void APIENTRY dWindowPos2dv(const GLdouble* a){raster4(true,F(a[0]),F(a[1]));}
static void APIENTRY dWindowPos2f(GLfloat x,GLfloat y){raster4(true,F(x),F(y));}
static void APIENTRY dWindowPos2fv(const GLfloat* a){raster4(true,F(a[0]),F(a[1]));}
static void APIENTRY dWindowPos2i(GLint x,GLint y){raster4(true,F(x),F(y));}
static void APIENTRY dWindowPos2iv(const GLint* a){raster4(true,F(a[0]),F(a[1]));}
static void APIENTRY dWindowPos2s(GLshort x,GLshort y){raster4(true,F(x),F(y));}
static void APIENTRY dWindowPos2sv(const GLshort* a){raster4(true,F(a[0]),F(a[1]));}
static void APIENTRY dWindowPos3d(GLdouble x,GLdouble y,GLdouble z){raster4(true,F(x),F(y),F(z));}
static void APIENTRY dWindowPos3dv(const GLdouble* a){raster4(true,F(a[0]),F(a[1]),F(a[2]));}
static void APIENTRY dWindowPos3f(GLfloat x,GLfloat y,GLfloat z){raster4(true,F(x),F(y),F(z));}
static void APIENTRY dWindowPos3fv(const GLfloat* a){raster4(true,F(a[0]),F(a[1]),F(a[2]));}
static void APIENTRY dWindowPos3i(GLint x,GLint y,GLint z){raster4(true,F(x),F(y),F(z));}
static void APIENTRY dWindowPos3iv(const GLint* a){raster4(true,F(a[0]),F(a[1]),F(a[2]));}
static void APIENTRY dWindowPos3s(GLshort x,GLshort y,GLshort z){raster4(true,F(x),F(y),F(z));}
static void APIENTRY dWindowPos3sv(const GLshort* a){raster4(true,F(a[0]),F(a[1]),F(a[2]));}
}
