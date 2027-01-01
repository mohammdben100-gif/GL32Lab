#pragma once
namespace gpu {
static B APIENTRY dIsBuffer(U b){return b&&!c->group->deletedBuffers.count(b)&&c->buffers.count(b)&&c->buffers[b].alive;}
static void* APIENTRY dMapBuffer(E t,E access){
    U flags=access==GL_READ_ONLY?1:access==GL_WRITE_ONLY?2:access==GL_READ_WRITE?3:0;
    if(!flags){fail(GL_INVALID_ENUM);return nullptr;}
    auto b=buffer(t);return b?dMapBufferRange(t,0,b->bytes,flags):nullptr;
}
static void APIENTRY dGetBufferPointerv(E t,E p,void** out){
    if(p!=GL_BUFFER_MAP_POINTER){fail(GL_INVALID_ENUM);return;}
    if(auto b=buffer(t))*out=b->mapped?(char*)b->mapped+(b->constants.empty()?b->offset:0):nullptr;
}
static void APIENTRY dGetVertexAttribPointerv(U i,E p,void** out){
    if(p!=GL_VERTEX_ATTRIB_ARRAY_POINTER){fail(GL_INVALID_ENUM);return;}
    if(attrOK(i))*out=(void*)(uintptr_t)c->vao->a[i].off;
}
static void APIENTRY dGetVertexAttribfv(U i,E p,F* out){getAttr(i,p,out);}
static void APIENTRY dGetVertexAttribdv(U i,E p,GLdouble* out){getAttr(i,p,out);}
template<class T>static void floatAttr(U i,I n,const T* v,bool normalize=false){
    if(!attrOK(i)||!v)return;
    F data[4]={0,0,0,1};
    for(int j=0;j<n;j++){
        if constexpr(std::is_integral_v<T>){
            if(normalize){
                // GL 3.2 eqs. 2.1/2.2. Form the integer numerator before
                // rounding, so the high bit of a 32-bit input is preserved.
                constexpr double denom=double((1ull<<(8*sizeof(T)))-1);
                double x=double(v[j]);
                data[j]=F((std::is_signed_v<T>?2.0*x+1.0:x)/denom);
                continue;
            }
        }
        data[j]=F(v[j]);
    }
    c->attrKind[i]=GL_FLOAT;
    if(memcmp(data,c->globals.a[i],16)){memcpy(c->globals.a[i],data,16);c->params=true;}
}
static void APIENTRY dUniform1f(I loc,F x){F a[]={x};uniform(loc,1,1,a,GL_FLOAT);}
static void APIENTRY dUniform1fv(I loc,I count,const F* v){uniform(loc,1,count,v,GL_FLOAT);}
static void APIENTRY dUniform1i(I loc,I x){I a[]={x};uniform(loc,1,1,a,GL_INT);}
static void APIENTRY dUniform1iv(I loc,I count,const I* v){uniform(loc,1,count,v,GL_INT);}
static void APIENTRY dVertexAttrib1fv(U i,const F* v){floatAttr(i,1,v,0);}
static void APIENTRY dVertexAttrib1f(U i,F x){F a[]={x};floatAttr(i,1,a,0);}
static void APIENTRY dVertexAttrib1dv(U i,const GLdouble* v){floatAttr(i,1,v,0);}
static void APIENTRY dVertexAttrib1d(U i,GLdouble x){GLdouble a[]={x};floatAttr(i,1,a,0);}
static void APIENTRY dVertexAttrib1sv(U i,const GLshort* v){floatAttr(i,1,v,0);}
static void APIENTRY dVertexAttrib1s(U i,GLshort x){GLshort a[]={x};floatAttr(i,1,a,0);}
static void APIENTRY dUniform2f(I loc,F x,F y){F a[]={x,y};uniform(loc,2,1,a,GL_FLOAT);}
static void APIENTRY dUniform2fv(I loc,I count,const F* v){uniform(loc,2,count,v,GL_FLOAT);}
static void APIENTRY dUniform2i(I loc,I x,I y){I a[]={x,y};uniform(loc,2,1,a,GL_INT);}
static void APIENTRY dUniform2iv(I loc,I count,const I* v){uniform(loc,2,count,v,GL_INT);}
static void APIENTRY dVertexAttrib2fv(U i,const F* v){floatAttr(i,2,v,0);}
static void APIENTRY dVertexAttrib2f(U i,F x,F y){F a[]={x,y};floatAttr(i,2,a,0);}
static void APIENTRY dVertexAttrib2dv(U i,const GLdouble* v){floatAttr(i,2,v,0);}
static void APIENTRY dVertexAttrib2d(U i,GLdouble x,GLdouble y){GLdouble a[]={x,y};floatAttr(i,2,a,0);}
static void APIENTRY dVertexAttrib2sv(U i,const GLshort* v){floatAttr(i,2,v,0);}
static void APIENTRY dVertexAttrib2s(U i,GLshort x,GLshort y){GLshort a[]={x,y};floatAttr(i,2,a,0);}
static void APIENTRY dUniform3f(I loc,F x,F y,F z){F a[]={x,y,z};uniform(loc,3,1,a,GL_FLOAT);}
static void APIENTRY dUniform3fv(I loc,I count,const F* v){uniform(loc,3,count,v,GL_FLOAT);}
static void APIENTRY dUniform3i(I loc,I x,I y,I z){I a[]={x,y,z};uniform(loc,3,1,a,GL_INT);}
static void APIENTRY dUniform3iv(I loc,I count,const I* v){uniform(loc,3,count,v,GL_INT);}
static void APIENTRY dVertexAttrib3fv(U i,const F* v){floatAttr(i,3,v,0);}
static void APIENTRY dVertexAttrib3f(U i,F x,F y,F z){F a[]={x,y,z};floatAttr(i,3,a,0);}
static void APIENTRY dVertexAttrib3dv(U i,const GLdouble* v){floatAttr(i,3,v,0);}
static void APIENTRY dVertexAttrib3d(U i,GLdouble x,GLdouble y,GLdouble z){GLdouble a[]={x,y,z};floatAttr(i,3,a,0);}
static void APIENTRY dVertexAttrib3sv(U i,const GLshort* v){floatAttr(i,3,v,0);}
static void APIENTRY dVertexAttrib3s(U i,GLshort x,GLshort y,GLshort z){GLshort a[]={x,y,z};floatAttr(i,3,a,0);}
static void APIENTRY dUniform4f(I loc,F x,F y,F z,F w){F a[]={x,y,z,w};uniform(loc,4,1,a,GL_FLOAT);}
static void APIENTRY dUniform4fv(I loc,I count,const F* v){uniform(loc,4,count,v,GL_FLOAT);}
static void APIENTRY dUniform4i(I loc,I x,I y,I z,I w){I a[]={x,y,z,w};uniform(loc,4,1,a,GL_INT);}
static void APIENTRY dUniform4iv(I loc,I count,const I* v){uniform(loc,4,count,v,GL_INT);}
static void APIENTRY dVertexAttrib4fv(U i,const F* v){floatAttr(i,4,v,0);}
static void APIENTRY dVertexAttrib4f(U i,F x,F y,F z,F w){F a[]={x,y,z,w};floatAttr(i,4,a,0);}
static void APIENTRY dVertexAttrib4dv(U i,const GLdouble* v){floatAttr(i,4,v,0);}
static void APIENTRY dVertexAttrib4d(U i,GLdouble x,GLdouble y,GLdouble z,GLdouble w){GLdouble a[]={x,y,z,w};floatAttr(i,4,a,0);}
static void APIENTRY dVertexAttrib4sv(U i,const GLshort* v){floatAttr(i,4,v,0);}
static void APIENTRY dVertexAttrib4s(U i,GLshort x,GLshort y,GLshort z,GLshort w){GLshort a[]={x,y,z,w};floatAttr(i,4,a,0);}
static void APIENTRY dVertexAttrib4Nsv(U i,const GLshort* v){floatAttr(i,4,v,1);}
static void APIENTRY dVertexAttrib4iv(U i,const I* v){floatAttr(i,4,v,0);}
static void APIENTRY dVertexAttrib4Niv(U i,const I* v){floatAttr(i,4,v,1);}
static void APIENTRY dVertexAttrib4uiv(U i,const U* v){floatAttr(i,4,v,0);}
static void APIENTRY dVertexAttrib4Nuiv(U i,const U* v){floatAttr(i,4,v,1);}
static void APIENTRY dVertexAttrib4bv(U i,const GLbyte* v){floatAttr(i,4,v,0);}
static void APIENTRY dVertexAttrib4Nbv(U i,const GLbyte* v){floatAttr(i,4,v,1);}
static void APIENTRY dVertexAttrib4ubv(U i,const GLubyte* v){floatAttr(i,4,v,0);}
static void APIENTRY dVertexAttrib4Nubv(U i,const GLubyte* v){floatAttr(i,4,v,1);}
static void APIENTRY dVertexAttrib4Nub(U i,GLubyte x,GLubyte y,GLubyte z,GLubyte w){GLubyte a[]={x,y,z,w};floatAttr(i,4,a,1);}
static void APIENTRY dVertexAttrib4usv(U i,const GLushort* v){floatAttr(i,4,v,0);}
static void APIENTRY dVertexAttrib4Nusv(U i,const GLushort* v){floatAttr(i,4,v,1);}
static void APIENTRY dUniformMatrix2fv(I loc,I n,B trans,const F* v){uniformMatrix(loc,n,trans,v,2,2,"mat2");}
static void APIENTRY dUniformMatrix2x3fv(I loc,I n,B trans,const F* v){uniformMatrix(loc,n,trans,v,2,3,"mat2x3");}
static void APIENTRY dUniformMatrix2x4fv(I loc,I n,B trans,const F* v){uniformMatrix(loc,n,trans,v,2,4,"mat2x4");}
static void APIENTRY dUniformMatrix3x2fv(I loc,I n,B trans,const F* v){uniformMatrix(loc,n,trans,v,3,2,"mat3x2");}
static void APIENTRY dUniformMatrix3fv(I loc,I n,B trans,const F* v){uniformMatrix(loc,n,trans,v,3,3,"mat3");}
static void APIENTRY dUniformMatrix3x4fv(I loc,I n,B trans,const F* v){uniformMatrix(loc,n,trans,v,3,4,"mat3x4");}
static void APIENTRY dUniformMatrix4x2fv(I loc,I n,B trans,const F* v){uniformMatrix(loc,n,trans,v,4,2,"mat4x2");}
static void APIENTRY dUniformMatrix4x3fv(I loc,I n,B trans,const F* v){uniformMatrix(loc,n,trans,v,4,3,"mat4x3");}
static void APIENTRY dUniformMatrix4fv(I loc,I n,B trans,const F* v){uniformMatrix(loc,n,trans,v,4,4,"mat4");}
}
