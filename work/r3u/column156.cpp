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
 bool shape=mode.size()==2;
 int cols=shape?mode[0]-'0':3,rows=shape?mode[1]-'0':3;
 string mat="mat"+n(cols)+(rows==cols?"":"x"+n(rows)),vec="vec"+n(rows);
 string fs=ver+"out vec4 color;uniform float seed;uniform int which;";
 string init=mat+"(";
 for(int col=0;col<cols;++col)for(int row=0;row<rows;++row){
    if(row||col)init+=",";
    init+="seed+"+fl(10*col+row);
 }
 init+=")";
 if(mode=="helper")fs+=vec+" getCol("+mat+" src,int idx){return src[idx];}";
 fs+="void main(){bool good=true;";
 if(mode=="array")fs+=mat+" aa[2];aa[0]="+mat+"(0.0);aa[1]="+init+";";
 else fs+=mat+" m="+init+";";
 if(mode=="static")fs+="m[1]="+vec+"(seed+8.0);m[2][0]+=seed;";
 if(mode=="write")fs+="m[which]="+vec+"(seed+8.0);";
 if(mode=="element")fs+="m[which][0]+=seed;";
 if(mode=="shadow")fs+="{vec3 m=vec3(1.0,2.0,3.0);good=m[which]==2.0;}";
 int checks=0;
 for(int col=0;col<cols;++col){
    string expect=vec+"(";
    for(int row=0;row<rows;++row){
        int value=2+10*col+row;
        if((mode=="static"||mode=="write")&&col==1)value=10;
        if((mode=="static"&&col==2&&!row)||(mode=="element"&&col==1&&!row))value+=2;
        expect+=(row?",":"")+fl(value);++checks;
    }
    expect+=")";
    string index=shape||mode=="static"?n(col):"((which+"+n(col+cols-1)+")%"+n(cols)+")";
    string expr=mode=="array"?"aa[which]["+index+"]":mode=="helper"?"getCol(m,"+index+")":"m["+index+"]";
    fs+="good=good&&all(equal("+expr+","+expect+"));";
    if(shape)fs+="good=good&&m["+n(col)+"][1]=="+fl(3+col*10)+";";
 }
 fs+="color=good?vec4(0.0,1.0,0.0,1.0):vec4(1.0,0.0,0.0,1.0);}";
 U p=program(v4,fs);
 FN(UNIFORM1F,Uniform1f)(location5(p,"seed"),2.0f);ok("seed");
 if(!shape&&mode!="static"){FN(UNIFORM1I,Uniform1i)(location5(p,"which"),1);ok("which");}
 zero4();draw5();pixel(35,31,0,255,0);
 FN(USEPROGRAM,UseProgram)(0);FN(DELETEPROGRAM,DeleteProgram)(p);
 FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);U vb=U(source);FN(DELETEBUFFERS,DeleteBuffers)(1,&vb);
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS column156 %s checks=%d\n",argv[1],checks);
}
