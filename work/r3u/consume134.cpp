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
 U vao=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 setup();I source=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&source);
 auto bind=FN(BINDBUFFER,BindBuffer);auto data=FN(BUFFERDATA,BufferData);
 auto ptr=FN(VERTEXATTRIBPOINTER,VertexAttribPointer);
 bool vertex=strstr(argv[1],"vertex"),idx=strstr(argv[1],"index"),replace=strstr(argv[1],"replace"),sampler=!vertex&&!idx;
 string frag=sampler?"#version 150\nuniform usamplerBuffer ink;out vec4 c;void main(){c=vec4(texelFetch(ink,13).x==2147483649u?1.0:0.0,1.0,0.0,1.0);}":
                     "#version 150\nout vec4 c;void main(){c=vec4(1.0,1.0,0.0,1.0);}";
 U p=program(v4,frag);if(sampler)FN(UNIFORM1I,Uniform1i)(location5(p,"ink"),0);
 unsigned count=0;
 for(E kind:{GL_UNIFORM_BUFFER,GL_TRANSFORM_FEEDBACK_BUFFER,GL_COPY_WRITE_BUFFER,GL_TEXTURE_BUFFER}){
    U name=0;FN(GENBUFFERS,GenBuffers)(1,&name);
    U words[17]={};F pos[]={-1,-1,3,-1,-1,3};
    memcpy(words,pos,sizeof pos);words[8]=0;words[9]=1;words[10]=2;words[13]=0x80000001u;
    E t=replace?GL_TEXTURE_BUFFER:kind;
    bind(t,name);data(t,64,words,GL_DYNAMIC_DRAW);ok("init");
    U tex=0;
    if(sampler){
      glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_BUFFER,tex);
      FN(TEXBUFFER,TexBuffer)(GL_TEXTURE_BUFFER,GL_R32UI,name);ok("view");
      if(replace){bind(kind,name);data(kind,sizeof words,words,GL_DYNAMIC_DRAW);ok("reallocate attached");}
    }else if(idx)bind(GL_ELEMENT_ARRAY_BUFFER,name);
    else{bind(GL_ARRAY_BUFFER,name);ptr(0,2,GL_FLOAT,GL_FALSE,8,nullptr);}
    auto draw=[&](int red){
       zero4();auto before=counters5();
       if(idx)glDrawElements(GL_TRIANGLES,3,GL_UNSIGNED_INT,(void*)32);
       else glDrawArrays(GL_TRIANGLES,0,3);
       ok("consume");auto after=counters5();require(after.reads==before.reads,"no CPU read");
       pixel(43,27,red,255,0);++count;
    };
    draw(255);
    if(sampler){
        U changed=3;bind(GL_COPY_WRITE_BUFFER,name);FN(BUFFERSUBDATA,BufferSubData)(GL_COPY_WRITE_BUFFER,52,4,&changed);ok("write through alias");
        draw(0);glDeleteTextures(1,&tex);
    }else draw(255);
    FN(DELETEBUFFERS,DeleteBuffers)(1,&name);ok("release");
    if(vertex){bind(GL_ARRAY_BUFFER,source);ptr(0,2,GL_FLOAT,GL_FALSE,8,nullptr);FN(ENABLEVERTEXATTRIBARRAY,EnableVertexAttribArray)(0);}
 }
 FN(USEPROGRAM,UseProgram)(0);FN(DELETEPROGRAM,DeleteProgram)(p);FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);
 U vb=U(source);FN(DELETEBUFFERS,DeleteBuffers)(1,&vb);ok("cleanup");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS consume134 %s frames=%u\n",argv[1],count);
}
