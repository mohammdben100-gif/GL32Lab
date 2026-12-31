#define GL32_APP_TEST
#include "lab/probe5.cpp"
#undef main
#include <algorithm>
#include <array>
using Create96=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
int main(int argc,char**argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window window;
 require(argc==2&&wglMakeCurrent(window.dc,window.rc),"bootstrap");
 require(strstr((const char*)glGetString(GL_VENDOR),"Intel")!=nullptr,"hardware");
 auto create=(Create96)wglGetProcAddress("gl32LabCreateEngineContext");
 bool core=string(argv[1]).find("core")==0;
 int a[]={0x2091,3,0x2092,2,0x9126,core?1:2,0};
 require(create&&wglMakeCurrent(nullptr,nullptr),"creator");
 auto rc=create(window.dc,nullptr,a);
 require(rc&&wglMakeCurrent(window.dc,rc),"candidate");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx&&counters5().vendor==0x8086,"Intel D3D");
 const bool tex=strstr(argv[1],"tex"),pbo=strstr(argv[1],"pbo")||strstr(argv[1],"texpack");
 constexpr I w=17,h=16;
 unsigned char src[w*h*4];
 for(int i=0;i<w*h;i++)for(int j=0;j<4;++j)src[4*i+j]=static_cast<unsigned char>(i*(2*j+1)+j*29);
 U t=0,fb=0,b=0;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,src);ok("init RGBA8");
 if(!tex){
    FN(GENFRAMEBUFFERS,GenFramebuffers)(1,&fb);FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,fb);
    FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t,0);ok("attach");
    require(FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"complete");
 }
 if(pbo){FN(GENBUFFERS,GenBuffers)(1,&b);FN(BINDBUFFER,BindBuffer)(GL_PIXEL_PACK_BUFFER,b);}
 struct Layout{E fmt;const char* indices;};
 const Layout layouts[]={{GL_RGBA,"0123"},{GL_RGB,"012"},{GL_BLUE,"2"},{GL_RG,"01"},{GL_BGR,"210"},{GL_GREEN,"1"},{GL_BGRA,"2103"},{GL_RED,"0"},{GL_ALPHA,"3"}};
 int total=0,errors=0;
 for(E type:{GL_FLOAT,GL_HALF_FLOAT,GL_INT,GL_UNSIGNED_INT,GL_SHORT,GL_UNSIGNED_SHORT,GL_BYTE,GL_UNSIGNED_BYTE}){
    U n=type==GL_BYTE||type==GL_UNSIGNED_BYTE?1:type==GL_HALF_FLOAT||type==GL_SHORT||type==GL_UNSIGNED_SHORT?2:4;
    bool sign=type==GL_INT||type==GL_SHORT||type==GL_BYTE;
    for(auto l:layouts){
       int stride=int(strlen(l.indices))*n;
       int pitch=((w+(pbo?3:0))*stride+7)&~7;
       int base=pbo?16:9;
       glPixelStorei(GL_PACK_ALIGNMENT,8);glPixelStorei(GL_PACK_ROW_LENGTH,pbo?w+3:0);
       glPixelStorei(GL_PACK_SKIP_ROWS,pbo);glPixelStorei(GL_PACK_SKIP_PIXELS,pbo?2:0);glPixelStorei(GL_PACK_SWAP_BYTES,pbo);
       std::vector<unsigned char> got((h+2)*pitch+64,0xa5),expected=got;
       if(pbo)FN(BUFFERDATA,BufferData)(GL_PIXEL_PACK_BUFFER,got.size(),got.data(),GL_STREAM_READ);
       ok("pack init");
       auto ptr=pbo?(void*)uintptr_t(base):got.data()+base;
       if(tex)glGetTexImage(GL_TEXTURE_2D,0,l.fmt,type,ptr);else glReadPixels(0,0,w,h,l.fmt,type,ptr);
       E err=glGetError();++total;
       if(err){if(++errors<=3)printf("FAIL fmt=%04x type=%04x err=%04x\n",l.fmt,type,err);continue;}
       if(pbo)FN(GETBUFFERSUBDATA,GetBufferSubData)(GL_PIXEL_PACK_BUFFER,0,got.size(),got.data());
       ok("retrieve");
       for(int y=0;y<h;++y)for(int x=0;x<w;++x)for(int k=0;l.indices[k];++k){
           U value=src[4*(y*w+x)+l.indices[k]-'0'];
           U v=0;
           if(type==GL_FLOAT){float f=float(value/255.0);memcpy(&v,&f,4);}
           else if(type==GL_HALF_FLOAT){
              if(value){int e=0;double f=std::frexp(value/255.0,&e);v=((e+13)<<10)+U(std::lround(2048*f));}
           }else{
              uint64_t exact=uint64_t(value)*(((1ull<<(8*n))-1)/255);
              v=U(sign?exact/2:exact);
           }
           auto dst=expected.data()+base+(y+pbo)*pitch+(x+2*pbo)*stride+k*n;
           memcpy(dst,&v,n);if(pbo)std::reverse(dst,dst+n);
       }
       if(got!=expected){auto i=std::mismatch(got.begin(),got.end(),expected.begin()).first-got.begin();
          if(++errors<=3)printf("FAIL fmt=%04x type=%04x byte=%u got=%u expected=%u\n",l.fmt,type,unsigned(i),got[i],expected[i]);}
    }
 }
 if(b)FN(DELETEBUFFERS,DeleteBuffers)(1,&b);
 if(fb)FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&fb);
 glDeleteTextures(1,&t);ok("delete");
 require(wglMakeCurrent(window.dc,window.rc)&&wglDeleteContext(rc),"cleanup");
 printf("color132 %s conversions=%d errors=%d\n",argv[1],total,errors);
 require(total==72&&!errors,"color output");puts("PASS color132");
}
