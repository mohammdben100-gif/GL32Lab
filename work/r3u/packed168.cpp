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
 U vao,b;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 FN(GENBUFFERS,GenBuffers)(1,&b);FN(BINDBUFFER,BindBuffer)(GL_ARRAY_BUFFER,b);
 bool dbl=mode[0]=='d',real=dbl||mode=="rgb32"||mode=="stride2";
 int count=dbl?1:mode=="rgb32"||mode=="stride2"?3:7;
 int width=dbl?mode.back()-'0':mode=="stride2"?2:3;
 E t=dbl?GL_DOUBLE:real?GL_FLOAT:mode=="rgb8"?GL_BYTE:GL_SHORT;
 int elem=dbl?8:real?4:t==GL_BYTE?1:2;
 int stride=real&&!dbl?2204:8+count*width*elem;
 std::vector<unsigned char> data(stride*6);
 string ver=core?"#version 150 core\n":"#version 150 compatibility\n";
 string decl="in vec2 pos;",expr="true";
 auto name=[](int j){return "field"+std::to_string(j);};
 for(int k=0;k<count;k++){
    string var=name(k);decl+=string("in ")+(real?"vec4 ":"ivec4 ")+var+";";
    for(int j=0;j<4;j++){
        string actual=var+"."+string(1,"xyzw"[j]);
        if(dbl)expr+="&&"+actual+"==expected."+string(1,"xyzw"[j]);
        else{
            string rhs=j<width?("gl_VertexID*11+"+std::to_string(k*4+j+2)):j==3?"1":"0";
            expr+="&&"+actual+"=="+(real?"float("+rhs+")":"("+rhs+")");
        }
    }
 }
 float xy[]={-1,-1,3,-1,-1,3};
 for(int r=0;r<6;r++){
    auto row=data.data()+r*stride;memcpy(row,xy+2*(r%3),8);
    if(!dbl)for(int k=0;k<count;k++)for(int j=0;j<width;j++){
        int u=r*11+4*k+j+2;float f=float(u);
        auto dst=row+8+(k*width+j)*elem;
        if(real)memcpy(dst,&f,4);else memcpy(dst,&u,elem);
    }
 }
 auto buffer=FN(BUFFERDATA,BufferData);
 buffer(GL_ARRAY_BUFFER,data.size(),data.data(),GL_DYNAMIC_DRAW);ok("store");
 U p=program(ver+decl+(dbl?"uniform vec4 expected;":"")+"out vec3 shade;void main(){gl_Position=vec4(pos,0,1);shade=("+expr+
      ")?vec3(0,1,0):vec3(1,0,0);}",ver+"in vec3 shade;out vec4 frag;void main(){frag=vec4(shade,1);}");
 auto ptr=FN(VERTEXATTRIBPOINTER,VertexAttribPointer);auto enable=FN(ENABLEVERTEXATTRIBARRAY,EnableVertexAttribArray);
 glViewport(0,0,96,96);ptr(0,2,GL_FLOAT,GL_FALSE,stride,nullptr);enable(0);
 for(int k=0;k<count;k++){
    int at=FN(GETATTRIBLOCATION,GetAttribLocation)(p,name(k).c_str());require(at>0,"attrib");
    auto off=(const void*)uintptr_t(8+k*width*elem);
    if(real)ptr(at,width,t,GL_FALSE,stride,off);else FN(VERTEXATTRIBIPOINTER,VertexAttribIPointer)(at,width,t,stride,off);
    ok("input type");enable(at);
    I got=0;FN(GETVERTEXATTRIBIV,GetVertexAttribiv)(at,GL_VERTEX_ATTRIB_ARRAY_TYPE,&got);
    require(E(got)==t,"type query");
 }
 int checks=0;
 auto draw=[&](int start,bool good){
    zero4();glDrawArrays(GL_TRIANGLES,start,3);
    if(auto e=glGetError()){char log[1024]={};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,sizeof log,nullptr,log);printf("draw=%04x %s\n",e,log);require(false,"draw");}
    printf("first=%d pass=%d\n",start,int(good));
    for(int j=0;j<3;j++){pixel(j==1?93:2,j==2?93:2,good?0:255,good?255:0,0);checks++;}
 };
 if(dbl){
    double cases[]={0.,-0.,1.,-1.,.125,-.1,1.0+0x1p-24,1.0+0x1.8p-23,1.0+0x1.00001p-24,
        -1.0-0x1p-24,16777217.,-16777219.,0x1.fffffep+127,0x1.fffffep+12,0x1.fffffffffffp-1,
        -0x1.000002p-100,0x1p-126,0x1p-150,0x1.fffffffffffffp-127,0x1p-900};
    I loc=location5(p,"expected");
    for(int i=0;i<20;i++){
        F out[]={0,0,0,1};int start=3*(i%2);
        for(int j=0;j<width;j++){
            double v=cases[(i+j)%20];out[j]=F(v);
            for(int r=start;r<start+3;r++)memcpy(data.data()+r*stride+8+j*8,&v,8);
        }
        FN(BUFFERSUBDATA,BufferSubData)(GL_ARRAY_BUFFER,start*stride,3*stride,data.data()+start*stride);
        FN(UNIFORM4FV,Uniform4fv)(loc,1,out);printf("i=%d\n",i);draw(start,true);
    }
 }else{
    draw(0,true);draw(3,true);draw(0,true);
    for(int k=0;k<count;k++){
        printf("perturb=%d\n",k);
        for(int r=3;r<6;r++){
            int off=r*stride+8+k*width*elem;U zero=0;
            FN(BUFFERSUBDATA,BufferSubData)(GL_ARRAY_BUFFER,off,elem,&zero);
        }
        draw(3,false);buffer(GL_ARRAY_BUFFER,data.size(),data.data(),GL_DYNAMIC_DRAW);draw(3,true);
    }
 }
 drop(p);FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);FN(DELETEBUFFERS,DeleteBuffers)(1,&b);ok("release");
 require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS packed168 %s checks=%d\n",argv[1],checks);
}
