if(m=="glVertexAttribI1i"){
 GLint v[]={-17,91,-6,101};auto fn=FN(VERTEXATTRIBI1I,VertexAttribI1i);fn(2,v[0]);ok("attribute set");
 U actual[4]={};FN(GETVERTEXATTRIBIUIV,GetVertexAttribIuiv)(2,GL_CURRENT_VERTEX_ATTRIB,actual);
 for(I i=0;i<4;i++)require(actual[i]==(i<1?U(v[i]):U(i==3)),"exact typed component");
 fn(999,v[0]);expect65(GL_INVALID_VALUE);return;
}
if(m=="glVertexAttribI2i"){
 GLint v[]={-17,91,-6,101};auto fn=FN(VERTEXATTRIBI2I,VertexAttribI2i);fn(2,v[0],v[1]);ok("attribute set");
 U actual[4]={};FN(GETVERTEXATTRIBIUIV,GetVertexAttribIuiv)(2,GL_CURRENT_VERTEX_ATTRIB,actual);
 for(I i=0;i<4;i++)require(actual[i]==(i<2?U(v[i]):U(i==3)),"exact typed component");
 fn(999,v[0],v[1]);expect65(GL_INVALID_VALUE);return;
}
if(m=="glVertexAttribI3i"){
 GLint v[]={-17,91,-6,101};auto fn=FN(VERTEXATTRIBI3I,VertexAttribI3i);fn(2,v[0],v[1],v[2]);ok("attribute set");
 U actual[4]={};FN(GETVERTEXATTRIBIUIV,GetVertexAttribIuiv)(2,GL_CURRENT_VERTEX_ATTRIB,actual);
 for(I i=0;i<4;i++)require(actual[i]==(i<3?U(v[i]):U(i==3)),"exact typed component");
 fn(999,v[0],v[1],v[2]);expect65(GL_INVALID_VALUE);return;
}
if(m=="glVertexAttribI4i"){
 GLint v[]={-17,91,-6,101};auto fn=FN(VERTEXATTRIBI4I,VertexAttribI4i);fn(2,v[0],v[1],v[2],v[3]);ok("attribute set");
 U actual[4]={};FN(GETVERTEXATTRIBIUIV,GetVertexAttribIuiv)(2,GL_CURRENT_VERTEX_ATTRIB,actual);
 for(I i=0;i<4;i++)require(actual[i]==(i<4?U(v[i]):U(i==3)),"exact typed component");
 fn(999,v[0],v[1],v[2],v[3]);expect65(GL_INVALID_VALUE);return;
}
if(m=="glVertexAttribI1ui"){
 GLuint v[]={17,91,6,201};auto fn=FN(VERTEXATTRIBI1UI,VertexAttribI1ui);fn(2,v[0]);ok("attribute set");
 U actual[4]={};FN(GETVERTEXATTRIBIUIV,GetVertexAttribIuiv)(2,GL_CURRENT_VERTEX_ATTRIB,actual);
 for(I i=0;i<4;i++)require(actual[i]==(i<1?U(v[i]):U(i==3)),"exact typed component");
 fn(999,v[0]);expect65(GL_INVALID_VALUE);return;
}
if(m=="glVertexAttribI2ui"){
 GLuint v[]={17,91,6,201};auto fn=FN(VERTEXATTRIBI2UI,VertexAttribI2ui);fn(2,v[0],v[1]);ok("attribute set");
 U actual[4]={};FN(GETVERTEXATTRIBIUIV,GetVertexAttribIuiv)(2,GL_CURRENT_VERTEX_ATTRIB,actual);
 for(I i=0;i<4;i++)require(actual[i]==(i<2?U(v[i]):U(i==3)),"exact typed component");
 fn(999,v[0],v[1]);expect65(GL_INVALID_VALUE);return;
}
if(m=="glVertexAttribI3ui"){
 GLuint v[]={17,91,6,201};auto fn=FN(VERTEXATTRIBI3UI,VertexAttribI3ui);fn(2,v[0],v[1],v[2]);ok("attribute set");
 U actual[4]={};FN(GETVERTEXATTRIBIUIV,GetVertexAttribIuiv)(2,GL_CURRENT_VERTEX_ATTRIB,actual);
 for(I i=0;i<4;i++)require(actual[i]==(i<3?U(v[i]):U(i==3)),"exact typed component");
 fn(999,v[0],v[1],v[2]);expect65(GL_INVALID_VALUE);return;
}
if(m=="glVertexAttribI4ui"){
 GLuint v[]={17,91,6,201};auto fn=FN(VERTEXATTRIBI4UI,VertexAttribI4ui);fn(2,v[0],v[1],v[2],v[3]);ok("attribute set");
 U actual[4]={};FN(GETVERTEXATTRIBIUIV,GetVertexAttribIuiv)(2,GL_CURRENT_VERTEX_ATTRIB,actual);
 for(I i=0;i<4;i++)require(actual[i]==(i<4?U(v[i]):U(i==3)),"exact typed component");
 fn(999,v[0],v[1],v[2],v[3]);expect65(GL_INVALID_VALUE);return;
}
if(m=="glVertexAttribI1iv"){
 GLint v[]={-17,91,-6,101};auto fn=FN(VERTEXATTRIBI1IV,VertexAttribI1iv);fn(2,v);ok("attribute set");
 U actual[4]={};FN(GETVERTEXATTRIBIUIV,GetVertexAttribIuiv)(2,GL_CURRENT_VERTEX_ATTRIB,actual);
 for(I i=0;i<4;i++)require(actual[i]==(i<1?U(v[i]):U(i==3)),"exact typed component");
 fn(999,v);expect65(GL_INVALID_VALUE);return;
}
if(m=="glVertexAttribI2iv"){
 GLint v[]={-17,91,-6,101};auto fn=FN(VERTEXATTRIBI2IV,VertexAttribI2iv);fn(2,v);ok("attribute set");
 U actual[4]={};FN(GETVERTEXATTRIBIUIV,GetVertexAttribIuiv)(2,GL_CURRENT_VERTEX_ATTRIB,actual);
 for(I i=0;i<4;i++)require(actual[i]==(i<2?U(v[i]):U(i==3)),"exact typed component");
 fn(999,v);expect65(GL_INVALID_VALUE);return;
}
if(m=="glVertexAttribI3iv"){
 GLint v[]={-17,91,-6,101};auto fn=FN(VERTEXATTRIBI3IV,VertexAttribI3iv);fn(2,v);ok("attribute set");
 U actual[4]={};FN(GETVERTEXATTRIBIUIV,GetVertexAttribIuiv)(2,GL_CURRENT_VERTEX_ATTRIB,actual);
 for(I i=0;i<4;i++)require(actual[i]==(i<3?U(v[i]):U(i==3)),"exact typed component");
 fn(999,v);expect65(GL_INVALID_VALUE);return;
}
if(m=="glVertexAttribI4iv"){
 GLint v[]={-17,91,-6,101};auto fn=FN(VERTEXATTRIBI4IV,VertexAttribI4iv);fn(2,v);ok("attribute set");
 U actual[4]={};FN(GETVERTEXATTRIBIUIV,GetVertexAttribIuiv)(2,GL_CURRENT_VERTEX_ATTRIB,actual);
 for(I i=0;i<4;i++)require(actual[i]==(i<4?U(v[i]):U(i==3)),"exact typed component");
 fn(999,v);expect65(GL_INVALID_VALUE);return;
}
if(m=="glVertexAttribI1uiv"){
 GLuint v[]={17,91,6,201};auto fn=FN(VERTEXATTRIBI1UIV,VertexAttribI1uiv);fn(2,v);ok("attribute set");
 U actual[4]={};FN(GETVERTEXATTRIBIUIV,GetVertexAttribIuiv)(2,GL_CURRENT_VERTEX_ATTRIB,actual);
 for(I i=0;i<4;i++)require(actual[i]==(i<1?U(v[i]):U(i==3)),"exact typed component");
 fn(999,v);expect65(GL_INVALID_VALUE);return;
}
if(m=="glVertexAttribI2uiv"){
 GLuint v[]={17,91,6,201};auto fn=FN(VERTEXATTRIBI2UIV,VertexAttribI2uiv);fn(2,v);ok("attribute set");
 U actual[4]={};FN(GETVERTEXATTRIBIUIV,GetVertexAttribIuiv)(2,GL_CURRENT_VERTEX_ATTRIB,actual);
 for(I i=0;i<4;i++)require(actual[i]==(i<2?U(v[i]):U(i==3)),"exact typed component");
 fn(999,v);expect65(GL_INVALID_VALUE);return;
}
if(m=="glVertexAttribI3uiv"){
 GLuint v[]={17,91,6,201};auto fn=FN(VERTEXATTRIBI3UIV,VertexAttribI3uiv);fn(2,v);ok("attribute set");
 U actual[4]={};FN(GETVERTEXATTRIBIUIV,GetVertexAttribIuiv)(2,GL_CURRENT_VERTEX_ATTRIB,actual);
 for(I i=0;i<4;i++)require(actual[i]==(i<3?U(v[i]):U(i==3)),"exact typed component");
 fn(999,v);expect65(GL_INVALID_VALUE);return;
}
if(m=="glVertexAttribI4uiv"){
 GLuint v[]={17,91,6,201};auto fn=FN(VERTEXATTRIBI4UIV,VertexAttribI4uiv);fn(2,v);ok("attribute set");
 U actual[4]={};FN(GETVERTEXATTRIBIUIV,GetVertexAttribIuiv)(2,GL_CURRENT_VERTEX_ATTRIB,actual);
 for(I i=0;i<4;i++)require(actual[i]==(i<4?U(v[i]):U(i==3)),"exact typed component");
 fn(999,v);expect65(GL_INVALID_VALUE);return;
}
if(m=="glVertexAttribI4bv"){
 GLbyte v[]={-17,91,-6,101};auto fn=FN(VERTEXATTRIBI4BV,VertexAttribI4bv);fn(2,v);ok("attribute set");
 U actual[4]={};FN(GETVERTEXATTRIBIUIV,GetVertexAttribIuiv)(2,GL_CURRENT_VERTEX_ATTRIB,actual);
 for(I i=0;i<4;i++)require(actual[i]==(i<4?U(v[i]):U(i==3)),"exact typed component");
 fn(999,v);expect65(GL_INVALID_VALUE);return;
}
if(m=="glVertexAttribI4sv"){
 GLshort v[]={-17,91,-6,101};auto fn=FN(VERTEXATTRIBI4SV,VertexAttribI4sv);fn(2,v);ok("attribute set");
 U actual[4]={};FN(GETVERTEXATTRIBIUIV,GetVertexAttribIuiv)(2,GL_CURRENT_VERTEX_ATTRIB,actual);
 for(I i=0;i<4;i++)require(actual[i]==(i<4?U(v[i]):U(i==3)),"exact typed component");
 fn(999,v);expect65(GL_INVALID_VALUE);return;
}
if(m=="glVertexAttribI4ubv"){
 GLubyte v[]={17,91,6,201};auto fn=FN(VERTEXATTRIBI4UBV,VertexAttribI4ubv);fn(2,v);ok("attribute set");
 U actual[4]={};FN(GETVERTEXATTRIBIUIV,GetVertexAttribIuiv)(2,GL_CURRENT_VERTEX_ATTRIB,actual);
 for(I i=0;i<4;i++)require(actual[i]==(i<4?U(v[i]):U(i==3)),"exact typed component");
 fn(999,v);expect65(GL_INVALID_VALUE);return;
}
if(m=="glVertexAttribI4usv"){
 GLushort v[]={17,91,6,201};auto fn=FN(VERTEXATTRIBI4USV,VertexAttribI4usv);fn(2,v);ok("attribute set");
 U actual[4]={};FN(GETVERTEXATTRIBIUIV,GetVertexAttribIuiv)(2,GL_CURRENT_VERTEX_ATTRIB,actual);
 for(I i=0;i<4;i++)require(actual[i]==(i<4?U(v[i]):U(i==3)),"exact typed component");
 fn(999,v);expect65(GL_INVALID_VALUE);return;
}
if(m=="glUniform1ui"){
 auto p=program(v4,"#version 150\nuniform uint arg;out vec4 c;void main(){c=vec4(float(arg)/255.,.25,.5,1.);}");
 I loc=location5(p,"arg");U v[]={5,37,99,211},out[4]={};auto fn=FN(UNIFORM1UI,Uniform1ui);
 fn(loc,v[0]);FN(GETUNIFORMUIV,GetUniformuiv)(p,loc,out);require(!memcmp(v,out,1*4),"uniform roundtrip");
 zero4();draw5();pixel(25,12,v[0],64,128);
 loc=-1;fn(loc,v[0]);ok("ignored location");
 drop(p);return;
}
if(m=="glUniform2ui"){
 auto p=program(v4,"#version 150\nuniform uvec2 arg;out vec4 c;void main(){c=vec4(float(arg.y)/255.,.25,.5,1.);}");
 I loc=location5(p,"arg");U v[]={5,37,99,211},out[4]={};auto fn=FN(UNIFORM2UI,Uniform2ui);
 fn(loc,v[0],v[1]);FN(GETUNIFORMUIV,GetUniformuiv)(p,loc,out);require(!memcmp(v,out,2*4),"uniform roundtrip");
 zero4();draw5();pixel(25,12,v[1],64,128);
 loc=-1;fn(loc,v[0],v[1]);ok("ignored location");
 drop(p);return;
}
if(m=="glUniform3ui"){
 auto p=program(v4,"#version 150\nuniform uvec3 arg;out vec4 c;void main(){c=vec4(float(arg.z)/255.,.25,.5,1.);}");
 I loc=location5(p,"arg");U v[]={5,37,99,211},out[4]={};auto fn=FN(UNIFORM3UI,Uniform3ui);
 fn(loc,v[0],v[1],v[2]);FN(GETUNIFORMUIV,GetUniformuiv)(p,loc,out);require(!memcmp(v,out,3*4),"uniform roundtrip");
 zero4();draw5();pixel(25,12,v[2],64,128);
 loc=-1;fn(loc,v[0],v[1],v[2]);ok("ignored location");
 drop(p);return;
}
if(m=="glUniform4ui"){
 auto p=program(v4,"#version 150\nuniform uvec4 arg;out vec4 c;void main(){c=vec4(float(arg.w)/255.,.25,.5,1.);}");
 I loc=location5(p,"arg");U v[]={5,37,99,211},out[4]={};auto fn=FN(UNIFORM4UI,Uniform4ui);
 fn(loc,v[0],v[1],v[2],v[3]);FN(GETUNIFORMUIV,GetUniformuiv)(p,loc,out);require(!memcmp(v,out,4*4),"uniform roundtrip");
 zero4();draw5();pixel(25,12,v[3],64,128);
 loc=-1;fn(loc,v[0],v[1],v[2],v[3]);ok("ignored location");
 drop(p);return;
}
if(m=="glUniform1uiv"){
 auto p=program(v4,"#version 150\nuniform uint arg;out vec4 c;void main(){c=vec4(float(arg)/255.,.25,.5,1.);}");
 I loc=location5(p,"arg");U v[]={5,37,99,211},out[4]={};auto fn=FN(UNIFORM1UIV,Uniform1uiv);
 fn(loc,1,v);FN(GETUNIFORMUIV,GetUniformuiv)(p,loc,out);require(!memcmp(v,out,1*4),"uniform roundtrip");
 zero4();draw5();pixel(25,12,v[0],64,128);
 fn(loc,-1,v);expect65(GL_INVALID_VALUE);
 drop(p);return;
}
if(m=="glUniform2uiv"){
 auto p=program(v4,"#version 150\nuniform uvec2 arg;out vec4 c;void main(){c=vec4(float(arg.y)/255.,.25,.5,1.);}");
 I loc=location5(p,"arg");U v[]={5,37,99,211},out[4]={};auto fn=FN(UNIFORM2UIV,Uniform2uiv);
 fn(loc,1,v);FN(GETUNIFORMUIV,GetUniformuiv)(p,loc,out);require(!memcmp(v,out,2*4),"uniform roundtrip");
 zero4();draw5();pixel(25,12,v[1],64,128);
 fn(loc,-1,v);expect65(GL_INVALID_VALUE);
 drop(p);return;
}
if(m=="glUniform3uiv"){
 auto p=program(v4,"#version 150\nuniform uvec3 arg;out vec4 c;void main(){c=vec4(float(arg.z)/255.,.25,.5,1.);}");
 I loc=location5(p,"arg");U v[]={5,37,99,211},out[4]={};auto fn=FN(UNIFORM3UIV,Uniform3uiv);
 fn(loc,1,v);FN(GETUNIFORMUIV,GetUniformuiv)(p,loc,out);require(!memcmp(v,out,3*4),"uniform roundtrip");
 zero4();draw5();pixel(25,12,v[2],64,128);
 fn(loc,-1,v);expect65(GL_INVALID_VALUE);
 drop(p);return;
}
if(m=="glUniform4uiv"){
 auto p=program(v4,"#version 150\nuniform uvec4 arg;out vec4 c;void main(){c=vec4(float(arg.w)/255.,.25,.5,1.);}");
 I loc=location5(p,"arg");U v[]={5,37,99,211},out[4]={};auto fn=FN(UNIFORM4UIV,Uniform4uiv);
 fn(loc,1,v);FN(GETUNIFORMUIV,GetUniformuiv)(p,loc,out);require(!memcmp(v,out,4*4),"uniform roundtrip");
 zero4();draw5();pixel(25,12,v[3],64,128);
 fn(loc,-1,v);expect65(GL_INVALID_VALUE);
 drop(p);return;
}