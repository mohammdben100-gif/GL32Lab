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
 const bool host=strstr(argv[1],"client"),zero=strstr(argv[1],"zero"),staged=strstr(argv[1],"staged"),guard=strstr(argv[1],"guard");
 auto bind=FN(BINDBUFFER,BindBuffer);auto allocate=FN(BUFFERDATA,BufferData);auto sub=FN(BUFFERSUBDATA,BufferSubData);
 E target=GL_PIXEL_UNPACK_BUFFER;
 U b=0;
 if(!host){
   FN(GENBUFFERS,GenBuffers)(1,&b);bind(target,b);ok("bind unpack");
   I active=-1;glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,&active);ok("unpack binding");require(U(active)==b,"name");
 }
 unsigned checks=0;
 auto expect=[&](E code,const char* test){E e=glGetError();if(e!=code)printf("error=%x wanted=%x at %s\n",e,code,test);require(e==code,test);++checks;};
 U words[96]={};for(U i=0;i<96;++i)words[i]=0x80000001u+i*0x10203u;
 auto tex3=FN(TEXIMAGE3D,TexImage3D);auto sub3=FN(TEXSUBIMAGE3D,TexSubImage3D);
 for(E t:{GL_TEXTURE_1D,GL_TEXTURE_2D,GL_TEXTURE_3D,GL_TEXTURE_2D_ARRAY}){
    int h=t==GL_TEXTURE_1D?1:2,d=t==GL_TEXTURE_3D||t==GL_TEXTURE_2D_ARRAY?2:1;
    U id=0;glGenTextures(1,&id);glBindTexture(t,id);ok("bind");
    auto put=[&](const void* p,bool part){
        E fmt=GL_RED_INTEGER,k=GL_UNSIGNED_INT;
        if(t==GL_TEXTURE_1D){
            if(part)glTexSubImage1D(t,0,0,3,fmt,k,p);else glTexImage1D(t,0,GL_R32UI,3,0,fmt,k,p);
        }else if(t==GL_TEXTURE_2D){
            if(part)glTexSubImage2D(t,0,0,0,3,h,fmt,k,p);else glTexImage2D(t,0,GL_R32UI,3,h,0,fmt,k,p);
        }else{
            if(part)sub3(t,0,0,0,0,3,h,d,fmt,k,p);else tex3(t,0,GL_R32UI,3,h,d,0,fmt,k,p);
        }
    };
    int base=zero?0:2;
    glPixelStorei(GL_UNPACK_ALIGNMENT,8);glPixelStorei(GL_UNPACK_ROW_LENGTH,5);
    glPixelStorei(GL_UNPACK_IMAGE_HEIGHT,4);glPixelStorei(GL_UNPACK_SKIP_IMAGES,1);
    glPixelStorei(GL_UNPACK_SKIP_ROWS,1);glPixelStorei(GL_UNPACK_SKIP_PIXELS,1);
    expect(0,"store");
    auto get=[&](E key,int expected){I value=-1;glGetIntegerv(key,&value);require(value==expected,"store query");expect(0,"query");};
    get(GL_UNPACK_ROW_LENGTH,5);get(GL_UNPACK_IMAGE_HEIGHT,4);get(GL_UNPACK_SKIP_ROWS,1);
    glPixelStorei(GL_UNPACK_SKIP_ROWS,-1);expect(GL_INVALID_VALUE,"negative");get(GL_UNPACK_SKIP_ROWS,1);
    const int start=base+1+6+(d==2?24:0);
    int size=4*(start+(d-1)*24+(h-1)*6+3);
    auto ptr=host?(void*)(words+base):(void*)uintptr_t(4*base);
    auto store=[&](int n){
       if(!host){E on=staged?GL_COPY_WRITE_BUFFER:target;bind(on,b);allocate(on,n,words,GL_STREAM_DRAW);ok("buffer");}
    };
    auto verify=[&](bool swap){
       U got[14]={};got[0]=got[1+3*h*d]=0xdeadbeef;
       glGetTexImage(t,0,GL_RED_INTEGER,GL_UNSIGNED_INT,got+1);expect(0,"read");
       require(got[0]==0xdeadbeef&&got[1+3*h*d]==0xdeadbeef,"canaries");
       for(int z=0;z<d;++z)for(int y=0;y<h;++y)for(int x=0;x<3;++x){
          U want=words[start+z*24+y*6+x];if(swap)want=__builtin_bswap32(want);
          U v=got[1+z*3*h+y*3+x];if(v!=want)printf("target=%x got=%x want=%x x=%d y=%d z=%d\n",t,v,want,x,y,z);
          require(v==want,"texel");++checks;
       }
    };
    store(size);glPixelStorei(GL_UNPACK_SWAP_BYTES,0);put(ptr,false);expect(0,"image");verify(false);
    if(guard){
        store(size-1);put(ptr,true);expect(GL_INVALID_OPERATION,"short");verify(false);
        store(size);put((void*)1,false);expect(GL_INVALID_OPERATION,"unaligned");verify(false);
        auto map=FN(MAPBUFFERRANGE,MapBufferRange)(target,0,size,GL_MAP_READ_BIT);require(map,"mapped");
        put(ptr,false);expect(GL_INVALID_OPERATION,"mapped source");
        require(FN(UNMAPBUFFER,UnmapBuffer)(target),"unmap");verify(false);
        glPixelStorei(GL_UNPACK_SKIP_PIXELS,0x7fffffff);put(ptr,true);expect(GL_INVALID_OPERATION,"overflow");
        glPixelStorei(GL_UNPACK_SKIP_PIXELS,1);
    }
    words[start]^=0xa02489ef;
    if(!host)sub(target,4*start,4,words+start);ok("change");
    glPixelStorei(GL_UNPACK_SWAP_BYTES,1);put(ptr,true);expect(0,"subimage");verify(true);
    glDeleteTextures(1,&id);ok("release");
 }
 if(b)FN(DELETEBUFFERS,DeleteBuffers)(1,&b);
 I id=-1;glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,&id);require(id==0,"binding after deletion");ok("cleanup");
 require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS unpack140 %s checks=%u\n",argv[1],checks);
}
