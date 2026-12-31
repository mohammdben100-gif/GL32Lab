#define GL32_APP_TEST
#include "probe5.cpp"
#undef main
int main(int argc,char**argv){
    SetErrorMode(3);setbuf(stdout,nullptr);Window w;
    require(wglMakeCurrent(w.dc,w.rc),"context");dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"D3D11");setup();
    string mode=argc>1?argv[1]:"color";
    glViewport(29,28,18,20);
    if(mode=="color"){
        glClearColor(1,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
        glEnable(GL_SCISSOR_TEST);glScissor(9,14,7,7);
        glClearColor(0,1,0,1);glClear(GL_COLOR_BUFFER_BIT);ok("clear clipped color");
        pixel(11,19,0,255,0);pixel(18,19,255,0,0);pixel(11,76,255,0,0);
        glScissor(-9,-5,13,10);glColorMask(0,0,1,1);
        float c[]={0,0,1,1};FN(CLEARBUFFERFV,ClearBufferfv)(GL_COLOR,0,c);
        ok("masked clear clipped");pixel(3,4,255,0,255);pixel(4,5,255,0,0);
        glScissor(1,1,0,0);glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);pixel(3,4,255,0,255);
        glColorMask(1,1,1,1);glDisable(GL_SCISSOR_TEST);
        I v[4]={};glGetIntegerv(GL_VIEWPORT,v);require(v[0]==29&&v[3]==20,"viewport preserved");
        U p=program(v4,"#version 150 core\nout vec4 c;void main(){c=vec4(0.0,0.0,1.0,1.0);}");
        draw5();pixel(34,34,0,0,255);pixel(10,10,255,0,0);drop(p);
    }else{
        glClearDepth(.75);glClearStencil(0xa5);glClear(GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);ok("DS setup");
        auto inspect=[](int x,int y,unsigned z,unsigned s){
            GLuint bits=0;glReadPixels(x,y,1,1,GL_DEPTH_STENCIL,GL_UNSIGNED_INT_24_8,&bits);ok("read depth and stencil");
            printf("(%d,%d) got=%08x expected depth=%06x stencil=%02x\n",x,y,bits,z,s);
            require((bits&255)==s&&(bits>>8)+1>=z&&(bits>>8)<=z+1,"depth stencil values");
        };
        inspect(16,29,0xbfffff,0xa5);
        glEnable(GL_SCISSOR_TEST);glScissor(12,25,11,14);
        glClearDepth(.25);glClearStencil(0x3c);glStencilMask(15);
        glClear(GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);ok("clear depth stencil scissor");
        inspect(16,29,0x400000,0xac);inspect(11,29,0xbfffff,0xa5);inspect(16,39,0xbfffff,0xa5);
        glDepthMask(0);glStencilMask(240);glClearDepth(0);
        glClear(GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);ok("second masked clear");inspect(16,29,0x400000,0x3c);
    }
    ok("cleanup");printf("PASS %s\n",mode.c_str());
}
