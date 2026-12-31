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
 bool legacy=mode=="legacy",gs=mode=="gs"||mode=="gsDepth",explicitDepth=mode=="depth"||mode=="gsDepth";
 bool compat=legacy||mode=="compat";
 int a[]={0x2091,3,0x2092,2,0x9126,compat?2:1,0};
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
    string f="#version 150 core\nout vec4 c;";
    if(explicitDepth)f+="uniform float explicitZ;";
    f+="void main(){c=vec4(1.0);";
    if(explicitDepth)f+="gl_FragDepth=explicitZ;";
    stage(GL_VERTEX_SHADER,v+"void main(){gl_Position=vec4(pos,clipZ,1.0);}");
    if(gs)stage(GL_GEOMETRY_SHADER,"#version 150 core\nlayout(triangles) in;layout(triangle_strip,max_vertices=3) out;"
        "void main(){for(int k=0;k<3;k++){gl_Position=gl_in[k].gl_Position;EmitVertex();}EndPrimitive();}");
    stage(GL_FRAGMENT_SHADER,f+"}");
    FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");FN(LINKPROGRAM,LinkProgram)(p);
    I good=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&good);
    if(!good){char buf[2048]={};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,sizeof buf,nullptr,buf);puts(buf);}
    require(good,"link");FN(USEPROGRAM,UseProgram)(p);
 }
 glViewport(0,0,96,96);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);
 ok("setup");
 I clip=legacy?-1:location5(p,"clipZ"),depth=explicitDepth?location5(p,"explicitZ"):-1;
 unsigned draws=0,errors=0;
 require(!glIsEnabled(GL_DEPTH_CLAMP),"initial depth clamp");ok("initial state");
 for(int toggle:{1,0,1,0}){
    if(toggle)glEnable(GL_DEPTH_CLAMP);else glDisable(GL_DEPTH_CLAMP);
    I enabled=-1;glGetIntegerv(GL_DEPTH_CLAMP,&enabled);
    ok("clamp state");require(toggle==enabled&&toggle==glIsEnabled(GL_DEPTH_CLAMP),"query");
    for(auto pair:{std::pair<float,float>{.25f,.75f},{.75f,.25f},{.5f,.5f}}){
      float n=pair.first,f=pair.second;glDepthRange(n,f);
      for(float cz:{-1.5f,-.5f,1.5f})for(float raw:{.125f,.875f})for(int pass:{0,1}){
        float z=explicitDepth?raw:n+(f-n)*(.5f*cz+.5f);
        if(toggle)z=std::clamp(z,std::min(n,f),std::max(n,f));
        bool hit=pass&&(toggle||std::abs(cz)<=1);
        glClearColor(0,0,0,0);glClearDepth(z+(pass?.02:-.02));glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        if(legacy){
            glColor4f(1,1,1,1);glBegin(GL_TRIANGLES);glVertex3f(-1,-1,cz);glVertex3f(3,-1,cz);glVertex3f(-1,3,cz);glEnd();
        }else{
            FN(UNIFORM1F,Uniform1f)(clip,cz);
            if(explicitDepth)FN(UNIFORM1F,Uniform1f)(depth,raw);
            draw5();
        }
        ++draws;unsigned char rgba[4]={};glReadPixels(18,17,1,1,GL_RGBA,GL_UNSIGNED_BYTE,rgba);ok("window depth");
        if(rgba[0]!=255*hit||rgba[3]!=255*hit){
            if(errors++<6)printf("clamp=%d n=%g f=%g source=%g clipZ=%g ref=%g pass=%d got=%d\n",toggle,n,f,raw,cz,z,pass,rgba[0]);
        }
      }
    }
 }
 require(!errors,"depth clamp semantics");
 if(!legacy){FN(USEPROGRAM,UseProgram)(0);FN(DELETEPROGRAM,DeleteProgram)(p);FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);FN(DELETEBUFFERS,DeleteBuffers)(1,&b);}
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS clamp105 %s pixels=%u\n",argv[1],draws);
}
