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
 bool core=string(argv[1])=="core";
 int a[]={0x2091,3,0x2092,2,0x9126,core?1:2,0};
 require(create&&wglMakeCurrent(nullptr,nullptr),"creator");
 auto rc=create(w.dc,nullptr,a);
 require(rc&&wglMakeCurrent(w.dc,rc),"candidate");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx&&counters5().vendor==0x8086,"Intel D3D");
 unsigned checks=0,errors=0;
 auto check=[&](const char* op,E key,E expected,bool value=true){
    E err=glGetError();++checks;
    if(err!=expected||!value){++errors;printf("%s %04x error=%04x wanted=%04x data_ok=%d\n",op,key,err,expected,int(value));}
 };
 PIXELFORMATDESCRIPTOR d={};
 HDC dc=wglGetCurrentDC();int pf=GetPixelFormat(dc);
 require(dc==w.dc&&pf&&DescribePixelFormat(dc,pf,sizeof(d),&d)&&!!(d.dwFlags&PFD_DOUBLEBUFFER)&&!(d.dwFlags&PFD_STEREO),"pixel format");
 printf("pf=%d rgba=%d,%d,%d,%d z=%d s=%d\n",pf,d.cRedBits,d.cGreenBits,d.cBlueBits,d.cAlphaBits,d.cDepthBits,d.cStencilBits);
 auto get=FN(GETFRAMEBUFFERATTACHMENTPARAMETERIV,GetFramebufferAttachmentParameteriv);
 auto bind=FN(BINDFRAMEBUFFER,BindFramebuffer);
 auto tex=FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D);
 auto rb=FN(FRAMEBUFFERRENDERBUFFER,FramebufferRenderbuffer);
 auto query=[&](E target,E attachment,E key,I expected,E error=0){
    I data[]={18,-91,72};get(target,attachment,key,data+1);
    check("attachment",key,error,data[0]==18&&data[2]==72&&data[1]==(error?-91:expected));
 };
 auto bits=[&](E k,I expected){I v=-77;glGetIntegerv(k,&v);check("bits",k,core?GL_INVALID_ENUM:0,v==(core?-77:expected));};
 const E obj=GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE,name=GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,red=GL_FRAMEBUFFER_ATTACHMENT_RED_SIZE,
    dep=GL_FRAMEBUFFER_ATTACHMENT_DEPTH_SIZE,st=GL_FRAMEBUFFER_ATTACHMENT_STENCIL_SIZE,typ=GL_FRAMEBUFFER_ATTACHMENT_COMPONENT_TYPE,
    enc=GL_FRAMEBUFFER_ATTACHMENT_COLOR_ENCODING,lvl=GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL,fb=GL_FRAMEBUFFER,ca=GL_COLOR_ATTACHMENT0;
 for(E t:{GL_READ_FRAMEBUFFER,GL_DRAW_FRAMEBUFFER,GL_FRAMEBUFFER}){
   for(E a:{GL_FRONT_LEFT,GL_BACK_LEFT}){
     query(t,a,obj,GL_FRAMEBUFFER_DEFAULT);query(t,a,typ,GL_UNSIGNED_NORMALIZED);query(t,a,enc,GL_LINEAR);
     query(t,a,red,d.cRedBits);query(t,a,red+1,d.cGreenBits);query(t,a,red+2,d.cBlueBits);query(t,a,red+3,d.cAlphaBits);
     query(t,a,dep,0);query(t,a,st,0);query(t,a,name,0,GL_INVALID_ENUM);
   }
   query(t,GL_DEPTH,obj,GL_FRAMEBUFFER_DEFAULT);query(t,GL_DEPTH,dep,d.cDepthBits);query(t,GL_DEPTH,typ,GL_UNSIGNED_NORMALIZED);
   query(t,GL_STENCIL,st,d.cStencilBits);query(t,GL_STENCIL,red,0);
   for(E a:{GL_FRONT_RIGHT,GL_BACK_RIGHT}){query(t,a,obj,GL_NONE);query(t,a,name,0);query(t,a,red,0,GL_INVALID_OPERATION);}
   query(t,ca,obj,0,GL_INVALID_ENUM);query(t,GL_BACK,obj,0,GL_INVALID_ENUM);
 }
 bits(GL_RED_BITS,d.cRedBits);bits(GL_GREEN_BITS,d.cGreenBits);bits(GL_BLUE_BITS,d.cBlueBits);bits(GL_ALPHA_BITS,d.cAlphaBits);
 bits(GL_DEPTH_BITS,d.cDepthBits);bits(GL_STENCIL_BITS,d.cStencilBits);
 glClearColor(1,0,1,1);glClear(GL_COLOR_BUFFER_BIT);
 U frame=0,image=0,buffer=0;FN(GENFRAMEBUFFERS,GenFramebuffers)(1,&frame);bind(GL_DRAW_FRAMEBUFFER,frame);
 query(fb,ca,obj,GL_NONE);query(fb,ca,name,0);query(fb,ca,lvl,0,GL_INVALID_OPERATION);
 query(fb,GL_DEPTH_ATTACHMENT,dep,0,GL_INVALID_OPERATION);query(fb,GL_BACK_LEFT,obj,0,GL_INVALID_ENUM);
 query(GL_READ_FRAMEBUFFER,GL_BACK_LEFT,red,d.cRedBits);bits(GL_DEPTH_BITS,0);bits(GL_GREEN_BITS,0);
 glGenTextures(1,&image);glBindTexture(GL_TEXTURE_2D,image);
 for(auto format:{GL_RGBA8,GL_RGBA32F,GL_RGBA32UI,GL_RGB16I}){
    bool integer=format==GL_RGBA32UI||format==GL_RGB16I;
    int size=format==GL_RGBA8?8:format==GL_RGB16I?16:32;
    glTexImage2D(GL_TEXTURE_2D,0,format,4,4,0,integer?GL_RGBA_INTEGER:GL_RGBA,integer?GL_UNSIGNED_INT:format==GL_RGBA8?GL_UNSIGNED_BYTE:GL_FLOAT,nullptr);
    tex(fb,ca,GL_TEXTURE_2D,image,0);check("allocation",format,0);
    query(fb,ca,obj,GL_TEXTURE);query(fb,ca,name,image);query(fb,ca,red,size);query(fb,ca,red+3,format==GL_RGB16I?0:size);
    query(fb,ca,typ,format==GL_RGBA8?GL_UNSIGNED_NORMALIZED:format==GL_RGBA32F?GL_FLOAT:format==GL_RGB16I?GL_INT:GL_UNSIGNED_INT);
    query(fb,ca,GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_CUBE_MAP_FACE,0);query(fb,ca,lvl,0);query(fb,ca,enc,GL_LINEAR);
    bits(GL_RED_BITS,size);bits(GL_ALPHA_BITS,format==GL_RGB16I?0:size);
    tex(fb,ca,GL_TEXTURE_2D,0,0);
 }
 auto storage=FN(RENDERBUFFERSTORAGE,RenderbufferStorage);
 auto br=FN(BINDRENDERBUFFER,BindRenderbuffer);
 auto gr=FN(GETRENDERBUFFERPARAMETERIV,GetRenderbufferParameteriv);
 FN(GENRENDERBUFFERS,GenRenderbuffers)(1,&buffer);br(GL_RENDERBUFFER,buffer);
 for(auto format:{GL_RGBA8,GL_RGBA32F,GL_DEPTH24_STENCIL8}){
    bool ds=format==GL_DEPTH24_STENCIL8;
    storage(GL_RENDERBUFFER,format,4,4);E a=ds?GL_DEPTH_STENCIL_ATTACHMENT:GL_COLOR_ATTACHMENT3;
    rb(fb,a,GL_RENDERBUFFER,buffer);check("rbo",format,0);
    query(fb,a,obj,GL_RENDERBUFFER);query(fb,a,name,buffer);query(fb,a,lvl,0,GL_INVALID_ENUM);
    query(fb,a,red,ds?0:format==GL_RGBA8?8:32);query(fb,a,dep,ds?24:0);query(fb,a,st,ds?8:0);
    if(ds){bits(GL_DEPTH_BITS,24);bits(GL_STENCIL_BITS,8);query(fb,GL_DEPTH_ATTACHMENT,dep,24);query(fb,GL_STENCIL_ATTACHMENT,st,8);}
    I v=-1;gr(GL_RENDERBUFFER,GL_RENDERBUFFER_INTERNAL_FORMAT,&v);check("storage",format,0,v==format);
    gr(GL_TEXTURE_2D,GL_RENDERBUFFER_WIDTH,&v);check("target",format,GL_INVALID_ENUM,v==format);
    rb(fb,a,GL_RENDERBUFFER,0);
 }
 unsigned char rgba[4]={};glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
 check("pixel",0,0,rgba[0]==255&&rgba[1]==0&&rgba[2]==255&&rgba[3]==255);
 bind(fb,0);glDeleteTextures(1,&image);FN(DELETERENDERBUFFERS,DeleteRenderbuffers)(1,&buffer);
 FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&frame);check("release",0,0);

 require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("surface107 %s checks=%u errors=%u\n",argv[1],checks,errors);
 require(!errors,"profile semantics");
 printf("PASS surface107 %s\n",argv[1]);
}
