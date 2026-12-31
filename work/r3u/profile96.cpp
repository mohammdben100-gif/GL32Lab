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
 bool core=string(argv[1])=="core";
 int a[]={0x2091,3,0x2092,2,0x9126,core?1:2,0};
 require(create&&wglMakeCurrent(nullptr,nullptr),"creator");
 auto rc=create(w.dc,nullptr,a);
 require(rc&&wglMakeCurrent(w.dc,rc),"candidate");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx&&counters5().vendor==0x8086,"Intel D3D");
 unsigned checks=0,errors=0;
 auto check=[&](const char* op,E key,E expected,bool value=true){
    E err=glGetError();++checks;
    if(err!=expected||!value){++errors;printf("%s %04x error=%04x wanted=%04x data_ok=%d\n",op,key,err,expected,int(value));}
 };
 auto si=FN(GETSTRINGI,GetStringi);
 I count=-1;glGetIntegerv(GL_NUM_EXTENSIONS,&count);check("count",GL_NUM_EXTENSIONS,0,count>=0&&count<2048);
 string all;
 for(int i=0;i<count&&i<2048;++i){
    auto s=si(GL_EXTENSIONS,i);check("index",i,0,s&&*s);
    if(s){if(i)all+=" ";all+=(const char*)s;}
 }
 auto list=glGetString(GL_EXTENSIONS);
 check("list",GL_EXTENSIONS,core?GL_INVALID_ENUM:0,core?!list:(list&&all==(const char*)list));
 check("range",GL_EXTENSIONS,GL_INVALID_VALUE,!si(GL_EXTENSIONS,count));
 check("name",GL_RENDERER,GL_INVALID_ENUM,!si(GL_RENDERER,0));
 for(E key:{GL_LIGHTING,GL_LIGHT3,GL_TEXTURE_2D,GL_COLOR_SUM,GL_FOG,GL_ALPHA_TEST,GL_NORMALIZE,GL_MAP1_VERTEX_3,GL_CLIP_DISTANCE0,GL_CLIP_DISTANCE7,GL_BLEND}){
    E err=core&&key!=GL_CLIP_DISTANCE0&&key!=GL_CLIP_DISTANCE7&&key!=GL_BLEND?GL_INVALID_ENUM:0;
    glEnable(key);check("enable",key,err);
    GLboolean on=glIsEnabled(key);check("is",key,err,err||on==1);
    I val=-11;glGetIntegerv(key,&val);check("enabled",key,err,val==(err?-11:1));
    glDisable(key);check("disable",key,err);
    on=glIsEnabled(key);check("is_off",key,err,err||on==0);
 }
 auto get64=FN(GETINTEGER64V,GetInteger64v);
 auto query=[&](E key,unsigned size,bool invalid){
    auto test=[&](auto fn,auto sentinel,const char* name){
      std::array<decltype(sentinel),18> v;v.fill(sentinel);
      fn(key,v.data()+1);
      bool ok=v[0]==sentinel;
      for(unsigned i=1;i<v.size();++i)ok&=((v[i]!=sentinel)==(!invalid&&i<=size));
      check(name,key,invalid?GL_INVALID_ENUM:0,ok);
    };
    test(glGetBooleanv,GLboolean(197),"bool");test(glGetDoublev,GLdouble(-173),"double");
    test(glGetFloatv,GLfloat(-173),"float");test(glGetIntegerv,GLint(-173),"int");test(get64,GLint64(-173),"long");
 };
 query(0xface,0,true);
 query(GL_MATRIX_MODE,1,core);query(GL_MODELVIEW_MATRIX,16,core);query(GL_CURRENT_COLOR,4,core);
 query(GL_VERTEX_ARRAY,1,core);query(GL_CURRENT_NORMAL,3,core);query(GL_CURRENT_RASTER_COLOR,4,core);
 query(GL_LIGHT_MODEL_AMBIENT,4,core);query(GL_CURRENT_TEXTURE_COORDS,4,core);
 query(GL_MAX_CLIP_DISTANCES,1,false);query(GL_VIEWPORT,4,false);query(GL_TEXTURE_BINDING_2D,1,false);
 query(GL_DEPTH_RANGE,2,false);query(GL_COLOR_CLEAR_VALUE,4,false);query(GL_POINT_SIZE,1,false);
 glEnable(0xface);
 GLboolean sentinel=11;glGetBooleanv(0xface,&sentinel);check("pending",0xface,GL_INVALID_ENUM,sentinel==11);
 require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("profile96 %s checks=%u errors=%u\n",argv[1],checks,errors);
 require(!errors,"profile semantics");
 printf("PASS profile96 %s\n",argv[1]);
}
