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
 U vao;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);setup();
 string shape=mode.substr(1);bool line=shape=="1D",row=shape=="1DArray",array=shape=="2DArray",volume=shape=="3D";
 bool real=mode[0]=='f',sign=mode[0]=='i';
 E t=line?GL_TEXTURE_1D:row?GL_TEXTURE_1D_ARRAY:volume?GL_TEXTURE_3D:array?GL_TEXTURE_2D_ARRAY:GL_TEXTURE_2D;
 E in=real?GL_RGBA32F:sign?GL_RGBA32I:GL_RGBA32UI,fmt=real?GL_RGBA:GL_RGBA_INTEGER,ty=real?GL_FLOAT:sign?GL_INT:GL_UNSIGNED_INT;
 U tex;glGenTextures(1,&tex);glBindTexture(t,tex);
 glTexParameteri(t,GL_TEXTURE_MIN_FILTER,GL_NEAREST_MIPMAP_NEAREST);glTexParameteri(t,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 U data[32]={};for(int l=0;l<=1;l++){
    int k=2-l;for(int j=0;j<8;++j)data[4*j]=real?(l?0x3f000000u:0x3e800000u):U(l+1);
    if(line)glTexImage1D(t,l,in,k,0,fmt,ty,data);
    else if(volume||array)FN(TEXIMAGE3D,TexImage3D)(t,l,in,k,k,array?2:k,0,fmt,ty,data);
    else glTexImage2D(t,l,in,k,row?2:k,0,fmt,ty,data);ok("storage");
 }
 U uv[]={0xf7654321u,0x80000000u,0xffffffffu,5};I iv[]={-1900000001,-2147483647,3,4};F fv[]={.75f,1,.5f,0};
 if(real)glTexParameterfv(t,GL_TEXTURE_BORDER_COLOR,fv);
 else if(sign)FN(TEXPARAMETERIIV,TexParameterIiv)(t,GL_TEXTURE_BORDER_COLOR,iv);
 else FN(TEXPARAMETERIUIV,TexParameterIuiv)(t,GL_TEXTURE_BORDER_COLOR,uv);
 ok("edge");
 string tyName=(real?"":mode.substr(0,1))+"sampler"+shape;
 string pos=line?"x":row?"vec2(x,-5.0)":array?"vec3(x,.5,7.0)":volume?"vec3(x,.5,.5)":"vec2(x,.5)";
 string first=real?".25":sign?"1":"1u",b=real?".5":sign?"2":"2u",edge=real?".75":sign?"-1900000001":std::to_string(uv[0])+"u";
 string fs="#version 150\nuniform "+tyName+" tex; uniform float x; out vec4 color;void main(){"+(real?"vec4":sign?"ivec4":"uvec4")+" v=textureLod(tex,"+pos+",0.0);color=vec4(v.x=="+first+"?1.0:0.0,v.x=="+b+"?1.0:0.0,v.x=="+edge+"?1.0:0.0,1.0);}";
 U prog=program(v4,fs);auto loc=location5(prog,"x");
 auto draw=[&](F x,int want){
    ok("state");FN(UNIFORM1F,Uniform1f)(loc,x);zero4();draw5();pixel(27,32,want==0?255:0,want==1?255:0,want==2?255:0);++pixels;
 };
 draw(.5f,0);glTexParameteri(t,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_BORDER);draw(-.1f,2);draw(1.1f,2);draw(.5f,0);
 glTexParameterf(t,GL_TEXTURE_LOD_BIAS,1);draw(.5f,1);
 glTexParameterf(t,GL_TEXTURE_MAX_LOD,.25f);draw(.5f,0);
 glTexParameteri(t,GL_TEXTURE_WRAP_S,GL_REPEAT);draw(-.1f,0);
 glTexParameterf(t,GL_TEXTURE_MAX_LOD,1);draw(1.1f,1);
 glTexParameterf(t,GL_TEXTURE_LOD_BIAS,-1);glTexParameteri(t,GL_TEXTURE_BASE_LEVEL,1);draw(.5f,1);
 check(pixels==9,"frames");drop(prog);glDeleteTextures(1,&tex);FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS edge174 %s checks=%d pixels=%d\n",argv[1],checks,pixels);
}
