static void APIENTRY VertexAttribI1iv(U i,const I* v){setAttr(i,1,v);}
static void APIENTRY VertexAttribI1i(U i,I v0){I v[]={v0};setAttr(i,1,v);}
static void APIENTRY VertexAttribI2iv(U i,const I* v){setAttr(i,2,v);}
static void APIENTRY VertexAttribI2i(U i,I v0,I v1){I v[]={v0,v1};setAttr(i,2,v);}
static void APIENTRY VertexAttribI3iv(U i,const I* v){setAttr(i,3,v);}
static void APIENTRY VertexAttribI3i(U i,I v0,I v1,I v2){I v[]={v0,v1,v2};setAttr(i,3,v);}
static void APIENTRY VertexAttribI4iv(U i,const I* v){setAttr(i,4,v);}
static void APIENTRY VertexAttribI4i(U i,I v0,I v1,I v2,I v3){I v[]={v0,v1,v2,v3};setAttr(i,4,v);}
static void APIENTRY VertexAttribI1uiv(U i,const U* v){setAttr(i,1,v);}
static void APIENTRY VertexAttribI1ui(U i,U v0){U v[]={v0};setAttr(i,1,v);}
static void APIENTRY VertexAttribI2uiv(U i,const U* v){setAttr(i,2,v);}
static void APIENTRY VertexAttribI2ui(U i,U v0,U v1){U v[]={v0,v1};setAttr(i,2,v);}
static void APIENTRY VertexAttribI3uiv(U i,const U* v){setAttr(i,3,v);}
static void APIENTRY VertexAttribI3ui(U i,U v0,U v1,U v2){U v[]={v0,v1,v2};setAttr(i,3,v);}
static void APIENTRY VertexAttribI4uiv(U i,const U* v){setAttr(i,4,v);}
static void APIENTRY VertexAttribI4ui(U i,U v0,U v1,U v2,U v3){U v[]={v0,v1,v2,v3};setAttr(i,4,v);}
static void APIENTRY VertexAttribI4bv(U i,const GLbyte* v){setAttr(i,4,v);}
static void APIENTRY VertexAttribI4ubv(U i,const GLubyte* v){setAttr(i,4,v);}
static void APIENTRY VertexAttribI4sv(U i,const GLshort* v){setAttr(i,4,v);}
static void APIENTRY VertexAttribI4usv(U i,const GLushort* v){setAttr(i,4,v);}
static void APIENTRY Uniform1uiv(I loc,I count,const U* v){if(loc==-1)return;if(count<0||count>16384)return error(GL_INVALID_VALUE);for(int i=0;i<count*1;i++)if(v[i]>0x7fffffffu)return error();ICD64(UNIFORM1IV,Uniform1iv)(loc,count,(const I*)v);}
static void APIENTRY Uniform1ui(I loc,U v0){U data[]={v0};Uniform1uiv(loc,1,data);}
static void APIENTRY Uniform2uiv(I loc,I count,const U* v){if(loc==-1)return;if(count<0||count>16384)return error(GL_INVALID_VALUE);for(int i=0;i<count*2;i++)if(v[i]>0x7fffffffu)return error();ICD64(UNIFORM2IV,Uniform2iv)(loc,count,(const I*)v);}
static void APIENTRY Uniform2ui(I loc,U v0,U v1){U data[]={v0,v1};Uniform2uiv(loc,1,data);}
static void APIENTRY Uniform3uiv(I loc,I count,const U* v){if(loc==-1)return;if(count<0||count>16384)return error(GL_INVALID_VALUE);for(int i=0;i<count*3;i++)if(v[i]>0x7fffffffu)return error();ICD64(UNIFORM3IV,Uniform3iv)(loc,count,(const I*)v);}
static void APIENTRY Uniform3ui(I loc,U v0,U v1,U v2){U data[]={v0,v1,v2};Uniform3uiv(loc,1,data);}
static void APIENTRY Uniform4uiv(I loc,I count,const U* v){if(loc==-1)return;if(count<0||count>16384)return error(GL_INVALID_VALUE);for(int i=0;i<count*4;i++)if(v[i]>0x7fffffffu)return error();ICD64(UNIFORM4IV,Uniform4iv)(loc,count,(const I*)v);}
static void APIENTRY Uniform4ui(I loc,U v0,U v1,U v2,U v3){U data[]={v0,v1,v2,v3};Uniform4uiv(loc,1,data);}