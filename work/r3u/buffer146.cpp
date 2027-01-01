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
 const E target=GL_TEXTURE_BUFFER;
 auto bind=FN(BINDBUFFER,BindBuffer);auto data=FN(BUFFERDATA,BufferData);
 auto view=FN(TEXBUFFER,TexBuffer);auto write=FN(BUFFERSUBDATA,BufferSubData);
 auto make=FN(GENBUFFERS,GenBuffers);auto drop=FN(DELETEBUFFERS,DeleteBuffers);
 bool shared=mode=="shared",guard=mode=="guard";
 auto producer=shared?create(w.dc,rc,a):rc;require(producer!=nullptr,"share");
 U vao=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 setup();I source=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&source);
 auto use=[&](HGLRC r){if(shared)require(wglMakeCurrent(w.dc,r),"switch");};
 int frames=0,checks=0,failed=0;unsigned uploads=0,copies=0,reads=0;
 auto test=[&](bool b,const char* tag){require(b,tag);++checks;};
 // Spec table, independent of all product format and packing functions.
 const E formats[10][3]={
  {GL_R8,GL_RG8,GL_RGBA8},{GL_R16,GL_RG16,GL_RGBA16},
  {GL_R16F,GL_RG16F,GL_RGBA16F},{GL_R32F,GL_RG32F,GL_RGBA32F},
  {GL_R8I,GL_RG8I,GL_RGBA8I},{GL_R16I,GL_RG16I,GL_RGBA16I},{GL_R32I,GL_RG32I,GL_RGBA32I},
  {GL_R8UI,GL_RG8UI,GL_RGBA8UI},{GL_R16UI,GL_RG16UI,GL_RGBA16UI},{GL_R32UI,GL_RG32UI,GL_RGBA32UI}};
 string types[]={"n8","n16","f16","f32","i8","i16","i32","u8","u16","u32"};
 int kind=shared?9:guard?3:int(std::find(types,types+10,mode)-types);require(kind<10,"type");
 int bytes=std::stoi(types[kind].substr(1))/8;
 string prefix=kind<4?"":kind<7?"i":"u";
 for(int level=0;level<3;level++){
    int lanes=1<<level,span=lanes*bytes;
    E format=formats[kind][level];
    U buffer=0,tex=0;
    use(producer);make(1,&buffer);bind(GL_COPY_WRITE_BUFFER,buffer);
    unsigned char memory[128]={},sample[16]={};string values;
    U high=1u<<(bytes*8-1);
    for(int j=0;j<4;++j){
       if(j)values+=",";
       U bits=0;string value;
       if(j>=lanes)value=j==3?"1":"0";
       else if(kind<2){bits=j%2?0:~0u;value=j%2?"0":"1";}
       else if(kind<4){
          bits=(bytes==2?0x3c00u:0x3f800000u)|(j%2?high:0u);
          value=j%2?"-1":"1";
       }else if(kind<7){
          bits=j%2?high-1:high;
          value=j%2?std::to_string(high-1):"(-"+std::to_string(high-1)+"-1)";
       }else{bits=j%2?2*high-1:high+1;value=std::to_string(bits);}
       values+=value+(kind>=7?"u":"");
       if(j<lanes)memcpy(sample+j*bytes,&bits,bytes);
    }
    memcpy(memory+2*span,sample,span);
    if(!guard)data(GL_COPY_WRITE_BUFFER,3*span,memory,GL_DYNAMIC_DRAW);
    ok("initial store");glFinish();use(rc);
    glGenTextures(1,&tex);glBindTexture(target,tex);ok("texture");
    view(target,format,buffer);E err=glGetError();
    if(err){
       printf("format=%x attach error=%04x\n",format,err);failed++;
       glDeleteTextures(1,&tex);drop(1,&buffer);continue;
    }
    auto query=[&](E prop,I want){
        I got=-1;glGetTexLevelParameteriv(target,0,prop,&got);ok("query");
        if(got!=want)printf("format=%x prop=%x got=%d want=%d\n",format,prop,got,want);
        test(got==want,"metadata");
    };
    query(GL_TEXTURE_INTERNAL_FORMAT,format);query(GL_TEXTURE_WIDTH,guard?0:3);
    query(GL_TEXTURE_BUFFER_DATA_STORE_BINDING,buffer);
    if(guard){
       view(target,GL_RGB32F,buffer);test(glGetError()==GL_INVALID_ENUM,"forbidden RGB");
       view(target,format,0xf1234567u);test(glGetError()==GL_INVALID_OPERATION,"unknown name");
       query(GL_TEXTURE_BUFFER_DATA_STORE_BINDING,buffer);
       data(GL_COPY_WRITE_BUFFER,span-1,memory,GL_STATIC_DRAW);ok("short");query(GL_TEXTURE_WIDTH,0);
       data(GL_COPY_WRITE_BUFFER,3*span,memory,GL_STATIC_DRAW);ok("populate");
    }
    I bound=-1;glGetIntegerv(GL_TEXTURE_BINDING_BUFFER,&bound);ok("binding");
    test(U(bound)==tex,"texture name");
    for(int j=0;j<4;j++)query(GL_TEXTURE_RED_SIZE+j,j<lanes?bytes*8:0);
    string ver=core?"#version 150 core\n":"#version 150 compatibility\n";
    string fs=ver+"uniform "+prefix+"samplerBuffer ink;uniform int count;out vec4 c;void main(){bool good=textureSize(ink)==count&&all(equal(texelFetch(ink,count-1),"+prefix+"vec4("+values+")));c=good?vec4(0,1,0,1):vec4(1,0,0,1);}";
    U prog=program(v4,fs);
    auto integer=FN(UNIFORM1I,Uniform1i);integer(location5(prog,"ink"),0);
    auto draw=[&](int w,bool pass){
        integer(location5(prog,"count"),w);zero4();
        auto before=counters5();glDrawArrays(GL_TRIANGLES,0,3);ok("draw");
        auto after=counters5();test(after.reads==before.reads,"GPU-only draw");
        uploads+=after.uploads-before.uploads;reads+=after.reads-before.reads;copies+=after.copies-before.copies;
        pixel(43,27,pass?0:255,pass?255:0,0);++frames;
    };
    draw(3,true);glFinish();use(producer);
    memset(memory,0,sizeof memory);
    data(GL_COPY_WRITE_BUFFER,6*span-1,memory,GL_DYNAMIC_DRAW);ok("resize");
    glFinish();use(rc);glBindTexture(target,tex);query(GL_TEXTURE_WIDTH,5);draw(5,false);glFinish();
    use(producer);write(GL_COPY_WRITE_BUFFER,4*span,span,sample);ok("alias write");glFinish();
    use(rc);glBindTexture(target,tex);draw(5,true);draw(5,true);
    view(target,format,0);ok("detach");query(GL_TEXTURE_BUFFER_DATA_STORE_BINDING,0);
    glDeleteTextures(1,&tex);drop(1,&buffer);
    FN(USEPROGRAM,UseProgram)(0);FN(DELETEPROGRAM,DeleteProgram)(prog);ok("drop");
 }
 require(!failed,"format support");
 if(shared)require(wglDeleteContext(producer),"delete producer");
 FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);U vb=U(source);drop(1,&vb);ok("release");
 require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS buffer146 %s frames=%d checks=%d reads=%u copies=%u uploads=%u\n",argv[1],frames,checks,reads,copies,uploads);
}
