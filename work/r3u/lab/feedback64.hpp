// Identity capture is possible without reproducing the vertex shader. Accept
// only statically verified direct input copies and a matching primitive stream.
static void APIENTRY TransformFeedbackVaryings(U p,I n,const char* const* list,E mode){
 if(!programOK(current,p))return;if(n<0||(mode==GL_SEPARATE_ATTRIBS&&n>4))return error(GL_INVALID_VALUE);
 if(mode!=GL_SEPARATE_ATTRIBS&&mode!=GL_INTERLEAVED_ATTRIBS)return error(GL_INVALID_ENUM);
 if(ex().capturing)return error();auto& m=ex().pending[p];m.capture.clear();m.mode=mode;
 for(I i=0;i<n;i++)m.capture.emplace_back(list[i]);
}
static void APIENTRY GetTransformFeedbackVarying(U p,U i,I n,I* len,I* size,E* type,char* name){
 if(!validProgram(p))return;
 auto& m=ex().programs[p];if(n<0||i>=m.capture.size())return error(GL_INVALID_VALUE);
 auto& label=m.capture[i];auto it=m.copies.find(label);if(it==m.copies.end())return error();
 int k=it->second.width;*size=1;*type=k==1?GL_FLOAT:GL_FLOAT_VEC2+k-2;copyText(label,n,len,name);
}
static void APIENTRY BeginTransformFeedback(E mode){
 auto& s=ex();if(s.capturing)return error();
 if(mode!=GL_POINTS&&mode!=GL_LINES&&mode!=GL_TRIANGLES)return error(GL_INVALID_ENUM);
 U program=get(GL_CURRENT_PROGRAM);auto it=s.programs.find(program);
 if(it==s.programs.end()||it->second.capture.empty())return error();
 auto& m=it->second;
 for(U i=0;i<m.capture.size();i++){
 auto found=m.copies.find(m.capture[i]);if(found==m.copies.end()||found->second.location<0||!s.indexed[1][m.mode==GL_SEPARATE_ATTRIBS?i:0].id)return error();
 }
 s.mode=mode;s.capturing=program;s.written=0;
}
static void APIENTRY EndTransformFeedback(){if(!ex().capturing)return error();ex().capturing=0;}
static bool capture(E mode,I first,I n){
 auto& s=ex();if(!s.capturing)return true;
 if(s.mode!=mode||first<0||n<0||n>1048576||s.capturing!=U(get(GL_CURRENT_PROGRAM)))return false;
 n-=n%(mode==GL_TRIANGLES?3:mode==GL_LINES?2:1);
 auto& m=s.programs[s.capturing];bool separate=m.mode==GL_SEPARATE_ATTRIBS;
 std::vector<F> out[4];int width[4]{};
 for(U i=0;i<m.capture.size();i++)width[separate?i:0]+=m.copies.at(m.capture[i]).width;
 int offset=0;
 for(U i=0;i<m.capture.size();i++){
 auto& copy=m.copies.at(m.capture[i]);auto& a=current->bound->a[copy.location];
 if(!a.vbo||!a.enabled||a.type!=GL_FLOAT||copy.width!=a.size)return false;
 int idx=separate?i:0;auto& dest=out[idx];dest.resize(size_t(n)*width[idx]);
 size_t stride=a.stride?a.stride:a.size*4;size_t at=(uintptr_t)a.offset;
 size_t count=bytes(a.vbo);
 if(at>count||uint64_t(first)*stride>count-at)return false;
 at+=first*stride;
 if(!n)continue;
 uint64_t len=uint64_t(n-1)*stride+4*a.size;
 if(len>count-at||len>67108864)return false;
 std::vector<unsigned char> src(static_cast<size_t>(len));
 BufferScope tmp(a.vbo);ICD64(GETBUFFERSUBDATA,GetBufferSubData)(GL_ARRAY_BUFFER,at,len,src.data());
 for(I k=0;k<n;k++)memcpy(dest.data()+size_t(k)*width[idx]+offset,src.data()+k*stride,4*a.size);
 if(!separate)offset+=a.size;
 }
 for(int j=0;j<4;j++)if(width[j]){
 auto q=s.indexed[1][j];auto limit=q.base?bytes(q.id):q.size;
 if((s.written+uint64_t(n))*width[j]*4>uint64_t(limit)||q.offset>bytes(q.id)-limit)return false;
 BufferScope tmp(q.id);ICD64(BUFFERSUBDATA,BufferSubData)(GL_ARRAY_BUFFER,q.offset+s.written*width[j]*4,out[j].size()*4,out[j].data());
 }s.generation++;s.written+=n;return true;
}
