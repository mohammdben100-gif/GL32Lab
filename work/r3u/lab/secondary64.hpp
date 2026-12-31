// The 2057 ICD drops a sparse MRT output and ignores blending on slot 1.
// Link a secondary fragment variant against the same vertex inputs.
static bool secondPass(U p,U& result){
 auto it=ex().secondary.find(p);if(it==ex().secondary.end())return false;
 auto& m=it->second;
 if(!m.id){
 auto src=m.source;size_t pos=0;bool found=false;
 while((pos=src.find("gl_FragData[",pos))!=std::string::npos){
 size_t end=src.find(']',pos);if(end==std::string::npos)return false;
 int i=atoi(src.c_str()+pos+12);if(i==1)found=true;
 src.replace(pos,end+1-pos,i==1?"gl_FragColor":"g32lab_unused");pos+=12;
 }
 if(!found)return false;
 auto line=src.find("#line");if(line==std::string::npos)return false;
 src.insert(line,"vec4 g32lab_unused;\n");
 U prog=ICD64(CREATEPROGRAM,CreateProgram)();
 for(int i=0;i<2;i++){
 U sh=current->createShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);auto code=(i?src:m.vertex).c_str();
 current->shaderSource(sh,1,&code,nullptr);current->compileFn(sh);
 ICD64(ATTACHSHADER,AttachShader)(prog,sh);current->deleteShader(sh);
 }
 I count=0;current->programFn(p,GL_ACTIVE_ATTRIBUTES,&count);
 for(I k=0;k<count;k++){
 char name[512]{};I size=0;E type=0;ICD64(GETACTIVEATTRIB,GetActiveAttrib)(p,k,512,nullptr,&size,&type,name);
 I idx=ICD64(GETATTRIBLOCATION,GetAttribLocation)(p,name);if(idx>=0)ICD64(BINDATTRIBLOCATION,BindAttribLocation)(prog,idx,name);
 }
 current->linkFn(prog);I linked=0;current->programFn(prog,GL_LINK_STATUS,&linked);
 if(!linked){current->deleteProgram(prog);return false;}
 m.id=prog;
 }
 I count=0;current->programFn(m.id,GL_ACTIVE_UNIFORMS,&count);
 auto use=ICD64(USEPROGRAM,UseProgram);use(m.id);
 for(I k=0;k<count;k++){
 E type=0;char name[512]{};I size=0;
 ICD64(GETACTIVEUNIFORM,GetActiveUniform)(m.id,k,512,nullptr,&size,&type,name);
 auto loc=ICD64(GETUNIFORMLOCATION,GetUniformLocation);I a=loc(p,name),b=loc(m.id,name);
 if(a<0||b<0||size!=1){use(p);return false;}
 if(type==GL_INT||type==GL_BOOL||type==GL_SAMPLER_2D){
 I val=0;ICD64(GETUNIFORMIV,GetUniformiv)(p,a,&val);ICD64(UNIFORM1I,Uniform1i)(b,val);
 }else{
 F v[16]{};ICD64(GETUNIFORMFV,GetUniformfv)(p,a,v);
 switch(type){
 case GL_FLOAT:ICD64(UNIFORM1FV,Uniform1fv)(b,1,v);break;
 case GL_FLOAT_VEC2:ICD64(UNIFORM2FV,Uniform2fv)(b,1,v);break;
 case GL_FLOAT_VEC3:ICD64(UNIFORM3FV,Uniform3fv)(b,1,v);break;
 case GL_FLOAT_VEC4:ICD64(UNIFORM4FV,Uniform4fv)(b,1,v);break;
 case GL_FLOAT_MAT4:ICD64(UNIFORMMATRIX4FV,UniformMatrix4fv)(b,1,0,v);break;
 default:use(p);return false;
 }
 }
 }
 use(p);result=m.id;return true;
}
