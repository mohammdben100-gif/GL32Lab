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
 const bool rb=mode[0]=='r',array=mode[0]=='a',sign=mode[1]=='i';
 const int bits=std::stoi(mode.substr(2));
 const E formats[6][3]={
    {GL_R8I,GL_RG8I,GL_RGBA8I},{GL_R16I,GL_RG16I,GL_RGBA16I},{GL_R32I,GL_RG32I,GL_RGBA32I},
    {GL_R8UI,GL_RG8UI,GL_RGBA8UI},{GL_R16UI,GL_RG16UI,GL_RGBA16UI},{GL_R32UI,GL_RG32UI,GL_RGBA32UI}};
 const int row=(sign?0:3)+(bits==8?0:bits==16?1:2);
 const E target=rb?GL_RENDERBUFFER:array?GL_TEXTURE_2D_MULTISAMPLE_ARRAY:GL_TEXTURE_2D_MULTISAMPLE;
 auto fb=FN(BINDFRAMEBUFFER,BindFramebuffer);auto createFB=FN(GENFRAMEBUFFERS,GenFramebuffers);
 auto dropFB=FN(DELETEFRAMEBUFFERS,DeleteFramebuffers);auto attach=FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D);
 auto bindRB=FN(BINDRENDERBUFFER,BindRenderbuffer);auto use=FN(USEPROGRAM,UseProgram);
 auto status=FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus);auto mask=FN(SAMPLEMASKI,SampleMaski);
 auto uniform=FN(UNIFORM1I,Uniform1i);
 U vao=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 setup();I source=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&source);
 I maxSamples=-1;glGetIntegerv(GL_MAX_INTEGER_SAMPLES,&maxSamples);ok("cap");
 printf("limit=%d\n",maxSamples);require(maxSamples>=8,"promised integer coverage");
 unsigned frames=0,surfaces=0,positions=0,rejected=0;
 string ver=core?"#version 150 core\n":"#version 150 compatibility\n";
 string prefix=sign?"i":"u";string vt=prefix+"vec4";
 U value=sign?(1u<<(bits-1)):(~0u>>(32-bits));
 string scalar=sign?"(-"+std::to_string(value-1)+"-1)":std::to_string(value)+"u";
 U writer=program(v4,ver+"out "+vt+" c;void main(){c="+vt+"("+scalar+");}");
 for(int fmt=0;fmt<3;fmt++){
    E internal=formats[row][fmt];int lanes=1<<fmt;
    U reader=0;I index=-1,filled=-1,layer=-1;
    if(!rb){
       string expected;
       for(int j=0;j<4;j++){
          if(j)expected+=",";
          expected+=j<lanes?"(filled!=0?"+scalar+":"+(sign?"0":"0u")+")":string(j==3?"1":"0")+(sign?"":"u");
       }
       string coord=array?"ivec3(7,9,slice)":"ivec2(7,9)";
       string size=array?"ivec3(24,16,2)":"ivec2(24,16)";
       string fs=ver+"uniform "+prefix+"sampler2DMS"+(array?"Array":"")+" ink;uniform int sampleNo;uniform int filled;"+
               (array?"uniform int slice;":"")+"out vec4 color;void main(){bool match=all(equal(textureSize(ink),"+size+
               "))&&all(equal(texelFetch(ink,"+coord+",sampleNo),"+vt+"("+expected+")));color=match?vec4(0,1,0,1):vec4(1,0,0,1);}";
       reader=program(v4,fs);uniform(location5(reader,"ink"),0);
       index=location5(reader,"sampleNo");filled=location5(reader,"filled");if(array)layer=location5(reader,"slice");
    }
    for(int count:{1,2,4,8}){
       printf("fmt=%x samples=%d\n",internal,count);
       U id=0,f=0;createFB(1,&f);fb(GL_FRAMEBUFFER,f);
       if(rb){
          FN(GENRENDERBUFFERS,GenRenderbuffers)(1,&id);bindRB(target,id);
          FN(RENDERBUFFERSTORAGEMULTISAMPLE,RenderbufferStorageMultisample)(target,count,internal,24,16);
       }else{
          glGenTextures(1,&id);glBindTexture(target,id);
          if(array)FN(TEXIMAGE3DMULTISAMPLE,TexImage3DMultisample)(target,count,internal,24,16,2,GL_TRUE);
          else FN(TEXIMAGE2DMULTISAMPLE,TexImage2DMultisample)(target,count,internal,24,16,GL_TRUE);
       }
       E err=glGetError();
       if(err){printf("allocation=0x%x\n",err);++rejected;}
       else{
          ++surfaces;
          I actual=-1;
          if(rb)FN(GETRENDERBUFFERPARAMETERIV,GetRenderbufferParameteriv)(target,GL_RENDERBUFFER_INTERNAL_FORMAT,&actual);
          else glGetTexLevelParameteriv(target,0,GL_TEXTURE_INTERNAL_FORMAT,&actual);
          ok("logical format");require(E(actual)==internal,"storage");
          for(int z=0;z<(array?2:1);z++){
              if(rb)FN(FRAMEBUFFERRENDERBUFFER,FramebufferRenderbuffer)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,target,id);
              else if(array)FN(FRAMEBUFFERTEXTURELAYER,FramebufferTextureLayer)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,id,0,z);
              else attach(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,target,id,0);
              ok("attachment");require(status(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"complete");
              glGetIntegerv(GL_SAMPLES,&actual);require(actual==count,"sample count");
              F pos[8][2]={};
              for(int k=0;k<count;k++){
                  FN(GETMULTISAMPLEFV,GetMultisamplefv)(GL_SAMPLE_POSITION,k,pos[k]);
                  for(F val:pos[k])require(val>=0&&val<=1,"sample bounds");
                  for(int j=0;j<k;j++)require(memcmp(pos[k],pos[j],sizeof pos[k])!=0,"unique positions");
                  ++positions;
              }
              ok("positions");glViewport(0,0,24,16);glEnable(GL_MULTISAMPLE);
              I si[4]={};U ui[4]={};
              if(sign)FN(CLEARBUFFERIV,ClearBufferiv)(GL_COLOR,0,si);
              else FN(CLEARBUFFERUIV,ClearBufferuiv)(GL_COLOR,0,ui);
              ok("integer clear");
              glEnable(GL_SAMPLE_MASK);mask(0,rb?~0u:z?0xaau:0x55u);
              use(writer);draw5();glDisable(GL_SAMPLE_MASK);
          }
          if(rb){
             U tex=0,out=0;glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
             E layout=lanes==1?GL_RED_INTEGER:lanes==2?GL_RG_INTEGER:GL_RGBA_INTEGER;
             glTexImage2D(GL_TEXTURE_2D,0,internal,24,16,0,layout,sign?GL_INT:GL_UNSIGNED_INT,nullptr);ok("resolve storage");
             createFB(1,&out);fb(GL_DRAW_FRAMEBUFFER,out);attach(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
             require(status(GL_DRAW_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"resolve completeness");
             FN(BLITFRAMEBUFFER,BlitFramebuffer)(0,0,24,16,0,0,24,16,GL_COLOR_BUFFER_BIT,GL_NEAREST);ok("resolve");
             fb(GL_FRAMEBUFFER,out);U read[4]={};
             glReadPixels(7,9,1,1,layout,sign?GL_INT:GL_UNSIGNED_INT,read);ok("integer read");
             U expect=sign?(0u-value):value;
             for(int j=0;j<lanes;j++){
                 if(read[j]!=expect)printf("lane=%d got=%x want=%x\n",j,read[j],expect);
                 require(read[j]==expect,"typed resolve");
             }
             ++frames;fb(GL_FRAMEBUFFER,0);dropFB(1,&out);glDeleteTextures(1,&tex);
          }else{
             fb(GL_FRAMEBUFFER,0);glViewport(0,0,96,96);use(reader);
             for(int z=0;z<(array?2:1);z++){
                if(array)uniform(layer,z);
                for(int k=0;k<count;k++){
                    uniform(index,k);uniform(filled,(k%2)==z?1:0);
                    zero4();draw5();pixel(35,31,0,255,0);++frames;
                }
             }
          }
       }
       fb(GL_FRAMEBUFFER,0);dropFB(1,&f);
       if(rb)FN(DELETERENDERBUFFERS,DeleteRenderbuffers)(1,&id);else glDeleteTextures(1,&id);
       ok("release surface");
    }
    use(0);if(reader)FN(DELETEPROGRAM,DeleteProgram)(reader);
 }
 require(!rejected&&surfaces==12,"integer sample storage");
 FN(DELETEPROGRAM,DeleteProgram)(writer);
 FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);U vb=U(source);FN(DELETEBUFFERS,DeleteBuffers)(1,&vb);
 ok("cleanup");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"drop");
 printf("PASS mscolor152 %s surfaces=%u positions=%u checks=%u\n",argv[1],surfaces,positions,frames);
}
