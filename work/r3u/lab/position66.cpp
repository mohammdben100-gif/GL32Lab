#define INCLUDE64
#include "feature63.cpp"
#undef main
int main(){
 SetErrorMode(3);setbuf(stdout,nullptr);Window win;require(wglMakeCurrent(win.dc,win.rc),"context");dx=true;setup();
 U t;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_3D,t);
 glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 U p=program(v4,"#version 150\nuniform sampler3D rawData;uniform int position;out vec4 c;void main(){c=texelFetch(rawData,ivec3(0,0,position),0);}");
 FN(UNIFORM1I,Uniform1i)(location5(p,"rawData"),0);
 for(int d:{512,513,1024,2048}){
    std::vector<GLubyte> data(d*4,0);
    data[0]=77;data[data.size()-4]=66;
    FN(TEXIMAGE3D,TexImage3D)(GL_TEXTURE_3D,0,GL_RGBA8,1,1,d,0,GL_RGBA,GL_UNSIGNED_BYTE,data.data());ok("store");
    for(int pass=0;pass<2;++pass){
    if(pass){
        GLubyte val[]={83,64,120,255};
        FN(TEXSUBIMAGE3D,TexSubImage3D)(GL_TEXTURE_3D,0,0,0,d-1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,val);data[data.size()-4]=83;
    }
    for(int idx:{0,d-1}){
       FN(UNIFORM1I,Uniform1i)(location5(p,"position"),idx);
       zero4();draw5();GLubyte px[4]={};glReadPixels(20,20,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);ok("shader");
       printf("d=%d index=%d gpu=%u expected=%u\n",d,idx,px[0],data[idx*4]);
    }
    }
 }
 return 0;
}
