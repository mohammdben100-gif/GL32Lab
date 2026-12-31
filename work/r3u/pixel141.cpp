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
 auto bind=FN(BINDBUFFER,BindBuffer);auto alloc=FN(BUFFERDATA,BufferData);
 auto read=FN(GETBUFFERSUBDATA,GetBufferSubData);
 U names[2]={};FN(GENBUFFERS,GenBuffers)(2,names);
 constexpr E pack=GL_PIXEL_PACK_BUFFER,unpack=GL_PIXEL_UNPACK_BUFFER;
 unsigned checks=0;
 auto test=[&](bool v,const char* what){require(v,what);++checks;};
 auto query=[&](E key,I want){I got=-5;glGetIntegerv(key,&got);ok("query");if(got!=want)printf("key=%x got=%d want=%d\n",key,got,want);test(got==want,"client stack");};
 E attrs[]={GL_PACK_ALIGNMENT,GL_UNPACK_ALIGNMENT,GL_PACK_ROW_LENGTH,GL_UNPACK_ROW_LENGTH,
   GL_PACK_IMAGE_HEIGHT,GL_UNPACK_IMAGE_HEIGHT,GL_PACK_SKIP_IMAGES,GL_UNPACK_SKIP_IMAGES,
   GL_PACK_SKIP_PIXELS,GL_UNPACK_SKIP_PIXELS,GL_PACK_SKIP_ROWS,GL_UNPACK_SKIP_ROWS,
   GL_PACK_LSB_FIRST,GL_UNPACK_LSB_FIRST,GL_PACK_SWAP_BYTES,GL_UNPACK_SWAP_BYTES};
 I expected[]={2,2,48,48,7,6,2,3,3,3,1,1,1,1,1,1};
 bind(pack,names[0]);bind(unpack,names[1]);
 for(int i=0;i<16;i++)glPixelStorei(attrs[i],expected[i]);
 glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);ok("push");
 bind(pack,0);bind(unpack,0);
 for(int i=0;i<16;i++)glPixelStorei(attrs[i],i<2?4:0);
 if(mode=="nested"){
    glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);
    glPixelStorei(GL_PACK_SKIP_IMAGES,23);bind(pack,names[1]);glPopClientAttrib();
    query(GL_PACK_SKIP_IMAGES,0);query(GL_PIXEL_PACK_BUFFER_BINDING,0);
 }
 glPopClientAttrib();ok("restore");
 for(int i=0;i<16;i++)query(attrs[i],expected[i]);
 query(GL_PIXEL_PACK_BUFFER_BINDING,names[0]);query(GL_PIXEL_UNPACK_BUFFER_BINDING,names[1]);
 // Only exercise buffer offsets after the full state roundtrip succeeded.
 if(mode=="map"){
    float table[]={0,.25f,.5f,1},out[6]={-1,-1,-1,-1,-1,-1};
    alloc(unpack,sizeof table,table,GL_STATIC_DRAW);alloc(pack,sizeof out,out,GL_STREAM_READ);
    glPixelMapfv(GL_PIXEL_MAP_R_TO_R,4,nullptr);ok("map input");
    glGetPixelMapfv(GL_PIXEL_MAP_R_TO_R,(GLfloat*)4);ok("map output");
    read(pack,0,sizeof out,out);ok("read");test(!memcmp(out+1,table,sizeof table)&&out[0]==-1&&out[5]==-1,"table exact");
    glGetPixelMapfv(GL_PIXEL_MAP_R_TO_R,(GLfloat*)2);test(glGetError()==GL_INVALID_OPERATION,"map alignment");
    glGetPixelMapfv(GL_PIXEL_MAP_R_TO_R,(GLfloat*)12);test(glGetError()==GL_INVALID_OPERATION,"map bounds");
 }else{
    unsigned char src[208],out[208],want[208];memset(src,0,sizeof src);
    memset(out,0xa5,sizeof out);memcpy(want,out,sizeof out);
    for(int y=0;y<32;++y)for(int x=0;x<32;++x){
       int index=(y+1)*6+(x+3)/8,mask=1<<((x+3)%8);
       if((x+3*y)%5<2){src[index]|=mask;want[index]|=mask;}else want[index]&=~mask;
    }
    if(mode=="client"){
       bind(pack,0);bind(unpack,0);glPolygonStipple(src);glGetPolygonStipple(out);ok("client bits");
    }else{
       alloc(unpack,sizeof src,src,GL_STREAM_DRAW);alloc(pack,sizeof out,out,GL_STREAM_READ);
       glPolygonStipple(nullptr);glGetPolygonStipple(nullptr);ok("stipple offset zero");
       read(pack,0,sizeof out,out);ok("stipple buffer");
       alloc(pack,196,nullptr,GL_STREAM_READ);glGetPolygonStipple(nullptr);
       test(glGetError()==GL_INVALID_OPERATION,"short stipple buffer");
    }
    test(!memcmp(out,want,sizeof out),"stipple bit masking");
 }
 FN(DELETEBUFFERS,DeleteBuffers)(2,names);ok("delete");
 require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS pixel141 %s checks=%u\n",argv[1],checks);
}
