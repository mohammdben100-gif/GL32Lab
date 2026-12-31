// A hidden generic attribute follows the exact vertex fetch order of the GPU.
// Cache consecutive indices across draws. Never round a vertex ID into float.
struct Vertex65{
 I slot=-1;
 Attr saved;
 bool apply(I attribute,I first,I n,E type,const void* indices){
    if(!n)return true;
    if(n<0||first<0){error(GL_INVALID_VALUE);return false;}
    if(attribute<0||attribute>=current->count||current->nativeVao)return false;
    uint64_t used=uint64_t(first)+n;
    if(type){
       int width=type==GL_UNSIGNED_BYTE?1:type==GL_UNSIGNED_SHORT?2:type==GL_UNSIGNED_INT?4:0;
       if(!width){error(GL_INVALID_ENUM);return false;}
       auto src=static_cast<const unsigned char*>(indices);
       if(current->bound->element){
          I total=0;current->parameterFn(GL_ELEMENT_ARRAY_BUFFER,GL_BUFFER_SIZE,&total);
          auto offset=uintptr_t(indices);uint64_t length=uint64_t(n)*width;
          if(total<0||length>U(total)||offset>U(total)-length)return false;
          auto& data=current->indexScratch;data.resize(size_t(length));
          ICD64(GETBUFFERSUBDATA,GetBufferSubData)(GL_ELEMENT_ARRAY_BUFFER,offset,length,data.data());
          src=data.data();
       }
       if(!src)return false;
       used=0;
       for(I i=0;i<n;i++){
          U index=0;memcpy(&index,src+size_t(i)*width,width);
          if(ex().restart&&index==ex().restartIndex)continue;
          used=std::max(used,uint64_t(index)+1);
       }
       if(!used)return true;
    }
    if(used>16777217u)return false;
    auto& seq=ex().vertexIDs;
    if(seq.size()<used){
       auto prev=seq.size();seq.resize(size_t(used));
       for(size_t i=prev;i<seq.size();i++)seq[i]=F(i);
    }
    slot=attribute;saved=current->bound->a[slot];
    BufferScope scope(0);
    current->pointer(slot,1,GL_FLOAT,GL_FALSE,0,seq.data());
    if(!saved.enabled)current->enable(slot);
    return true;
 }
 ~Vertex65(){
    if(slot<0)return;
    BufferScope scope(saved.vbo);
    if(!saved.enabled)current->disable(slot);
    current->pointer(slot,saved.size,saved.type,saved.normalized,saved.stride,saved.offset);
 }
};
