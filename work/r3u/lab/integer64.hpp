// On 1.20 the attribute delivery path is float. Retain exact integer
// state for queries and convert only the four components sent to the ICD.
template<typename T>static void setAttr(U index,I count,const T* v){
 if(index>=U(current->count))return error(GL_INVALID_VALUE);
 auto& a=ex().values[index];F f[4]={0,0,0,1};
 for(I i=0;i<4;i++){a[i]=i<count?U(v[i]):U(i==3);if(i<count)f[i]=F(v[i]);}
 ex().integerValues[index]=true;ICD64(VERTEXATTRIB4FV,VertexAttrib4fv)(index,f);
}
static void APIENTRY VertexAttribIPointer(U i,I size,E type,I stride,const void* ptr){
 if(type!=GL_BYTE&&type!=GL_UNSIGNED_BYTE&&type!=GL_SHORT&&type!=GL_UNSIGNED_SHORT&&type!=GL_INT&&type!=GL_UNSIGNED_INT)return error(GL_INVALID_ENUM);
 if(i>=U(current->count)||size<1||size>4||stride<0)return error(GL_INVALID_VALUE);
 if(current->vao&&!current->array)return error();
 attrib(i,size,type,0,stride,ptr);current->bound->a[i].integer=true;
}
static void APIENTRY GetVertexAttribIiv(U i,E name,I* v){
 if(i>=U(current->count))return error(GL_INVALID_VALUE);
 if(name==GL_VERTEX_ATTRIB_ARRAY_INTEGER){*v=current->bound->a[i].integer;return;}
 if(name==GL_CURRENT_VERTEX_ATTRIB&&ex().integerValues[i]){memcpy(v,ex().values[i],sizeof(I)*4);return;}
 ICD64(GETVERTEXATTRIBIV,GetVertexAttribiv)(i,name,v);
}
static void APIENTRY GetVertexAttribIuiv(U i,E name,U* v){GetVertexAttribIiv(i,name,(I*)v);}
static void APIENTRY GetUniformuiv(U p,I loc,U* v){ICD64(GETUNIFORMIV,GetUniformiv)(p,loc,(I*)v);}
#include "integers64.inc"
static bool validColor(U i){if(i<U(current->maxDraw)&&i<16)return true;error(GL_INVALID_VALUE);return false;}
static void APIENTRY ColorMaski(U i,B a,B b,B c,B d){
 if(!validColor(i))return;auto& s=ex();s.colors[i]={B(!!a),B(!!b),B(!!c),B(!!d)};
 updateColor();if(!i)REAL(glColorMask)(a,b,c,d);
}
static void blend(E name,U i,bool value){
 if(name!=GL_BLEND)return error(GL_INVALID_ENUM);if(!validColor(i))return;
 ex().blend[i]=value;updateColor();if(!i)(value?REAL(glEnable):REAL(glDisable))(name);
}
static void APIENTRY Enablei(E name,U i){blend(name,i,true);}
static void APIENTRY Disablei(E name,U i){blend(name,i,false);}
static B APIENTRY IsEnabledi(E name,U i){
 if(name!=GL_BLEND){error(GL_INVALID_ENUM);return false;}return validColor(i)&&ex().blend[i];
}
static void APIENTRY PrimitiveRestartIndex(U value){ex().restartIndex=value;}
static void APIENTRY ProvokingVertex(E v){
 if(v!=GL_FIRST_VERTEX_CONVENTION&&v!=GL_LAST_VERTEX_CONVENTION)return error(GL_INVALID_ENUM);
 ex().provoking=v;
}
template<class T>static void texParam(E t,E name,T* val,bool write){
 if(t!=GL_TEXTURE_2D&&t!=GL_TEXTURE_3D&&t!=GL_TEXTURE_1D&&t!=GL_TEXTURE_CUBE_MAP)return error(GL_INVALID_ENUM);
 if(name!=GL_TEXTURE_BORDER_COLOR){
 if(write)REAL(glTexParameteri)(t,name,I(*val));else REAL(glGetTexParameteriv)(t,name,(I*)val);return;}
 U id=get(t==GL_TEXTURE_2D?GL_TEXTURE_BINDING_2D:t==GL_TEXTURE_1D?GL_TEXTURE_BINDING_1D:t==GL_TEXTURE_3D?GL_TEXTURE_BINDING_3D:GL_TEXTURE_BINDING_CUBE_MAP);
 auto& border=ex().borders[id];
 if(write){memcpy(border.data(),val,16);GLfloat f[4];for(int i=0;i<4;i++)f[i]=F(val[i]);REAL(glTexParameterfv)(t,name,f);}
 else memcpy(val,border.data(),16);
}
static void APIENTRY TexParameterIiv(E t,E name,const I* p){texParam(t,name,const_cast<I*>(p),true);}
static void APIENTRY TexParameterIuiv(E t,E name,const U* p){texParam(t,name,const_cast<U*>(p),true);}
static void APIENTRY GetTexParameterIiv(E t,E name,I* p){texParam(t,name,p,false);}
static void APIENTRY GetTexParameterIuiv(E t,E name,U* p){texParam(t,name,p,false);}
static void APIENTRY ClearBufferiv(E buffer,I i,const I* value){
 if(buffer!=GL_COLOR)return intelClearI(buffer,i,value);
 if(!validColor(i))return;
 if(colorFormat65(ex().draw,get(GL_DRAW_BUFFER0+i))!=GL_RGBA8I)return error();
 F v[4];for(int k=0;k<4;k++)v[k]=(std::clamp(value[k],-128,127)+128)/255.f;
 intelClearF(buffer,i,v);
}
static void APIENTRY ClearBufferuiv(E buffer,I i,const U* value){
 if(buffer!=GL_COLOR)return error(GL_INVALID_ENUM);
 if(!validColor(i))return;
 auto& fb=ex().fb[ex().draw];auto it=fb.find(get(GL_DRAW_BUFFER0+i));
 if(it==fb.end()||image(it->second).format!=GL_RGBA8UI)return error();
 F v[4];for(int k=0;k<4;k++)v[k]=std::min(value[k],255u)/255.f;
 intelClearF(buffer,i,v);
}
