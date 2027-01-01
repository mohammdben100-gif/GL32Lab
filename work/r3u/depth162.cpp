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
 E formats[]={GL_DEPTH_COMPONENT16,GL_DEPTH_COMPONENT24,GL_DEPTH_COMPONENT32,GL_DEPTH_COMPONENT32F};
 E f=formats[mode.back()-'0'];
 U vao=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 setup();I source=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&source);
 E t=GL_TEXTURE_CUBE_MAP;U name=0;glGenTextures(1,&name);glBindTexture(t,name);
 glTexParameteri(t,GL_TEXTURE_MAG_FILTER,GL_NEAREST);glTexParameteri(t,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
 glTexParameteri(t,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL);
 const float dirs[6][3]={{1,-.25f,-.25f},{-1,-.25f,.25f},{.25f,1,.25f},{.25f,-1,-.25f},{.25f,-.25f,1},{-.25f,-.25f,-1}};
 float data[6][16];
 for(int i=0;i<6;i++){
    for(int j=0;j<16;j++)data[i][j]=float(8+i*30+j)/192;
    glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X+i,0,f,4,4,0,GL_DEPTH_COMPONENT,GL_FLOAT,data[i]);ok("upload");
 }
 string ver=core?"#version 150 core\n":"#version 150 compatibility\n";
 U raw=program(v4,ver+"uniform samplerCube src;uniform vec3 dir;uniform float wanted;out vec4 color;void main(){"
    "float a=textureGrad(src,dir,vec3(0.0),vec3(0.0)).r;float b=textureLod(src,dir,0.0).r;"
    "color=abs(a-wanted)<0.00002&&abs(b-wanted)<0.00002?vec4(0,1,0,1):vec4(1,a,b,1);}");
 U shadow=program(v4,ver+"uniform samplerCubeShadow src;uniform vec3 dir;uniform float wanted;out vec4 color;void main(){"
    "float a=texture(src,vec4(dir,0.45));color=a==wanted?vec4(0,1,0,1):vec4(1,a,0,1);}");
 auto use=FN(USEPROGRAM,UseProgram);auto one=FN(UNIFORM1F,Uniform1f);auto set=FN(UNIFORM3F,Uniform3f);
 int checks=0,frames=0;
 unsigned copies=0;
 for(int pass=0;pass<3;pass++){
    if(pass==1)for(int i=1;i<6;i+=2){
        data[i][10]=.125f;
        glTexSubImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X+i,0,2,2,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&data[i][10]);ok("subimage");
    }
    for(int i=0;i<6;i++){
        float out[17]={};out[16]=-4;
        glGetTexImage(GL_TEXTURE_CUBE_MAP_POSITIVE_X+i,0,GL_DEPTH_COMPONENT,GL_FLOAT,out);ok("read");
        require(out[16]==-4,"guard");
        for(int j=0;j<16;j++){require(std::abs(data[i][j]-out[j])<.00002f,"depth compare");++checks;}
    }
    for(bool cmp:{false,true,false}){
        U p=cmp?shadow:raw;use(p);
        glTexParameteri(t,GL_TEXTURE_COMPARE_MODE,cmp?GL_COMPARE_REF_TO_TEXTURE:GL_NONE);
        FN(UNIFORM1I,Uniform1i)(location5(p,"src"),0);
        auto dir=location5(p,"dir"),wanted=location5(p,"wanted");
        for(int i=0;i<6;i++){
            set(dir,dirs[i][0],dirs[i][1],dirs[i][2]);one(wanted,cmp?(data[i][10]>=.45f?1:0):data[i][10]);
            printf("pass=%d cmp=%d side=%d\n",pass,int(cmp),i);zero4();
            auto before=counters5();draw5();auto after=counters5();copies+=unsigned(after.copies-before.copies);
            pixel(35,31,0,255,0);++frames;
        }
    }
 }
 use(0);auto del=FN(DELETEPROGRAM,DeleteProgram);del(raw);del(shadow);
 glDeleteTextures(1,&name);FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);U vb=U(source);FN(DELETEBUFFERS,DeleteBuffers)(1,&vb);
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS depth162 %s checks=%d frames=%d copies=%u\n",argv[1],checks,frames,copies);
}
