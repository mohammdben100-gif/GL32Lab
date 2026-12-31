#define INCLUDE64
#include "feature63.cpp"
#undef main
#include "units64.hpp"
#include "check64.hpp"
#include "memory64.hpp"
#include "render64.hpp"
#include "more64.hpp"
#include "atlas_test64.hpp"
int main(int argc,char** argv){
 SetErrorMode(3);setbuf(stdout,nullptr);require(argc==2,"args");Window w;require(wglMakeCurrent(w.dc,w.rc),"context");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;
 string m=argv[1];printf("arch=%zu mode=%s gl=%s case=%s\n",8*sizeof(void*),dx?"D3D":"Intel",glGetString(GL_VERSION),argv[1]);
 setup();if(m=="atlas")atlasTest();else if(m=="indexed")indexedTest();else if(m=="geometry")geometryTest();else if(m=="array")arrayTest();else if(m=="slice")sliceTest();else if(m=="primitive")primitiveTest();else if(m=="log")logTest();else if(m=="ubo")blocksTest();else if(m=="feedback")feedbackTest();else if(m=="buffer")bufferTextureTest();else if(m=="int64")integer64();else if(m=="state64")state64();else if(m=="units")units64();else if(m=="edgecore"||m=="edgecompat")coverage63(w,m=="edgecore"?1:2);else if(m=="storage")storage63();else if(m=="resize"||m=="resizearray")resize63(m=="resizearray");else if(m=="masks")verifyMasks();else shader63(m);
 glFinish();ok("final");printf("%s=PASS\n",argv[1]);return 0;
}
