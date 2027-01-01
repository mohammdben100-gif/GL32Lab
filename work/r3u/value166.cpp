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
 U vao=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 setup();I source;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&source);
 string ver=core?"#version 150 core\n":"#version 150 compatibility\n";
 U p=program(ver+"in vec2 pos;in vec4 tag;uniform vec4 want;out vec3 shade;"
   "void main(){gl_Position=vec4(pos,0.0,1.0);shade=(tag.x==want.x&&tag.y==want.y&&tag.z==want.z&&tag.w==want.w)"
   "?vec3(0,1,0):vec3(1,0,0);}",ver+"in vec3 shade;out vec4 color;void main(){color=vec4(shade,1);}");
 I slot=FN(GETATTRIBLOCATION,GetAttribLocation)(p,"tag"),loc=location5(p,"want");require(slot>0,"slot");
 I maximum;glGetIntegerv(GL_MAX_VERTEX_ATTRIBS,&maximum);
 auto fl=FN(GETVERTEXATTRIBFV,GetVertexAttribfv);auto db=FN(GETVERTEXATTRIBDV,GetVertexAttribdv);
 int checks=0,frames=0;
 auto run=[&](auto set,auto* v,int n,int bits,bool sign,const char* name){
    printf("call=%s\n",name);set(slot);ok("set");
    float x[6]={4,0,0,0,0,8};double y[6]={4,0,0,0,0,8};
    fl(slot,GL_CURRENT_VERTEX_ATTRIB,x+1);db(slot,GL_CURRENT_VERTEX_ATTRIB,y+1);ok("query");
    require(x[0]==4&&x[5]==8&&y[0]==4&&y[5]==8,"guards");
    float want[4]={0,0,0,1};
    for(int k=0;k<4;k++){
        if(k<n){
            double a=v[k];if(bits)a=(sign?2*a+1:a)/double((1ull<<bits)-1);
            want[k]=float(a);
        }
        if(x[k+1]!=want[k]||y[k+1]!=want[k])printf("lane=%d got=%.10g dbl=%.10g want=%.10g\n",k,x[k+1],y[k+1],want[k]);
        require(x[k+1]==want[k]&&y[k+1]==want[k],"oracle");checks++;
    }
    FN(UNIFORM4FV,Uniform4fv)(loc,1,want);zero4();draw5();pixel(30,24,0,255,0);++frames;
    auto before=counters5();set(slot);draw5();pixel(30,24,0,255,0);auto after=counters5();++frames;
    require(before.uploads==after.uploads&&before.compiled==after.compiled,"repeat");
    set(maximum);require(glGetError()==GL_INVALID_VALUE,"limit");
 };
 GLbyte b[]={-128,-1,0,127};GLubyte ub[]={0,1,128,255};
 GLshort s[]={-32768,-1,0,32767};GLushort us[]={0,1,32768,65535};
 I i[]={-2147483647-1,-1,0,2147483647};U ui[]={0,1,2147483648u,4294967295u};
 F f[]={1.5f,-.25f,0,12345};GLdouble d[]={-.5,1.25,2048,3.75};
 for(int j=0;j<4;j++){
    if(mode=="float"){
        run([&](U k){FN(VERTEXATTRIB1FV,VertexAttrib1fv)(k,f);},f,1,0,true,"VertexAttrib1fv");
        run([&](U k){FN(VERTEXATTRIB1F,VertexAttrib1f)(k,f[0]);},f,1,0,true,"VertexAttrib1f");
        run([&](U k){FN(VERTEXATTRIB2FV,VertexAttrib2fv)(k,f);},f,2,0,true,"VertexAttrib2fv");
        run([&](U k){FN(VERTEXATTRIB2F,VertexAttrib2f)(k,f[0],f[1]);},f,2,0,true,"VertexAttrib2f");
        run([&](U k){FN(VERTEXATTRIB3FV,VertexAttrib3fv)(k,f);},f,3,0,true,"VertexAttrib3fv");
        run([&](U k){FN(VERTEXATTRIB3F,VertexAttrib3f)(k,f[0],f[1],f[2]);},f,3,0,true,"VertexAttrib3f");
        run([&](U k){FN(VERTEXATTRIB4FV,VertexAttrib4fv)(k,f);},f,4,0,true,"VertexAttrib4fv");
        run([&](U k){FN(VERTEXATTRIB4F,VertexAttrib4f)(k,f[0],f[1],f[2],f[3]);},f,4,0,true,"VertexAttrib4f");
        run([&](U k){FN(VERTEXATTRIB1DV,VertexAttrib1dv)(k,d);},d,1,0,true,"VertexAttrib1dv");
        run([&](U k){FN(VERTEXATTRIB1D,VertexAttrib1d)(k,d[0]);},d,1,0,true,"VertexAttrib1d");
        run([&](U k){FN(VERTEXATTRIB2DV,VertexAttrib2dv)(k,d);},d,2,0,true,"VertexAttrib2dv");
        run([&](U k){FN(VERTEXATTRIB2D,VertexAttrib2d)(k,d[0],d[1]);},d,2,0,true,"VertexAttrib2d");
        run([&](U k){FN(VERTEXATTRIB3DV,VertexAttrib3dv)(k,d);},d,3,0,true,"VertexAttrib3dv");
        run([&](U k){FN(VERTEXATTRIB3D,VertexAttrib3d)(k,d[0],d[1],d[2]);},d,3,0,true,"VertexAttrib3d");
        run([&](U k){FN(VERTEXATTRIB4DV,VertexAttrib4dv)(k,d);},d,4,0,true,"VertexAttrib4dv");
        run([&](U k){FN(VERTEXATTRIB4D,VertexAttrib4d)(k,d[0],d[1],d[2],d[3]);},d,4,0,true,"VertexAttrib4d");
    }
    if(mode=="short"){
        run([&](U k){FN(VERTEXATTRIB1SV,VertexAttrib1sv)(k,s);},s,1,0,true,"VertexAttrib1sv");
        run([&](U k){FN(VERTEXATTRIB1S,VertexAttrib1s)(k,s[0]);},s,1,0,true,"VertexAttrib1s");
        run([&](U k){FN(VERTEXATTRIB2SV,VertexAttrib2sv)(k,s);},s,2,0,true,"VertexAttrib2sv");
        run([&](U k){FN(VERTEXATTRIB2S,VertexAttrib2s)(k,s[0],s[1]);},s,2,0,true,"VertexAttrib2s");
        run([&](U k){FN(VERTEXATTRIB3SV,VertexAttrib3sv)(k,s);},s,3,0,true,"VertexAttrib3sv");
        run([&](U k){FN(VERTEXATTRIB3S,VertexAttrib3s)(k,s[0],s[1],s[2]);},s,3,0,true,"VertexAttrib3s");
        run([&](U k){FN(VERTEXATTRIB4SV,VertexAttrib4sv)(k,s);},s,4,0,true,"VertexAttrib4sv");
        run([&](U k){FN(VERTEXATTRIB4S,VertexAttrib4s)(k,s[0],s[1],s[2],s[3]);},s,4,0,true,"VertexAttrib4s");
        run([&](U k){FN(VERTEXATTRIB4USV,VertexAttrib4usv)(k,us);},us,4,0,false,"VertexAttrib4usv");
    }
    if(mode=="byte"){
        run([&](U k){FN(VERTEXATTRIB4UBV,VertexAttrib4ubv)(k,ub);},ub,4,0,false,"VertexAttrib4ubv");
        run([&](U k){FN(VERTEXATTRIB4BV,VertexAttrib4bv)(k,b);},b,4,0,true,"VertexAttrib4bv");
    }
    if(mode=="int"){
        run([&](U k){FN(VERTEXATTRIB4IV,VertexAttrib4iv)(k,i);},i,4,0,true,"VertexAttrib4iv");
        run([&](U k){FN(VERTEXATTRIB4UIV,VertexAttrib4uiv)(k,ui);},ui,4,0,false,"VertexAttrib4uiv");
    }
    if(mode=="snorm"){
        run([&](U k){FN(VERTEXATTRIB4NBV,VertexAttrib4Nbv)(k,b);},b,4,sizeof(b[0])*8,true,"VertexAttrib4Nbv");
        run([&](U k){FN(VERTEXATTRIB4NSV,VertexAttrib4Nsv)(k,s);},s,4,sizeof(s[0])*8,true,"VertexAttrib4Nsv");
        run([&](U k){FN(VERTEXATTRIB4NIV,VertexAttrib4Niv)(k,i);},i,4,sizeof(i[0])*8,true,"VertexAttrib4Niv");
    }
    if(mode=="unorm"){
        run([&](U k){FN(VERTEXATTRIB4NUBV,VertexAttrib4Nubv)(k,ub);},ub,4,sizeof(ub[0])*8,false,"VertexAttrib4Nubv");
        run([&](U k){FN(VERTEXATTRIB4NUB,VertexAttrib4Nub)(k,ub[0],ub[1],ub[2],ub[3]);},ub,4,sizeof(ub[0])*8,false,"VertexAttrib4Nub");
        run([&](U k){FN(VERTEXATTRIB4NUSV,VertexAttrib4Nusv)(k,us);},us,4,sizeof(us[0])*8,false,"VertexAttrib4Nusv");
        run([&](U k){FN(VERTEXATTRIB4NUIV,VertexAttrib4Nuiv)(k,ui);},ui,4,sizeof(ui[0])*8,false,"VertexAttrib4Nuiv");
    }
    if(j==0){
       b[0]=-127;b[3]=64;ub[2]=127;s[0]=-32767;s[3]=123;us[2]=32767;
       i[0]=-16777217;i[3]=16777215;ui[1]=16777217;ui[3]=4043470829u;
    }
    auto shift=[](auto& v){std::rotate(v,v+1,v+4);};shift(b);shift(ub);shift(s);shift(us);shift(i);shift(ui);shift(f);shift(d);
 }
 require(frames>0,"mode");drop(p);FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);
 U vb=U(source);FN(DELETEBUFFERS,DeleteBuffers)(1,&vb);ok("release");
 require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS value166 %s checks=%d frames=%d\n",argv[1],checks,frames);
}
