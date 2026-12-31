#pragma once
namespace gpu {
static void APIENTRY dColor3b(GLbyte x,GLbyte y,GLbyte z){color4({channel(x),channel(y),channel(z),1});}
static void APIENTRY dColor3bv(const GLbyte* a){color4({channel(a[0]),channel(a[1]),channel(a[2]),1});}
static void APIENTRY dColor3d(GLdouble x,GLdouble y,GLdouble z){color4({channel(x),channel(y),channel(z),1});}
static void APIENTRY dColor3dv(const GLdouble* a){color4({channel(a[0]),channel(a[1]),channel(a[2]),1});}
static void APIENTRY dColor3f(GLfloat x,GLfloat y,GLfloat z){color4({channel(x),channel(y),channel(z),1});}
static void APIENTRY dColor3fv(const GLfloat* a){color4({channel(a[0]),channel(a[1]),channel(a[2]),1});}
static void APIENTRY dColor3i(GLint x,GLint y,GLint z){color4({channel(x),channel(y),channel(z),1});}
static void APIENTRY dColor3iv(const GLint* a){color4({channel(a[0]),channel(a[1]),channel(a[2]),1});}
static void APIENTRY dColor3s(GLshort x,GLshort y,GLshort z){color4({channel(x),channel(y),channel(z),1});}
static void APIENTRY dColor3sv(const GLshort* a){color4({channel(a[0]),channel(a[1]),channel(a[2]),1});}
static void APIENTRY dColor3ub(GLubyte x,GLubyte y,GLubyte z){color4({channel(x),channel(y),channel(z),1});}
static void APIENTRY dColor3ubv(const GLubyte* a){color4({channel(a[0]),channel(a[1]),channel(a[2]),1});}
static void APIENTRY dColor3ui(GLuint x,GLuint y,GLuint z){color4({channel(x),channel(y),channel(z),1});}
static void APIENTRY dColor3uiv(const GLuint* a){color4({channel(a[0]),channel(a[1]),channel(a[2]),1});}
static void APIENTRY dColor3us(GLushort x,GLushort y,GLushort z){color4({channel(x),channel(y),channel(z),1});}
static void APIENTRY dColor3usv(const GLushort* a){color4({channel(a[0]),channel(a[1]),channel(a[2]),1});}
static void APIENTRY dColor4b(GLbyte x,GLbyte y,GLbyte z,GLbyte w){color4({channel(x),channel(y),channel(z),channel(w)});}
static void APIENTRY dColor4bv(const GLbyte* a){color4({channel(a[0]),channel(a[1]),channel(a[2]),channel(a[3])});}
static void APIENTRY dColor4d(GLdouble x,GLdouble y,GLdouble z,GLdouble w){color4({channel(x),channel(y),channel(z),channel(w)});}
static void APIENTRY dColor4dv(const GLdouble* a){color4({channel(a[0]),channel(a[1]),channel(a[2]),channel(a[3])});}
static void APIENTRY dColor4f(GLfloat x,GLfloat y,GLfloat z,GLfloat w){color4({channel(x),channel(y),channel(z),channel(w)});}
static void APIENTRY dColor4fv(const GLfloat* a){color4({channel(a[0]),channel(a[1]),channel(a[2]),channel(a[3])});}
static void APIENTRY dColor4i(GLint x,GLint y,GLint z,GLint w){color4({channel(x),channel(y),channel(z),channel(w)});}
static void APIENTRY dColor4iv(const GLint* a){color4({channel(a[0]),channel(a[1]),channel(a[2]),channel(a[3])});}
static void APIENTRY dColor4s(GLshort x,GLshort y,GLshort z,GLshort w){color4({channel(x),channel(y),channel(z),channel(w)});}
static void APIENTRY dColor4sv(const GLshort* a){color4({channel(a[0]),channel(a[1]),channel(a[2]),channel(a[3])});}
static void APIENTRY dColor4ub(GLubyte x,GLubyte y,GLubyte z,GLubyte w){color4({channel(x),channel(y),channel(z),channel(w)});}
static void APIENTRY dColor4ubv(const GLubyte* a){color4({channel(a[0]),channel(a[1]),channel(a[2]),channel(a[3])});}
static void APIENTRY dColor4ui(GLuint x,GLuint y,GLuint z,GLuint w){color4({channel(x),channel(y),channel(z),channel(w)});}
static void APIENTRY dColor4uiv(const GLuint* a){color4({channel(a[0]),channel(a[1]),channel(a[2]),channel(a[3])});}
static void APIENTRY dColor4us(GLushort x,GLushort y,GLushort z,GLushort w){color4({channel(x),channel(y),channel(z),channel(w)});}
static void APIENTRY dColor4usv(const GLushort* a){color4({channel(a[0]),channel(a[1]),channel(a[2]),channel(a[3])});}
static void APIENTRY dRectd(GLdouble x,GLdouble y,GLdouble z,GLdouble w){rect(F(x),F(y),F(z),F(w));}
static void APIENTRY dRectdv(const GLdouble* a,const GLdouble* b){rect(F(a[0]),F(a[1]),F(b[0]),F(b[1]));}
static void APIENTRY dRectf(GLfloat x,GLfloat y,GLfloat z,GLfloat w){rect(F(x),F(y),F(z),F(w));}
static void APIENTRY dRectfv(const GLfloat* a,const GLfloat* b){rect(F(a[0]),F(a[1]),F(b[0]),F(b[1]));}
static void APIENTRY dRecti(GLint x,GLint y,GLint z,GLint w){rect(F(x),F(y),F(z),F(w));}
static void APIENTRY dRectiv(const GLint* a,const GLint* b){rect(F(a[0]),F(a[1]),F(b[0]),F(b[1]));}
static void APIENTRY dRects(GLshort x,GLshort y,GLshort z,GLshort w){rect(F(x),F(y),F(z),F(w));}
static void APIENTRY dRectsv(const GLshort* a,const GLshort* b){rect(F(a[0]),F(a[1]),F(b[0]),F(b[1]));}
static void APIENTRY dVertex2d(GLdouble x,GLdouble y){vertex(F(x),F(y));}
static void APIENTRY dVertex2dv(const GLdouble* a){vertex(F(a[0]),F(a[1]));}
static void APIENTRY dVertex2f(GLfloat x,GLfloat y){vertex(F(x),F(y));}
static void APIENTRY dVertex2fv(const GLfloat* a){vertex(F(a[0]),F(a[1]));}
static void APIENTRY dVertex2i(GLint x,GLint y){vertex(F(x),F(y));}
static void APIENTRY dVertex2iv(const GLint* a){vertex(F(a[0]),F(a[1]));}
static void APIENTRY dVertex2s(GLshort x,GLshort y){vertex(F(x),F(y));}
static void APIENTRY dVertex2sv(const GLshort* a){vertex(F(a[0]),F(a[1]));}
static void APIENTRY dVertex3d(GLdouble x,GLdouble y,GLdouble z){vertex(F(x),F(y),F(z));}
static void APIENTRY dVertex3dv(const GLdouble* a){vertex(F(a[0]),F(a[1]),F(a[2]));}
static void APIENTRY dVertex3f(GLfloat x,GLfloat y,GLfloat z){vertex(F(x),F(y),F(z));}
static void APIENTRY dVertex3fv(const GLfloat* a){vertex(F(a[0]),F(a[1]),F(a[2]));}
static void APIENTRY dVertex3i(GLint x,GLint y,GLint z){vertex(F(x),F(y),F(z));}
static void APIENTRY dVertex3iv(const GLint* a){vertex(F(a[0]),F(a[1]),F(a[2]));}
static void APIENTRY dVertex3s(GLshort x,GLshort y,GLshort z){vertex(F(x),F(y),F(z));}
static void APIENTRY dVertex3sv(const GLshort* a){vertex(F(a[0]),F(a[1]),F(a[2]));}
static void APIENTRY dVertex4d(GLdouble x,GLdouble y,GLdouble z,GLdouble w){vertex(F(x),F(y),F(z),F(w));}
static void APIENTRY dVertex4dv(const GLdouble* a){vertex(F(a[0]),F(a[1]),F(a[2]),F(a[3]));}
static void APIENTRY dVertex4f(GLfloat x,GLfloat y,GLfloat z,GLfloat w){vertex(F(x),F(y),F(z),F(w));}
static void APIENTRY dVertex4fv(const GLfloat* a){vertex(F(a[0]),F(a[1]),F(a[2]),F(a[3]));}
static void APIENTRY dVertex4i(GLint x,GLint y,GLint z,GLint w){vertex(F(x),F(y),F(z),F(w));}
static void APIENTRY dVertex4iv(const GLint* a){vertex(F(a[0]),F(a[1]),F(a[2]),F(a[3]));}
static void APIENTRY dVertex4s(GLshort x,GLshort y,GLshort z,GLshort w){vertex(F(x),F(y),F(z),F(w));}
static void APIENTRY dVertex4sv(const GLshort* a){vertex(F(a[0]),F(a[1]),F(a[2]),F(a[3]));}
}
