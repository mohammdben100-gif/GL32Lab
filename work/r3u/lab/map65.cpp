#include "window.hpp"
int main(){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;require(wglMakeCurrent(w.dc,w.rc),"activate");
 GLuint src[]={0,0x10000000,0x80000000,~0u},u[4]={};float f[4]={};
 glPixelMapuiv(GL_PIXEL_MAP_G_TO_G,4,src);
 glGetPixelMapfv(GL_PIXEL_MAP_G_TO_G,f);glGetPixelMapuiv(GL_PIXEL_MAP_G_TO_G,u);
 for(int i=0;i<4;i++)printf("value=%u float=%.11g uint=%u\n",src[i],f[i],u[i]);
 bool ok=u[0]==0&&u[3]==~0u&&f[0]==0&&f[3]==1;
 float src2[]={0,.0625f,.5f,1};
 glPixelMapfv(GL_PIXEL_MAP_G_TO_G,4,src2);glGetPixelMapuiv(GL_PIXEL_MAP_G_TO_G,u);
 for(int i=0;i<4;i++)printf("input=%.11g uint=%u\n",src2[i],u[i]);
 require(!glGetError()&&u[0]==0&&u[3]==~0u&&ok,"endpoints");
 puts("PASS map65");return 0;
}
