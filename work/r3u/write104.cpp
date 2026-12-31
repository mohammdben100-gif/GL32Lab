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
    string v="#version 150 core\nin vec2 pos;";
    string f="#version 150 core\nout vec4 c;";
    if(mode=="helper")f+="void writeZ(float z){gl_FragDepth=z;}";
    string g="#version 150 core\nlayout(triangles) in;layout(triangle_strip,max_vertices=3) out;";
    if(builtin){
        if(gs)g+="out float redVal;";
        else v+="out float redVal;";
        f+="in float redVal;";
    }
    v+="void main(){gl_Position=vec4(pos,0.5,1.0);";
    if(builtin&&!gs)v+="redVal=gl_DepthRange.near;";
    stage(GL_VERTEX_SHADER,v+"}");
    if(gs){
        g+="void main(){for(int i=0;i<3;++i){gl_Position=gl_in[i].gl_Position;";
        if(builtin)g+="redVal=gl_DepthRange.near;";
        stage(GL_GEOMETRY_SHADER,g+"EmitVertex();}EndPrimitive();}");
    }
    f+="void main(){";
    f+=mode=="helper"?"writeZ(1.0-gl_FragCoord.z);":"gl_FragDepth=1.0-gl_FragCoord.z;";
    f+="c=vec4(";
    f+=builtin?"redVal,gl_DepthRange.far,0.5+0.5*gl_DepthRange.diff,gl_FragCoord.z":"gl_FragCoord.z,0.0,1.0,1.0";
    stage(GL_FRAGMENT_SHADER,f+");}");
    FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");FN(LINKPROGRAM,LinkProgram)(p);
    I good=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&good);
    if(!good){char buf[2048]={};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,sizeof buf,nullptr,buf);puts(buf);}
    require(good,"link");FN(USEPROGRAM,UseProgram)(p);
 }
 glViewport(0,0,96,96);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);
 ok("setup");unsigned draws=0;
 for(auto pair:{std::pair<double,double>{0.,1.},{1.,0.},{0.875,0.125},{0.25,0.25},{2.,-1.},{0.125,0.875},{0.,1.}}){
    double n=std::clamp(pair.first,0.,1.),f=std::clamp(pair.second,0.,1.),z=n+(f-n)*.75;
    glDepthRange(pair.first,pair.second);ok("set depth range");
    GLdouble range[3]={-1,-1,-1};glGetDoublev(GL_DEPTH_RANGE,range);
    require(range[0]==n&&range[1]==f&&range[2]==-1,"depth range values");
    GLint d[3]={-3,-3,-3};GLint64 big[3]={-3,-3,-3};
    glGetIntegerv(GL_DEPTH_RANGE,d);FN(GETINTEGER64V,GetInteger64v)(GL_DEPTH_RANGE,big);
    for(int i=0;i<2;i++)require(std::abs(double(d[i])-range[i]*2147483647.)<1.1&&big[i]==d[i],"depth quantization");
    require(d[2]==-3&&big[2]==-3,"integer guard");
    for(int pass:{0,1}){
        glClearColor(0,0,0,0);glClearDepth((1.-z)+(pass?.06:-.06));glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        if(legacy){
            glColor4f(1,1,1,1);glBegin(GL_TRIANGLES);glVertex3f(-1,-1,.5);glVertex3f(3,-1,.5);glVertex3f(-1,3,.5);glEnd();
        }else glDrawArrays(GL_TRIANGLES,0,3);
        ok("depth draw");unsigned char got[4]={};
        glReadPixels(36,36,1,1,GL_RGBA,GL_UNSIGNED_BYTE,got);ok("depth pixel");
        double expected[4]={legacy?1.:builtin?n:z,legacy?1.:builtin?f:0.,builtin?.5+.5*(f-n):1.,builtin?z:1.};
        for(int i=0;i<4;++i)if(std::abs(double(got[i])-255.*pass*expected[i])>1.1){
            printf("depth n=%g f=%g z=%g pass=%d rgba=%u,%u,%u,%u component=%d expect=%g\n",n,f,z,pass,got[0],got[1],got[2],got[3],i,pass*expected[i]);
            require(false,"mapped window depth");
        }
        ++draws;
    }
 }
 if(!legacy){FN(USEPROGRAM,UseProgram)(0);FN(DELETEPROGRAM,DeleteProgram)(p);FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);FN(DELETEBUFFERS,DeleteBuffers)(1,&b);}
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS write104 %s pixels=%u\n",argv[1],draws);
}
