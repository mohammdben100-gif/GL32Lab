// Cyclic order preserves winding while moving the first vertex into
// the last (legacy flat shading) position.
static bool indexPath(E t){return ex().provoking==GL_FIRST_VERTEX_CONVENTION&&(t==GL_TRIANGLES||t==GL_LINES);}
static void submit(E mode,U* v,I n){
 if(!n)return;
 if(indexPath(mode)){int stride=mode==GL_LINES?2:3;for(int i=0;i+stride<=n;i+=stride)std::rotate(v+i,v+i+1,v+i+stride);}
 REAL(glDrawElements)(mode,n,GL_UNSIGNED_INT,v);
}
static void indexed(E mode,I n,E type,const void* ptr,I first=-1){
 auto& s=ex();auto& v=current->wideScratch;
 if(n<0||n>16777216)return error(GL_INVALID_VALUE);if(!n)return;
 int size=type==GL_UNSIGNED_BYTE?1:type==GL_UNSIGNED_SHORT?2:type==GL_UNSIGNED_INT?4:0;
 if(!size)return error(GL_INVALID_ENUM);
 U element=current->bound->element;auto data=(const unsigned char*)ptr;
 if(first<0&&element){
 I count=0;current->parameterFn(GL_ELEMENT_ARRAY_BUFFER,GL_BUFFER_SIZE,&count);
 if(count<n*size||(uintptr_t)ptr>size_t(count-n*size))return error();
 auto& bytes=current->indexScratch;bytes.resize(n*size);
 ICD64(GETBUFFERSUBDATA,GetBufferSubData)(GL_ELEMENT_ARRAY_BUFFER,(GLintptr)ptr,n*size,bytes.data());data=bytes.data();
 }
 if(first<0&&!data)return error();
 if(element)current->bindBuffer(GL_ELEMENT_ARRAY_BUFFER,0);
 v.resize(n);int k=0;
 for(int i=0;i<n;i++){
 U id=0;if(first>=0)id=U(first)+i;else memcpy(&id,data+i*size,size);
 if(first<0&&s.restart&&id==s.restartIndex){submit(mode,v.data(),k);k=0;}
 else v[k++]=id;
 }
 submit(mode,v.data(),k);if(element)current->bindBuffer(GL_ELEMENT_ARRAY_BUFFER,element);
}
