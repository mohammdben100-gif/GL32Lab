#define GL32_APP_TEST
#include "lab/probe5.cpp"
#undef main
#include <cmath>
#include <algorithm>
using Create97=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
int main(int argc,char**argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;
 require(argc==2&&wglMakeCurrent(w.dc,w.rc),"bootstrap");
 require(strstr((const char*)glGetString(GL_VENDOR),"Intel")!=nullptr,"hardware");
 auto create=(Create97)wglGetProcAddress("gl32LabCreateEngineContext");
 string mode=argv[1];
 bool legacy=mode=="legacy",gs=mode=="gs"||mode=="builtinGS",builtin=mode.find("builtin")==0;
 int a[]={0x2091,3,0x2092,2,0x9126,legacy?2:1,0};
 require(create&&wglMakeCurrent(nullptr,nullptr),"creator");
 auto rc=create(w.dc,nullptr,a);require(rc&&wglMakeCurrent(w.dc,rc),"candidate");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx&&counters5().vendor==0x8086,"Intel D3D");
 U p=0,b=0,vao=0;
 if(!legacy){
    FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
    setup();I buf=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&buf);b=U(buf);
    p=FN(CREATEPROGRAM,CreateProgram)();
    auto stage=[&](E t,const string& src){auto s=shader(t,src);FN(ATTACHSHADER,AttachShader)(p,s);FN(DELETESHADER,DeleteShader)(s);};
    string v="#version 150 core\nin vec2 pos;uniform float clipZ;";
    string f="#version 150 core\nout vec4 c;uniform float explicitZ;";
    if(mode=="helper")f+="void writeZ(float z){gl_FragDepth=z;}";
    string g="#version 150 core\nlayout(triangles) in;layout(triangle_strip,max_vertices=3) out;";
    if(builtin){
        if(gs)g+="out float redVal;";
        else v+="out float redVal;";
        f+="in float redVal;";
    }
    v+="void main(){gl_Position=vec4(pos,clipZ,1.0);";
    if(builtin&&!gs)v+="redVal=gl_DepthRange.near;";
    stage(GL_VERTEX_SHADER,v+"}");
    if(gs){
        g+="void main(){for(int i=0;i<3;++i){gl_Position=gl_in[i].gl_Position;";
        if(builtin)g+="redVal=gl_DepthRange.near;";
        stage(GL_GEOMETRY_SHADER,g+"EmitVertex();}EndPrimitive();}");
    }
    f+="void main(){";
    f+=mode=="helper"?"writeZ(explicitZ);":"gl_FragDepth=explicitZ;";
    f+="c=vec4(";
    f+=mode=="constant"?"1.0,0.0,1.0,1.0":"gl_FragCoord.z,0.0,1.0,1.0";
    stage(GL_FRAGMENT_SHADER,f+");}");
    FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");FN(LINKPROGRAM,LinkProgram)(p);
    I good=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&good);
    if(!good){char buf[2048]={};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,sizeof buf,nullptr,buf);puts(buf);}
    require(good,"link");FN(USEPROGRAM,UseProgram)(p);
 }
 glViewport(0,0,96,96);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);
 ok("setup");
 I clip=location5(p,"clipZ"),depth=location5(p,"explicitZ");unsigned draws=0,errors=0;
 for(auto pair:{std::pair<double,double>{0,1},{.25,.25},{.499,.501},{.1,.2},{.75,.25},{.9,.85},{0.,0.},{1.,1.},{1.,0.}}){
    glDepthRange(pair.first,pair.second);
    unsigned bad=0;
    for(float clipZ:{.5f,2.f,-2.f})for(float z:{.125f,.5f,.875f})for(int pass:{0,1}){
        FN(UNIFORM1F,Uniform1f)(clip,clipZ);FN(UNIFORM1F,Uniform1f)(depth,z);
        glClearColor(0,0,0,0);glClearDepth(z+(pass?.03:-.03));glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        draw5();unsigned char pixel[4]={};
        glReadPixels(36,36,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);ok("pixel");
        bool hit=pass&&std::abs(clipZ)<=1;
        double r=mode=="constant"?1.:pair.first+(pair.second-pair.first)*.75;
        if(pixel[3]!=255*hit||std::abs(pixel[0]-255*r*hit)>1.1){
            if(!bad)printf("first clipZ=%g write=%g pass=%d got=%u/%u\n",clipZ,z,pass,pixel[0],pixel[3]);++bad;
        }
        ++draws;
    }
    errors+=bad;printf("range=%.3g,%.3g errors=%u\n",pair.first,pair.second,bad);
 }
 require(!errors,"depth or clipping");
 if(!legacy){FN(USEPROGRAM,UseProgram)(0);FN(DELETEPROGRAM,DeleteProgram)(p);FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);FN(DELETEBUFFERS,DeleteBuffers)(1,&b);}
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS range104 %s pixels=%u\n",argv[1],draws);
}
