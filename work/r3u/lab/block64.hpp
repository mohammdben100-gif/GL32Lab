using std::string;
static bool validProgram(U p){
 if(!programOK(current,p))return false;
 I linked=0;current->programFn(p,GL_LINK_STATUS,&linked);
 if(!linked)error();return linked;
}
static I countUniforms(U p){I count=0;current->programFn(p,GL_ACTIVE_UNIFORMS,&count);return count;}
static string uniformName(U p,U index,E* ty=nullptr,I* size=nullptr){
 I k=0,n=0;E t=0;char name[1024]={};ICD64(GETACTIVEUNIFORM,GetActiveUniform)(p,index,1024,&k,&n,&t,name);
 if(ty)*ty=t;if(size)*size=n;
 string label(name,k);
 auto it=ex().programs.find(p);
 if(it!=ex().programs.end())for(auto& b:it->second.blocks)for(auto& f:b.fields)
   if(f.stride&&f.name==label)return label+"[0]";
 return label;
}
static void APIENTRY GetUniformIndices(U p,I count,const char* const* names,U* out){
 if(!validProgram(p))return;if(count<0)return error(GL_INVALID_VALUE);
 int n=countUniforms(p);for(I i=0;i<count;i++){out[i]=GL_INVALID_INDEX;
 for(I j=0;j<n;j++){auto name=uniformName(p,j);if(name==names[i]||name==string(names[i])+"[0]"){out[i]=j;break;}}}
}
static void APIENTRY GetActiveUniformName(U p,U i,I n,I* written,char* ptr){
 if(!validProgram(p))return;if(i>=U(countUniforms(p))||n<0)return error(GL_INVALID_VALUE);copyText(uniformName(p,i),n,written,ptr);
}
static void APIENTRY GetActiveUniformsiv(U p,I count,const U* ids,E name,I* out){
 if(!validProgram(p))return;I n=countUniforms(p);if(count<0||count>n)return error(GL_INVALID_VALUE);
 for(int k=0;k<count;k++)if(ids[k]>=U(n))return error(GL_INVALID_VALUE);
 for(int k=0;k<count;k++){
 E ty=0;I size=0;auto label=uniformName(p,ids[k],&ty,&size);
 auto& blocks=ex().programs[p].blocks;I block=-1,offset=-1,stride=-1;
 int arrayStride=-1,rowMajor=0;
 for(size_t j=0;j<blocks.size();j++)for(auto& f:blocks[j].fields)if(f.matches(label)){
   block=I(j);offset=f.offset;stride=f.columns>1?16:0;arrayStride=f.stride;rowMajor=f.rowMajor;size=f.count;
 }
 switch(name){
 case GL_UNIFORM_TYPE:out[k]=ty;break;case GL_UNIFORM_SIZE:out[k]=size;break;
 case GL_UNIFORM_NAME_LENGTH:out[k]=I(label.size()+1);break;case GL_UNIFORM_BLOCK_INDEX:out[k]=block;break;
 case GL_UNIFORM_OFFSET:out[k]=offset;break;case GL_UNIFORM_MATRIX_STRIDE:out[k]=stride;break;
 case GL_UNIFORM_ARRAY_STRIDE:out[k]=arrayStride;break;case GL_UNIFORM_IS_ROW_MAJOR:out[k]=rowMajor;break;
 default:return error(GL_INVALID_ENUM);}
 }
}
static U APIENTRY GetUniformBlockIndex(U p,const char* name){
 if(!validProgram(p))return GL_INVALID_INDEX;auto& blocks=ex().programs[p].blocks;
 for(U k=0;k<blocks.size();k++)if(blocks[k].name==name)return k;return GL_INVALID_INDEX;
}
static glsl::Block64* block(U p,U i){
 if(!validProgram(p))return nullptr;auto& a=ex().programs[p].blocks;
 if(i>=a.size()){error(GL_INVALID_VALUE);return nullptr;}return &a[i];
}
static void APIENTRY GetActiveUniformBlockiv(U p,U i,E key,I* out){
 auto b=block(p,i);if(!b)return;
 switch(key){
 case GL_UNIFORM_BLOCK_BINDING:*out=b->binding;break;
 case GL_UNIFORM_BLOCK_DATA_SIZE:*out=b->bytes;break;
 case GL_UNIFORM_BLOCK_NAME_LENGTH:*out=I(b->name.size()+1);break;
 case GL_UNIFORM_BLOCK_ACTIVE_UNIFORMS:*out=I(b->active.size());break;
 case GL_UNIFORM_BLOCK_ACTIVE_UNIFORM_INDICES:std::copy(b->active.begin(),b->active.end(),out);break;
 case GL_UNIFORM_BLOCK_REFERENCED_BY_VERTEX_SHADER:*out=b->vs;break;
 case GL_UNIFORM_BLOCK_REFERENCED_BY_FRAGMENT_SHADER:*out=b->fs;break;
 case GL_UNIFORM_BLOCK_REFERENCED_BY_GEOMETRY_SHADER:*out=0;break;
 default:error(GL_INVALID_ENUM);
 }
}
static void APIENTRY GetActiveUniformBlockName(U p,U i,I n,I* written,char* ptr){
 auto b=block(p,i);if(!b)return;if(n<0)return error(GL_INVALID_VALUE);copyText(b->name,n,written,ptr);
}
static void APIENTRY UniformBlockBinding(U p,U i,U binding){
 auto b=block(p,i);if(!b)return;if(binding>=36)return error(GL_INVALID_VALUE);b->binding=binding;b->stamp=0;
}
static void APIENTRY GetProgramiv(U p,E key,I* out){
 auto& all=ex().programs;
 if(all.count(p)){
 auto& m=all.at(p);
 switch(key){
 case GL_GEOMETRY_INPUT_TYPE:if(m.geometry){*out=GL_TRIANGLES;return;}break;
 case GL_GEOMETRY_OUTPUT_TYPE:if(m.geometry){*out=GL_TRIANGLE_STRIP;return;}break;
 case GL_GEOMETRY_VERTICES_OUT:if(m.geometry){*out=3;return;}break;
 case GL_ACTIVE_UNIFORM_BLOCKS:*out=I(m.blocks.size());return;
 case GL_ACTIVE_UNIFORM_BLOCK_MAX_NAME_LENGTH:*out=0;for(auto& b:m.blocks)*out=std::max(*out,I(b.name.size()+1));return;
 case GL_TRANSFORM_FEEDBACK_VARYINGS:*out=I(m.capture.size());return;
 case GL_TRANSFORM_FEEDBACK_BUFFER_MODE:*out=m.mode;return;
 case GL_TRANSFORM_FEEDBACK_VARYING_MAX_LENGTH:*out=0;for(auto& v:m.capture)*out=std::max(*out,I(v.size()+1));return;
 }}
 current->programFn(p,key,out);
}
static bool uploadBlocks(glsl::Meta64& meta){
 for(auto& b:meta.blocks){
 auto q=ex().indexed[0][b.binding];if(!q.id)return false;
 if(b.stamp==ex().generation&&b.id==q.id&&b.start==q.offset)continue;
 if((!q.base&&q.size<b.bytes)||q.offset>bytes(q.id)-b.bytes)return false;
 std::vector<F> data(b.bytes/4);BufferScope tmp(q.id);
 ICD64(GETBUFFERSUBDATA,GetBufferSubData)(GL_ARRAY_BUFFER,q.offset,b.bytes,data.data());
 for(auto& f:b.fields)if(f.location>=0){
 auto src=data.data()+f.offset/4;
 std::vector<F> packed;
 if(f.columns>1 || (f.stride&&f.rows<4)){
   packed.resize(f.count*f.columns*f.rows);
   for(int a=0;a<f.count;a++)for(int c=0;c<f.columns;c++)for(int r=0;r<f.rows;r++){
      int from=a*f.stride/4+(f.rowMajor?4*r+c:4*c+r);
      memcpy(&packed[(a*f.columns+c)*f.rows+r],src+from,4);
   }
   src=packed.data();
 }
 if(f.columns>1){
   switch(10*f.columns+f.rows){
#define MATRIX65(key,id,fn) case key: ICD64(id,fn)(f.location,f.count,GL_FALSE,src);break
   MATRIX65(22,UNIFORMMATRIX2FV,UniformMatrix2fv);
   MATRIX65(33,UNIFORMMATRIX3FV,UniformMatrix3fv);
   MATRIX65(44,UNIFORMMATRIX4FV,UniformMatrix4fv);
   MATRIX65(23,UNIFORMMATRIX2X3FV,UniformMatrix2x3fv);
   MATRIX65(24,UNIFORMMATRIX2X4FV,UniformMatrix2x4fv);
   MATRIX65(32,UNIFORMMATRIX3X2FV,UniformMatrix3x2fv);
   MATRIX65(34,UNIFORMMATRIX3X4FV,UniformMatrix3x4fv);
   MATRIX65(42,UNIFORMMATRIX4X2FV,UniformMatrix4x2fv);
   MATRIX65(43,UNIFORMMATRIX4X3FV,UniformMatrix4x3fv);
#undef MATRIX65
   default:return false;}
 }else if(f.type[0]=='i'||f.type[0]=='b'){
   I values[4];std::vector<I> more;I* iv=values;
   if(f.count*f.rows>4){more.resize(f.count*f.rows);iv=more.data();}
   memcpy(iv,src,4*f.count*f.rows);
   if(f.rows==1)ICD64(UNIFORM1IV,Uniform1iv)(f.location,f.count,iv);
   if(f.rows==2)ICD64(UNIFORM2IV,Uniform2iv)(f.location,f.count,iv);
   if(f.rows==3)ICD64(UNIFORM3IV,Uniform3iv)(f.location,f.count,iv);
   if(f.rows==4)ICD64(UNIFORM4IV,Uniform4iv)(f.location,f.count,iv);
 }else{
   if(f.rows==4)ICD64(UNIFORM4FV,Uniform4fv)(f.location,f.count,src);
   if(f.rows==3)ICD64(UNIFORM3FV,Uniform3fv)(f.location,f.count,src);
   if(f.rows==2)ICD64(UNIFORM2FV,Uniform2fv)(f.location,f.count,src);
   if(f.rows==1)ICD64(UNIFORM1FV,Uniform1fv)(f.location,f.count,src);
 }
 }
 b.stamp=ex().generation;b.id=q.id;b.start=q.offset;
 }
 return true;
}
