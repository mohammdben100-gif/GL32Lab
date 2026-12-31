#define INCLUDE64
#include "feature63.cpp"
#undef main
int main(){
 SetErrorMode(3);setbuf(stdout,nullptr);Window win;require(wglMakeCurrent(win.dc,win.rc),"context");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"D3D");setup();
 U t,b[2];glGenTextures(1,&t);glBindTexture(GL_TEXTURE_3D,t);
 auto store=FN(TEXIMAGE3D,TexImage3D);
 for(int h:{1,2,4})for(int d:{8,128,256,512,1024,2048}){
    std::vector<GLubyte> data(h*h*d*4),out(data);
    data[0]=77;data[data.size()-4]=66;
    store(GL_TEXTURE_3D,0,GL_RGBA8,h,h,d,0,GL_RGBA,GL_UNSIGNED_BYTE,data.data());ok("axis");
    glGetTexImage(GL_TEXTURE_3D,0,GL_RGBA,GL_UNSIGNED_BYTE,out.data());ok("read");
    bool initial=out==data;
    GLubyte val[]={83,64,120,255};FN(TEXSUBIMAGE3D,TexSubImage3D)(GL_TEXTURE_3D,0,h-1,h-1,d-1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,val);
    glGetTexImage(GL_TEXTURE_3D,0,GL_RGBA,GL_UNSIGNED_BYTE,out.data());ok("read after");
    memcpy(&data[data.size()-4],val,4);
    printf("h=%d d=%d init=%d partial=%d first=%u last=%u\n",h,d,initial,out==data,out.front(),out[out.size()-4]);
 }
 FN(GENBUFFERS,GenBuffers)(2,b);auto bind=FN(BINDBUFFER,BindBuffer);
 auto gen=FN(BUFFERDATA,BufferData);auto read=FN(GETBUFFERSUBDATA,GetBufferSubData);E tf=GL_TRANSFORM_FEEDBACK_BUFFER;
 for(U count:{30u,96u})for(U offset:{0u,1u,2u,4u,16u}){
    std::vector<U> src(count+offset+1),out(src),empty(src);
    for(U j=0;j<src.size();++j)src[j]=j+100;
    bind(tf,b[0]);gen(tf,src.size()*4,src.data(),GL_DYNAMIC_COPY);read(tf,0,src.size()*4,out.data());ok("raw");
    bool original=src==out;
    bind(tf,b[1]);gen(tf,empty.size()*4,empty.data(),GL_DYNAMIC_COPY);
    bind(GL_COPY_READ_BUFFER,b[0]);bind(GL_COPY_WRITE_BUFFER,b[1]);
    FN(COPYBUFFERSUBDATA,CopyBufferSubData)(GL_COPY_READ_BUFFER,GL_COPY_WRITE_BUFFER,offset*4,offset*4,count*4);
    read(tf,0,out.size()*4,out.data());ok("copy");
    memcpy(&empty[offset],&src[offset],count*4);
    printf("count=%u off=%u raw=%d copy=%d\n",count,offset,original,empty==out);
 }
 return 0;
}
