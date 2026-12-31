#include "lab/window.hpp"
#include <chrono>
#include <cstring>
#include <array>
#include <algorithm>
int main(int argc,char**argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;
 require(argc==2&&wglMakeCurrent(w.dc,w.rc),"bootstrap");
 require(strstr((const char*)glGetString(GL_VENDOR),"Intel")!=nullptr,"hardware");
 const char* names[]={"glCreateProgram","glUseProgram","glGetShaderiv","glGetUniformLocation",
  "glEnableVertexAttribArray","glVertexAttribPointer","glBindBuffer","glDisableVertexAttribArray",
  "glBufferSubData","glUniform4fv","glUniformMatrix4fv","glGetProgramiv"};
 PROC expected[12];int i=0;
 for(auto n:names){expected[i]=wglGetProcAddress(n);require(!!expected[i++],"resolve");}
 char key[128];unsigned errors=0;
 using Clock=std::chrono::steady_clock;
 for(int group=0;group<4;group++){
    std::array<double,9> ms{};
    for(auto& sample:ms){
       auto t=Clock::now();
       for(int j=0;j<24000;++j){
          int k=group==3?j%12:group*4+j%4;
          strcpy(key,names[k]);errors+=wglGetProcAddress(key)!=expected[k];
       }
       sample=std::chrono::duration<double,std::milli>(Clock::now()-t).count();
    }
    std::sort(ms.begin(),ms.end());printf("group=%d median=%.5f min=%.5f max=%.5f\n",group,ms[4],ms[0],ms[8]);
 }
 for(auto n:names){
    strcpy(key,n);strcat(key,"_invalid112");errors+=wglGetProcAddress(key)!=nullptr;
 }
 require(!errors&&!glGetError(),"mutable names");
 require(wglMakeCurrent(nullptr,nullptr)&&!wglGetProcAddress(names[0]),"no context");
 printf("PASS lookup112 %s\n",argv[1]);
}
