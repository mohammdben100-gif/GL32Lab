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
 string mode=string(argv[1]).substr(string(argv[1]).find('-')+1);
 E fb=GL_FRAMEBUFFER,rb=GL_RENDERBUFFER,col=GL_COLOR_ATTACHMENT0;
 auto fr=FN(FRAMEBUFFERRENDERBUFFER,FramebufferRenderbuffer);auto br=FN(BINDRENDERBUFFER,BindRenderbuffer);auto bf=FN(BINDFRAMEBUFFER,BindFramebuffer);
 auto storage=FN(RENDERBUFFERSTORAGE,RenderbufferStorage);auto param=FN(GETRENDERBUFFERPARAMETERIV,GetRenderbufferParameteriv);
 auto ir=FN(ISRENDERBUFFER,IsRenderbuffer);auto iff=FN(ISFRAMEBUFFER,IsFramebuffer);
 auto status=FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus);
 auto read=FN(GETFRAMEBUFFERATTACHMENTPARAMETERIV,GetFramebufferAttachmentParameteriv);
 int checks=0,pixels=0;
 auto check=[&](bool v,const char* key){require(v,key);++checks;};
 auto error=[&](E e){E v=glGetError();if(e!=v)printf("error=%04x expect=%04x\n",v,e);check(v==e&&glGetError()==0,"error");};
 auto size=[&](E key,I want){I out[2]={-7,9};param(rb,key,out);ok("param");if(out[0]!=want)printf("param=%x value=%d expected=%d\n",key,out[0],want);check(out[0]==want&&out[1]==9,"size");};
 auto attr=[&](E key,U value){I out[2]={-1,7};read(fb,col,key,out);ok("attachment");check(U(out[0])==value&&out[1]==7,"attachment guard");};
 auto state=[&](E want){E got=status(fb);if(got!=want)printf("status=%x expect=%x\n",got,want);check(got==want,"status");ok("complete");};
 U f[2],b;
 FN(GENFRAMEBUFFERS,GenFramebuffers)(2,f);FN(GENRENDERBUFFERS,GenRenderbuffers)(1,&b);
 check(!iff(f[0])&&!ir(b)&&!ir(0)&&!iff(0),"reserved only");
 bf(fb,f[0]);br(rb,b);check(iff(f[0])&&ir(b)&&!glIsTexture(b),"created");
 state(GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT);
 auto clear=[&](int code){glClearColor(code==1,code==2,code==3,1);glClear(GL_COLOR_BUFFER_BIT);ok("clear");};
 auto expect=[&](int x,int y,int code){pixel(x,y,code==1?255:0,code==2?255:0,code==3?255:0);++pixels;};
 auto ready=[&]{state(GL_FRAMEBUFFER_COMPLETE);attr(GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE,rb);attr(GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,b);};
 if(mode=="init"){
    size(GL_RENDERBUFFER_WIDTH,0);size(GL_RENDERBUFFER_HEIGHT,0);size(GL_RENDERBUFFER_INTERNAL_FORMAT,GL_RGBA);
    size(GL_RENDERBUFFER_SAMPLES,0);size(GL_RENDERBUFFER_RED_SIZE,0);
    fr(fb,col,rb,b);ok("unallocated");state(GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT);
    attr(GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE,rb);attr(GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,b);
    storage(rb,GL_RGBA8,8,4);ready();clear(1);expect(3,2,1);
 }else if(mode=="line"||mode=="volume"){
    bool line=mode=="line";E t=line?GL_TEXTURE_1D:GL_TEXTURE_3D;
    U image;glGenTextures(1,&image);glBindTexture(t,image);unsigned char bytes[8*4*3*4]={};
    if(line)glTexImage1D(t,0,GL_RGBA8,8,0,GL_RGBA,GL_UNSIGNED_BYTE,bytes);
    else FN(TEXIMAGE3D,TexImage3D)(t,0,GL_RGBA8,8,4,3,0,GL_RGBA,GL_UNSIGNED_BYTE,bytes);
    ok("store");
    for(int j=0;j<(line?1:3);j++){
        if(line)FN(FRAMEBUFFERTEXTURE1D,FramebufferTexture1D)(fb,col,t,image,0);
        else FN(FRAMEBUFFERTEXTURE3D,FramebufferTexture3D)(fb,col,t,image,0,j);
        ok("attach slice");state(GL_FRAMEBUFFER_COMPLETE);
        attr(GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE,GL_TEXTURE);attr(GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,image);
        if(!line)attr(GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LAYER,j);
        clear(j+1);expect(6,line?0:2,j+1);
    }
    glGetTexImage(t,0,GL_RGBA,GL_UNSIGNED_BYTE,bytes);ok("get");
    for(int j=0;j<(line?8:96);j++){for(int k=0;k<4;k++)check(bytes[4*j+k]==(k==3||k==j/32?255:0),"slice data");++pixels;}
    glDeleteTextures(1,&image);state(GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT);
 }else{
    storage(rb,GL_RGBA8,8,4);fr(fb,col,rb,b);ok("attach");ready();clear(1);expect(0,0,1);
    if(mode=="names"){
        glDeleteTextures(1,&b);ok("other namespace");
        check(ir(b)&&!glIsTexture(b),"different namespaces");ready();expect(4,3,1);
    }else if(mode=="zero"){
        for(int w:{0,8}){
            int h=w?0:4;storage(rb,GL_RGBA8,w,h);ok("zero extent");
            size(GL_RENDERBUFFER_WIDTH,w);size(GL_RENDERBUFFER_HEIGHT,h);size(GL_RENDERBUFFER_INTERNAL_FORMAT,GL_RGBA8);
            state(GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT);attr(GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,b);
            glClear(GL_COLOR_BUFFER_BIT);error(GL_INVALID_FRAMEBUFFER_OPERATION);
            storage(rb,GL_RGBA8,9,5);ready();clear(3);expect(8,4,3);
        }
    }else if(mode=="replace"){
        bf(fb,f[1]);fr(fb,col,rb,b);ready();expect(3,2,1);
        storage(rb,GL_RGBA8,12,7);ready();clear(3);bf(fb,f[0]);ready();expect(11,6,3);
        storage(rb,GL_RGBA8,-1,9);error(GL_INVALID_VALUE);size(GL_RENDERBUFFER_WIDTH,12);
        expect(11,6,3);bf(fb,f[1]);fr(fb,col,rb,0);state(GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT);bf(fb,f[0]);
    }else{
        glEnable(GL_SCISSOR_TEST);glScissor(0,0,8,2);clear(2);glDisable(GL_SCISSOR_TEST);
        expect(4,0,2);expect(4,3,1);
        bool one=mode=="copy1",three=mode=="copy3",gen=mode=="mips";
        E t=one?GL_TEXTURE_1D:three?GL_TEXTURE_3D:GL_TEXTURE_2D;
        unsigned char bytes[8*4*3*4+4]={};U image;glGenTextures(1,&image);glBindTexture(t,image);
        if(one)glCopyTexImage1D(t,0,GL_RGBA8,0,3,8,0);
        else if(three)FN(TEXIMAGE3D,TexImage3D)(t,0,GL_RGBA8,8,4,3,0,GL_RGBA,GL_UNSIGNED_BYTE,bytes);
        else glCopyTexImage2D(t,0,GL_RGBA8,0,0,8,4,0);
        ok("copy full");
        if(one)glCopyTexSubImage1D(t,0,2,1,0,3);
        else if(three)FN(COPYTEXSUBIMAGE3D,CopyTexSubImage3D)(t,0,0,0,1,0,0,8,4);
        else if(!gen)glCopyTexSubImage2D(t,0,1,2,0,0,3,1);
        else FN(GENERATEMIPMAP,GenerateMipmap)(t);
        ok("partial copy or mips");int length=one?8:three?96:gen?8:32;
        bytes[4*length]=91;glGetTexImage(t,gen?1:0,GL_RGBA,GL_UNSIGNED_BYTE,bytes);ok("read back");
        check(bytes[4*length]==91,"pack guard");
        for(int j=0;j<length;j++){
            bool blank=three&&j/32!=1;
            bool green=one?(j>=2&&j<=4):gen?j<4:j%32<16||(!three&&j>=17&&j<=19);
            for(int k=0;k<4;k++)check(bytes[j*4+k]==(!blank&&(k==3||k==int(green))?255:0),"texel");++pixels;
        }
        glDeleteTextures(1,&image);
    }
 }
 FN(DELETERENDERBUFFERS,DeleteRenderbuffers)(1,&b);check(!ir(b),"delete");
 I id=-1;glGetIntegerv(GL_RENDERBUFFER_BINDING,&id);check(id==0,"rb released");
 state(GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT);
 FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(2,f);check(!iff(f[0])&&!iff(f[1]),"fb released");
 glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&id);check(id==0,"draw released");glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&id);check(id==0,"read released");
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS targets171 %s checks=%d pixels=%d\n",argv[1],checks,pixels);
}
