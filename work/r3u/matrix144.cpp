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
 string ver=core?"#version 150 core\n":"#version 150 compatibility\n";
 U vao=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 setup();I source=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&source);
 auto n=[](int x){return std::to_string(x);};
 auto fl=[&](int x){return n(x)+".0";};
 auto type=[&](int cols,int rows){return "mat"+n(cols)+(cols==rows?"":"x"+n(rows));};
 string fs=ver+"out vec4 color;uniform float seed;";
 bool diag=mode=="diag",single=mode=="single",nested=mode=="nested",wide=mode=="alias";
 int sc=mode.size()==2?mode[0]-'0':2,sr=mode.size()==2?mode[1]-'0':2;
 string args;
 for(int x=0;x<sc;x++)for(int y=0;y<sr;y++){
    if(!args.empty())args+=",";
    args+="(seed+"+fl(x*4+y)+")";
 }
 if(single)args="vec4("+args+")";
 string src=(wide?"mat2x2":type(sc,sr))+"("+args+")";
 if(!nested&&!diag)fs+=(wide?"mat2x2":type(sc,sr))+" sourceM(){return "+src+";}";
 fs+="void main(){bool good=true;";
 if(!nested&&!diag)fs+=(wide?"mat2x2":type(sc,sr))+" m=sourceM();";
 int checks=0;
 for(int c=2;c<=4;c++)for(int r=2;r<=4;r++){
    if((single||wide)&&(c!=2||r!=2))continue;
    string t=type(c,r),v="dst"+n(c)+n(r);
    string rhs=diag?t+"(seed)":(single||wide)?"m":t+"("+(nested?src:"m")+")";
    fs+=t+" "+v+"="+rhs+";";
    for(int x=0;x<c;x++){
        string basis,expected;
        for(int y=0;y<c;y++)basis+=(y?",":"")+fl(y==x);
        for(int y=0;y<r;y++){
           int value=diag?(x==y?2:0):((x<sc&&y<sr)?2+x*4+y:(x==y));
           expected+=(y?",":"")+fl(value);++checks;
        }
        fs+="good=good&&all(equal("+v+"*vec"+n(c)+"("+basis+"),vec"+n(r)+"("+expected+")));";
    }
 }
 fs+="color=good?vec4(0.0,1.0,0.0,1.0):vec4(1.0,0.0,0.0,1.0);}";
 U p=program(v4,fs);
 FN(UNIFORM1F,Uniform1f)(location5(p,"seed"),2.0f);ok("seed");
 zero4();draw5();pixel(35,31,0,255,0);
 FN(USEPROGRAM,UseProgram)(0);FN(DELETEPROGRAM,DeleteProgram)(p);
 FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);U vb=U(source);FN(DELETEBUFFERS,DeleteBuffers)(1,&vb);
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS matrix144 %s checks=%d\n",argv[1],checks);
}
