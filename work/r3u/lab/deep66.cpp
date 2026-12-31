#define INCLUDE64
#include "feature63.cpp"
#undef main
int main(){
 SetErrorMode(3);setbuf(stdout,nullptr);Window win;require(wglMakeCurrent(win.dc,win.rc),"context");dx=true;setup();
 U t;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_3D,t);
 glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 U p=program(v4,"#version 150\nuniform sampler3D rawData;uniform int position;out vec4 c;void main(){c=texelFetch(rawData,ivec3(0,0,position),0);}");
 FN(UNIFORM1I,Uniform1i)(location5(p,"rawData"),0);
 const int d=2048;
 FN(UNIFORM1I,Uniform1i)(location5(p,"position"),d-1);
 int bad=0;
 for(int pass=0;pass<96;pass++){
    std::vector<GLubyte> data(d*4),out(data);data[0]=77;data[data.size()-4]=66;
    auto set=FN(TEXIMAGE3D,TexImage3D);
    set(GL_TEXTURE_3D,0,GL_RGBA8,d,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,data.data());ok("store");
    set(GL_TEXTURE_3D,0,GL_RGBA8,1,1,d,0,GL_RGBA,GL_UNSIGNED_BYTE,data.data());ok("store");
    GLubyte val[]={GLubyte(83+pass),64,120,255};
    FN(TEXSUBIMAGE3D,TexSubImage3D)(GL_TEXTURE_3D,0,0,0,d-1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,val);ok("replace");
    memcpy(&data[data.size()-4],val,4);
    glGetTexImage(GL_TEXTURE_3D,0,GL_RGBA,GL_UNSIGNED_BYTE,out.data());ok("read");
    zero4();draw5();GLubyte px[4]={};glReadPixels(20,20,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);ok("shader");
    FN(UNIFORM1I,Uniform1i)(location5(p,"position"),0);
    zero4();draw5();GLubyte first[4]={};glReadPixels(20,20,1,1,GL_RGBA,GL_UNSIGNED_BYTE,first);ok("shader first");
    FN(UNIFORM1I,Uniform1i)(location5(p,"position"),d-1);
    if(memcmp(px,val,4)||out!=data||first[0]!=77){
      printf("readfirst=%d shaderfirst=%d ",out[0],first[0]);
      bad++; printf("pass=%d read=%d shader=%d expected=%d\n",pass,out[out.size()-4],px[0],val[0]);
    }
 }
 printf("failures=%d/96\n",bad);return bad?1:0;
}
