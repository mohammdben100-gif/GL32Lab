#pragma once
namespace gpu {
static void APIENTRY dVertexAttribI1i(U index,I x){I v[]={x};setAttr(index,1,v);}
static void APIENTRY dVertexAttribI1iv(U index,const I* v){setAttr(index,1,v);}
static void APIENTRY dVertexAttribI1ui(U index,U x){U v[]={x};setAttr(index,1,v);}
static void APIENTRY dVertexAttribI1uiv(U index,const U* v){setAttr(index,1,v);}
static void APIENTRY dUniform1ui(I loc,U x){U v[]={x};uniform(loc,1,1,v);}
static void APIENTRY dUniform1uiv(I loc,I count,const U* v){uniform(loc,1,count,v);}
static void APIENTRY dVertexAttribI2i(U index,I x,I y){I v[]={x,y};setAttr(index,2,v);}
static void APIENTRY dVertexAttribI2iv(U index,const I* v){setAttr(index,2,v);}
static void APIENTRY dVertexAttribI2ui(U index,U x,U y){U v[]={x,y};setAttr(index,2,v);}
static void APIENTRY dVertexAttribI2uiv(U index,const U* v){setAttr(index,2,v);}
static void APIENTRY dUniform2ui(I loc,U x,U y){U v[]={x,y};uniform(loc,2,1,v);}
static void APIENTRY dUniform2uiv(I loc,I count,const U* v){uniform(loc,2,count,v);}
static void APIENTRY dVertexAttribI3i(U index,I x,I y,I z){I v[]={x,y,z};setAttr(index,3,v);}
static void APIENTRY dVertexAttribI3iv(U index,const I* v){setAttr(index,3,v);}
static void APIENTRY dVertexAttribI3ui(U index,U x,U y,U z){U v[]={x,y,z};setAttr(index,3,v);}
static void APIENTRY dVertexAttribI3uiv(U index,const U* v){setAttr(index,3,v);}
static void APIENTRY dUniform3ui(I loc,U x,U y,U z){U v[]={x,y,z};uniform(loc,3,1,v);}
static void APIENTRY dUniform3uiv(I loc,I count,const U* v){uniform(loc,3,count,v);}
static void APIENTRY dVertexAttribI4i(U index,I x,I y,I z,I w){I v[]={x,y,z,w};setAttr(index,4,v);}
static void APIENTRY dVertexAttribI4iv(U index,const I* v){setAttr(index,4,v);}
static void APIENTRY dVertexAttribI4ui(U index,U x,U y,U z,U w){U v[]={x,y,z,w};setAttr(index,4,v);}
static void APIENTRY dVertexAttribI4uiv(U index,const U* v){setAttr(index,4,v);}
static void APIENTRY dVertexAttribI4bv(U index,const GLbyte* v){setAttr(index,4,v);}
static void APIENTRY dVertexAttribI4sv(U index,const GLshort* v){setAttr(index,4,v);}
static void APIENTRY dVertexAttribI4ubv(U index,const GLubyte* v){setAttr(index,4,v);}
static void APIENTRY dVertexAttribI4usv(U index,const GLushort* v){setAttr(index,4,v);}
static void APIENTRY dUniform4ui(I loc,U x,U y,U z,U w){U v[]={x,y,z,w};uniform(loc,4,1,v);}
static void APIENTRY dUniform4uiv(I loc,I count,const U* v){uniform(loc,4,count,v);}
}
