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
 bool sparse=mode=="sparse";
 bool err=mode=="errors",arr=mode=="array",bind=mode=="bind",bcast=mode=="color",old=mode=="120";
 string ver=core?"#version 150 core\n":"#version 150 compatibility\n";
 auto bindColor=FN(BINDFRAGDATALOCATION,BindFragDataLocation);
 auto location=FN(GETFRAGDATALOCATION,GetFragDataLocation);
 U p=FN(CREATEPROGRAM,CreateProgram)();
 if(err){
    require(location(p,"x")==-1&&glGetError()==GL_INVALID_OPERATION,"before link");
    bindColor(p,0,"gl_FragData");require(glGetError()==GL_INVALID_OPERATION,"reserved output");
    bindColor(p,8,"foo");require(glGetError()==GL_INVALID_VALUE,"limit");
    FN(BINDATTRIBLOCATION,BindAttribLocation)(p,2,"gl_reserved");require(glGetError()==GL_INVALID_OPERATION,"reserved attribute");
    auto reject=[&](string text){
       U s=FN(CREATESHADER,CreateShader)(GL_FRAGMENT_SHADER);string src=ver+text;
       const char *q=src.c_str();FN(SHADERSOURCE,ShaderSource)(s,1,&q,nullptr);FN(COMPILESHADER,CompileShader)(s);
       I compiled=-1;FN(GETSHADERIV,GetShaderiv)(s,GL_COMPILE_STATUS,&compiled);
       FN(DELETESHADER,DeleteShader)(s);require(compiled==0,"reject invalid GLSL");
    };
    reject("out vec4 q;void main(){gl_FragColor=q=vec4(1.0);}");
    reject("void main(){gl_FragColor=vec4(1.0);gl_FragData[0]=vec4(1.0);}");
    reject("out mat2 q;void main(){q=mat2(1.0);}");
    reject("out bool q;void main(){q=true;}");
    reject("void main(){gl_FragData[8]=vec4(1.0);}");
    if(core)reject("void main(){gl_FragData[1]=vec4(0.0);}");
 }else{
    U vao=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
    setup();I buffer=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&buffer);glViewport(0,0,16,16);
    U fb=0,t[4];FN(GENFRAMEBUFFERS,GenFramebuffers)(1,&fb);FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,fb);
    glGenTextures(4,t);
    for(int k=0;k<4;k++){
       glBindTexture(GL_TEXTURE_2D,t[k]);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,16,16,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
       FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0+k,GL_TEXTURE_2D,t[k],0);
    }
    E targets[]={GL_COLOR_ATTACHMENT3,GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT2,GL_COLOR_ATTACHMENT1};
    FN(DRAWBUFFERS,DrawBuffers)(4,targets);
    require(FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"complete");
    glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);ok("targets");
    if(sparse){E to[]={GL_NONE,targets[1],GL_NONE,targets[3]};FN(DRAWBUFFERS,DrawBuffers)(4,to);}
    auto stage=[&](E t,const string& src){U s=shader(t,src);FN(ATTACHSHADER,AttachShader)(p,s);FN(DELETESHADER,DeleteShader)(s);};
    if(old)ver="#version 120\n";
    stage(GL_VERTEX_SHADER,ver+(old?"attribute":"in")+" vec2 pos;void main(){gl_Position=vec4(pos,0.0,1.0);}");
    FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");
    string f=ver;
    if(arr||bind){
       f+="out vec4 result[3];out vec4 lead;void main(){lead=vec4(1.0);for(int i=0;i<result.length();++i)result[i]=vec4(0.25*float(i+1));";
       bindColor(p,0,"lead");
       if(bind)bindColor(p,1,"result");
    }else if(bcast)f+="void main(){gl_FragColor=vec4(0.5);";
    else if(sparse)f+="void main(){gl_FragData[1]=vec4(0.25);gl_FragData[3]=vec4(0.75);";
    else f+="void main(){gl_FragData[0]=vec4(1.0);gl_FragData[1]=vec4(0.25);gl_FragData[2]=vec4(0.5);gl_FragData[3]=vec4(0.75);";
    f+="if(gl_FragCoord.x<8.0)return;";
    f+=sparse?"gl_FragData[3].x=1.0;}":arr||bind?"result[1].x=1.0;}":bcast?"gl_FragColor.x=1.0;}":"gl_FragData[2].x=1.0;}";
    stage(GL_FRAGMENT_SHADER,f);
    auto link=[&](bool expected){
       FN(LINKPROGRAM,LinkProgram)(p);I linked=-1;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&linked);
       if(!linked&&expected){char log[2048]={};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,sizeof log,nullptr,log);puts(log);}
       require(linked==expected,"link result");
    };
    if(bind){
       bindColor(p,6,"result");link(false);
       bindColor(p,0,"result");link(false);
       bindColor(p,1,"result");
    }
    link(true);
    require(location(p,"gl_FragColor")==-1&&location(p,"gl_FragData")==-1,"builtin query");
    if(arr||bind){
       require(location(p,"lead")==0&&location(p,"result")==1&&location(p,"result[0]")==1&&location(p,"result[2]")==3&&location(p,"result[3]")==-1,"array queries");
       bindColor(p,4,"result");require(location(p,"result")==1,"binding pending");
    }
    FN(USEPROGRAM,UseProgram)(p);draw5();
    for(int j=0;j<4;j++){
       glReadBuffer(targets[j]);
       for(int x:{3,12}){
          unsigned char v[4]={};glReadPixels(x,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,v);
          int base=bcast?128:j==0?255:j==1?64:j==2?128:191,red=x>=8&&(sparse?j==3:bcast||j==2)?255:base;
          bool good=v[0]==red&&v[1]==base&&v[2]==base&&v[3]==base;
          if(sparse&&j%2==0)good=!v[0]&&!v[1]&&!v[2]&&v[3]==255;
          if(!good)printf("j=%d x=%d got=%u,%u,%u,%u want=%d,%d\n",j,x,v[0],v[1],v[2],v[3],red,base);
          require(good,"MRT values");
       }
    }
    FN(USEPROGRAM,UseProgram)(0);FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,0);
    FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&fb);glDeleteTextures(4,t);
    U b=U(buffer);FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);FN(DELETEBUFFERS,DeleteBuffers)(1,&b);
 }
 FN(DELETEPROGRAM,DeleteProgram)(p);ok("release");
 require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS mrt121 %s pixels=%d\n",argv[1],err?0:8);
}
