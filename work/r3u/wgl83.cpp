#include "lab/window.hpp"
#include <vector>
#include <string>
#include <cstring>
using New83=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
using List83=const char*(WINAPI*)(HDC);
using Global83=const char*(WINAPI*)();
int main(int argc,char** argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;require(argc==2&&wglMakeCurrent(w.dc,w.rc),"initial");
 auto make=(New83)wglGetProcAddress("wglCreateContextAttribsARB");
 auto query=(List83)wglGetProcAddress("wglGetExtensionsStringARB");
 auto global=(Global83)wglGetProcAddress("wglGetExtensionsStringEXT");
 require(make,"public creator");
 std::string k=argv[1];
 if(k=="names"){
    for(int j=0;j<2;++j){
        const char* text=j?(global?global():nullptr):(query?query(w.dc):nullptr);
        if(!text&&j)continue;
        require(text,"extensions");std::string names=std::string(" ")+text+" ";
        for(auto e:{" WGL_ARB_create_context "," WGL_ARB_create_context_profile "}){
            size_t pos=names.find(e);printf("api=%d name=%s present=%d\n",j,e,pos!=std::string::npos);
            require(pos!=std::string::npos&&names.find(e,pos+1)==std::string::npos,"exact extension once");
        }
    }
 }else if(k=="invalid"){
    int vals[][7]={{0x2091,2,0x2092,2,0},{0x2091,1,0x2092,6,0},{0x2094,2,0},{0x2091,3,0x2092,2,0x9126,0},{0x2091,3,0x2092,2,0x9126,3},{0x2091,3,0x2092,2,0x9126,1},{0x2091,3,0x2092,2,0x9126,2},{0x2093,0,0xDADA,1,0},{0x2091,2,0x2092,1,0x2094,1}};
    DWORD err[]={0x2095,0x2095,0x2095,0x2096,0x2096,0x2095,0x2095,ERROR_INVALID_PARAMETER,ERROR_INVALID_PIXEL_FORMAT};
    for(size_t i=0;i<9;i++){
        SetLastError(0);auto h=make(w.dc,0,vals[i]);auto e=GetLastError();
        printf("case=%u wanted=%lx error=%lx\n",unsigned(i),err[i],e);
        require(!h&&e==err[i]&&wglGetCurrentContext()==w.rc,"attribute rejection");
    }
 }else if(k=="deleted"){
    auto h=make(w.dc,nullptr,nullptr);require(h&&wglDeleteContext(h),"create and release");
    auto r=make(w.dc,h,nullptr);auto e=GetLastError();printf("invalid share returned=%d error=%lx\n",!!r,e);
    require(!r&&e==ERROR_INVALID_OPERATION&&wglGetCurrentContext()==w.rc,"deleted share handle");
 }else{
    bool detached=k=="detached";bool share=k=="share";
    GLuint tex=0;unsigned char value[]={4,19,65,255};
    if(share){glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,value);glFinish();require(glGetError()==0,"producer upload");}
    if(detached)require(wglMakeCurrent(nullptr,nullptr),"detach");
    for(int m=0;m<8;m++){
        int ma=m<6?1:2,mi=m<6?m:m-6;
        std::vector<int> a;
        if(k=="length")for(int i=0;i<257;i++){a.push_back(0x2091);a.push_back(9);}
        if(k=="layer")a={0x2093,9,0x2093,0};
        a.insert(a.end(),{0x2091,ma,0x2092,mi,0x9126,7,0});
        HGLRC prev=wglGetCurrentContext();auto rc=make(w.dc,share?w.rc:nullptr,a.data());auto code=GetLastError();
        printf("version=%d.%d created=%d error=%lx\n",ma,mi,!!rc,code);
        require(rc&&wglGetCurrentContext()==prev,"valid request and preserve");
        require(wglMakeCurrent(w.dc,rc),"activate");
        auto version=(const char*)glGetString(GL_VERSION);require(version&&!strncmp(version,"2.1",3),"honest driver version");
        if(share){
            require(glIsTexture(tex),"created sharing");glBindTexture(GL_TEXTURE_2D,tex);
            unsigned char v[4]={};glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,v);require(!memcmp(value,v,4),"shared pixel");
        }
        glClearColor(0,0,1,1);glClear(GL_COLOR_BUFFER_BIT);
        unsigned char pix[4]={};glReadPixels(3,4,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pix);
        require(pix[0]==0&&pix[1]==0&&pix[2]==255&&!glGetError(),"real render");
        require(wglMakeCurrent(prev?w.dc:nullptr,prev)&&wglDeleteContext(rc),"restore+delete");
    }
    if(share)glDeleteTextures(1,&tex);
    if(detached)require(wglMakeCurrent(w.dc,w.rc),"reattach");
 }
 printf("PASS wgl83 %s\n",k.c_str());
}
