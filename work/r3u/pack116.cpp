#define GL32_APP_TEST
#include "lab/probe5.cpp"
#undef main
#include <algorithm>
#include <array>
using Create96=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
int main(int argc,char**argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;
 require(argc==2&&wglMakeCurrent(w.dc,w.rc),"bootstrap");
 require(strstr((const char*)glGetString(GL_VENDOR),"Intel")!=nullptr,"hardware");
 auto create=(Create96)wglGetProcAddress("gl32LabCreateEngineContext");
 bool core=string(argv[1]).find("core")==0;
 int a[]={0x2091,3,0x2092,2,0x9126,core?1:2,0};
 require(create&&wglMakeCurrent(nullptr,nullptr),"creator");
 auto rc=create(w.dc,nullptr,a);
 require(rc&&wglMakeCurrent(w.dc,rc),"candidate");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx&&counters5().vendor==0x8086,"Intel D3D");
 string mode=argv[1];bool image=mode.find("image")!=string::npos;
 bool pbo=image||mode.find("pbo")!=string::npos;
 U buffer=0,tex=0;
 const E t=GL_PIXEL_PACK_BUFFER;
 auto bind=FN(BINDBUFFER,BindBuffer);auto alloc=FN(BUFFERDATA,BufferData);
 auto get=FN(GETBUFFERSUBDATA,GetBufferSubData);
 unsigned char original[192],expect[192],actual[192];memset(original,0xda,sizeof original);
 memcpy(expect,original,sizeof original);memcpy(actual,original,sizeof original);
 if(pbo){
    FN(GENBUFFERS,GenBuffers)(1,&buffer);bind(t,buffer);ok("pack bind");
    I v=0;glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&v);ok("pack binding");require(v==I(buffer),"bound PBO");
    alloc(t,sizeof original,original,GL_STREAM_READ);ok("allocate");
 }
 glPixelStorei(GL_PACK_ROW_LENGTH,5);glPixelStorei(GL_PACK_SKIP_PIXELS,1);glPixelStorei(GL_PACK_SKIP_ROWS,1);
 glPixelStoref(GL_PACK_IMAGE_HEIGHT,4);glPixelStorei(GL_PACK_SKIP_IMAGES,1);
 glPixelStorei(GL_PACK_ALIGNMENT,4);glPixelStorei(GL_PACK_SWAP_BYTES,1);ok("store layout");
 auto state=[&](E pname,I expect){I value=-1;glGetIntegerv(pname,&value);ok("query");require(value==expect,"pixel store state");};
 state(GL_PACK_ROW_LENGTH,5);state(GL_PACK_IMAGE_HEIGHT,4);state(GL_PACK_SWAP_BYTES,1);
 glPixelStorei(GL_PACK_SKIP_ROWS,-1);require(glGetError()==GL_INVALID_VALUE,"negative skip");state(GL_PACK_SKIP_ROWS,1);
 glPixelStorei(GL_PACK_ALIGNMENT,3);require(glGetError()==GL_INVALID_VALUE,"invalid alignment");state(GL_PACK_ALIGNMENT,4);
 if(image){
    glPixelStorei(GL_PACK_ROW_LENGTH,3);
    unsigned char in[32];for(int i=0;i<32;++i)in[i]=i+1;
    glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_3D,tex);
    FN(TEXIMAGE3D,TexImage3D)(GL_TEXTURE_3D,0,GL_RGBA8,2,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,in);ok("image");
    glGetTexImage(GL_TEXTURE_3D,0,GL_RGBA,GL_UNSIGNED_BYTE,reinterpret_cast<void*>(8));ok("texture output");
    for(int z=0;z<2;++z)for(int row=0;row<2;++row)
       memcpy(expect+8+(1+z)*48+12+4+row*12,in+16*z+row*8,8);
 }else{
    glEnable(GL_SCISSOR_TEST);glReadBuffer(GL_NONE);
    for(int i=0;i<6;i++){
        glScissor(i%3+1,i/3+2,1,1);glClearDepth(double(i*4321+1234)/65535.0);glClear(GL_DEPTH_BUFFER_BIT);
        int val=i*4321+1234;int at=8+12+2+(i/3)*12+2*(i%3);
        expect[at]=val>>8;expect[at+1]=val&255;
    }
    glDisable(GL_SCISSOR_TEST);
    glReadPixels(1,2,3,2,GL_DEPTH_COMPONENT,GL_UNSIGNED_SHORT,pbo?reinterpret_cast<void*>(8):actual+8);ok("depth output");
 }
 if(pbo){get(t,0,sizeof actual,actual);ok("read back");}
 for(int i=0;i<192;++i)if(actual[i]!=expect[i]){printf("index=%d got=%u expected=%u\n",i,actual[i],expect[i]);require(false,"layout and untouched bytes");}
 if(pbo){
    auto invalid=[&](size_t offset){glReadPixels(1,2,3,2,GL_DEPTH_COMPONENT,GL_UNSIGNED_SHORT,reinterpret_cast<void*>(offset));
       require(glGetError()==GL_INVALID_OPERATION,"bad PBO destination");};
    invalid(5);invalid(188);invalid(~size_t(1));
    auto ptr=FN(MAPBUFFERRANGE,MapBufferRange)(t,0,192,GL_MAP_READ_BIT);require(ptr,"mapped");
    invalid(0);require(FN(UNMAPBUFFER,UnmapBuffer)(t),"unmap");
    get(t,0,sizeof actual,actual);require(!memcmp(actual,expect,sizeof actual),"failed reads left buffer intact");
    glPixelStorei(GL_PACK_ROW_LENGTH,0);glPixelStorei(GL_PACK_SKIP_PIXELS,0);glPixelStorei(GL_PACK_SKIP_ROWS,0);
    glPixelStorei(GL_PACK_SWAP_BYTES,0);glReadBuffer(GL_BACK);glClearColor(0,1,0,1);glClear(GL_COLOR_BUFFER_BIT);
    glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);ok("offset zero");
    get(t,0,sizeof actual,actual);expect[0]=expect[2]=0;expect[1]=expect[3]=255;
    require(!memcmp(actual,expect,sizeof actual),"offset zero and guards");
    FN(DELETEBUFFERS,DeleteBuffers)(1,&buffer);state(GL_PIXEL_PACK_BUFFER_BINDING,0);
 }
 if(tex)glDeleteTextures(1,&tex);
 ok("end");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS pack116 %s bytes=192\n",argv[1]);
}
