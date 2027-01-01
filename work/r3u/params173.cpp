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
 int checks=0,pixels=0;
 auto check=[&](bool v,const char* key){if(!v)printf("check=%d key=%s\n",checks,key);require(v,key);++checks;};
 auto error=[&](E e){E v=glGetError();if(e!=v)printf("error=%04x expect=%04x\n",v,e);check(v==e&&glGetError()==0,"error");};
 const E border=GL_TEXTURE_BORDER_COLOR,lo=GL_TEXTURE_MIN_LOD,hi=GL_TEXTURE_MAX_LOD,bias=GL_TEXTURE_LOD_BIAS,base=GL_TEXTURE_BASE_LEVEL,last=GL_TEXTURE_MAX_LEVEL;
 if(mode=="color"||mode=="normalize"||mode=="limits"||mode=="guards"||mode=="enum"){
    for(E t:{GL_TEXTURE_1D,GL_TEXTURE_2D,GL_TEXTURE_3D,GL_TEXTURE_CUBE_MAP,GL_TEXTURE_1D_ARRAY,GL_TEXTURE_2D_ARRAY,GL_TEXTURE_RECTANGLE}){
        U a[2];glGenTextures(2,a);glBindTexture(t,a[0]);ok("bind");
        auto color=[&](const F* expected){
            F got[5]={-7,-7,-7,-7,9};glGetTexParameterfv(t,border,got);ok("border");
            for(int j=0;j<4;++j)check(got[j]==expected[j],"float lane");
            check(got[4]==9,"canary");
        };
        auto value=[&](E p,F want){
            F v[2]={99,98};I i[2]={99,98};glGetTexParameterfv(t,p,v);glGetTexParameteriv(t,p,i);ok("get");
            check(v[0]==want&&v[1]==98&&i[0]==I(std::round(want))&&i[1]==98,"scalar");
        };
        if(mode=="color"){
            F f[]={-2.f,.25f,.75f,2.f},z[4]={};color(z);
            glTexParameterfv(t,border,f);ok("fv");color(f);glBindTexture(t,a[1]);color(z);glBindTexture(t,a[0]);color(f);
        }else if(mode=="normalize"){
            I v[]={-2147483647-1,-1073741824,0,2147483647};F f[4];
            for(int j=0;j<4;++j)f[j]=F((2.0*v[j]+1)/4294967295.);
            glTexParameteriv(t,border,v);ok("iv");color(f);
            I q[5]={1,1,1,1,7};glGetTexParameteriv(t,border,q);ok("iv back");
            check(q[0]==v[0]&&q[1]==v[1]&&q[2]==0&&q[3]==v[3]&&q[4]==7,"normalized integer");
        }else if(mode=="limits"){
            value(lo,-1000);value(hi,1000);value(bias,0);value(base,0);value(last,1000);
            F k=1.75f;I j=-3;glTexParameterf(t,lo,-2.75f);glTexParameterfv(t,hi,&k);glTexParameteriv(t,bias,&j);ok("set range");
            value(lo,-2.75f);value(hi,k);value(bias,-3);glTexParameterf(t,last,3.8f);value(last,4);
            glBindTexture(t,a[1]);value(lo,-1000);value(bias,0);
        }else if(mode=="guards"){
            glTexParameterf(t,last,-2);error(GL_INVALID_VALUE);value(last,1000);
            if(t==GL_TEXTURE_RECTANGLE){
                glTexParameteri(t,base,1);error(GL_INVALID_ENUM);
                glTexParameterf(t,GL_TEXTURE_WRAP_R,GL_MIRRORED_REPEAT);error(GL_INVALID_ENUM);
            }else{glTexParameteri(t,base,-1);error(GL_INVALID_VALUE);}
            value(base,0);F v[4]={};glTexParameterfv(GL_PROXY_TEXTURE_2D,border,v);error(GL_INVALID_ENUM);
        }else{
            I i=GL_CLAMP_TO_BORDER;F f=GL_NEAREST;
            glTexParameteriv(t,GL_TEXTURE_WRAP_T,&i);glTexParameterfv(t,GL_TEXTURE_MIN_FILTER,&f);glTexParameterf(t,GL_TEXTURE_MAG_FILTER,GL_NEAREST);ok("enums");
            value(GL_TEXTURE_WRAP_T,i);value(GL_TEXTURE_MIN_FILTER,f);value(GL_TEXTURE_MAG_FILTER,f);
        }
        glDeleteTextures(2,a);ok("drop");
    }
 }else{
    U vao;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);setup();
    const E t=GL_TEXTURE_2D;U name;glGenTextures(1,&name);glBindTexture(t,name);
    unsigned char px[]={255,0,0,255,255,0,0,255,255,0,0,255,255,0,0,255},mip[]={0,0,255,255};
    glTexImage2D(t,0,GL_RGBA8,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,px);
    glTexImage2D(t,1,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,mip);
    glTexParameteri(t,GL_TEXTURE_MIN_FILTER,GL_NEAREST_MIPMAP_NEAREST);glTexParameteri(t,GL_TEXTURE_MAG_FILTER,GL_NEAREST);ok("storage");
    string expr=mode=="implicit"?"texture(tex,uv)":"textureLod(tex,uv,params.z)";
    U prog=program(v4,"#version 150\nuniform sampler2D tex;uniform vec3 params;out vec4 col;void main(){vec2 uv=params.xy;col="+expr+";}");
    auto loc=location5(prog,"params");
    auto draw=[&](F x,F y,F l,int r,int g,int b){
        ok("before draw");FN(UNIFORM3F,Uniform3f)(loc,x,y,l);zero4();draw5();pixel(32,35,r,g,b);++pixels;
    };
    draw(.5f,.5f,0,255,0,0);
    if(mode=="border"||mode=="implicit"){
        I op=GL_CLAMP_TO_BORDER;F green[]={0,1,0,1},blue[]={0,0,1,1};
        glTexParameteriv(t,GL_TEXTURE_WRAP_S,&op);glTexParameterfv(t,border,green);
        draw(-.4f,.5f,0,0,255,0);draw(.5f,-.4f,0,255,0,0);
        glTexParameterfv(t,border,blue);draw(1.4f,.5f,0,0,0,255);
        glTexParameterf(t,GL_TEXTURE_MAG_FILTER,GL_LINEAR);draw(0,.5f,0,128,0,128);
        glTexParameterf(t,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);draw(-.4f,.5f,0,255,0,0);
    }else if(mode=="lod"){
        draw(.5f,.5f,1,0,0,255);glTexParameterf(t,lo,.75f);draw(.5f,.5f,0,0,0,255);
        glTexParameterf(t,lo,-1);glTexParameterf(t,hi,.25f);draw(.5f,.5f,1,255,0,0);
        glTexParameterf(t,hi,1);draw(.5f,.5f,1,0,0,255);
    }else{
        glTexParameteri(t,last,0);draw(.5f,.5f,1,255,0,0);
        glTexParameteri(t,last,1);glTexParameteri(t,base,1);draw(.5f,.5f,0,0,0,255);
        glTexParameterf(t,base,0);draw(.5f,.5f,0,255,0,0);
    }
    check(pixels>=4,"frames");drop(prog);glDeleteTextures(1,&name);FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);
 }
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS params173 %s checks=%d pixels=%d\n",argv[1],checks,pixels);
}
