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
 U vao;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 setup();I source;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&source);
 string ver=core?"#version 150 core\n":"#version 150 compatibility\n";
 int checks=0,frames=0;
 auto check=[&](bool good,const char* key){require(good,key);++checks;};
 auto err=[&](E e){auto v=glGetError();if(v!=e)printf("error=%04x wanted=%04x\n",v,e);check(e==v&&glGetError()==0,"error");};
 auto draw=[&](bool good){zero4();draw5();pixel(32,43,good?0:255,good?255:0,0);++frames;};
 auto make=[&](string ty,string expr){return program(v4,ver+"uniform "+ty+" data169[3];uniform int mark169;out vec4 color;"
   "void main(){color=(mark169==91&&"+expr+")?vec4(0,1,0,1):vec4(1,0,0,1);}");};
 auto find=FN(GETUNIFORMLOCATION,GetUniformLocation);
 auto slots=[&](U p){
    I loc=find(p,"data169");check(loc>=0&&loc==find(p,"data169[0]"),"alias");
    check(find(p,"data169[3]")==-1&&find(p,"data169[-1]")==-1,"outside");
    for(int j=0;j<3;j++)check(find(p,("data169["+std::to_string(j)+"]").c_str())==loc+j,"locations");
    I mark=find(p,"mark169");check(mark>=0,"marker");FN(UNIFORM1I,Uniform1i)(mark,91);ok("marker");
    return loc;
 };
 int width=mode[1]-'0';
 auto run=[&](auto scalar,auto single,auto many,auto read){
    using T=decltype(scalar);
    bool fp=std::is_same_v<T,F>,positive=std::is_same_v<T,U>;
    string type=fp?"float":positive?"uint":"int";
    if(width>1)type=string(fp?"vec":positive?"uvec":"ivec")+std::to_string(width);
    string condition="true";T values[16]={};
    for(int j=0;j<3;j++)for(int n=0;n<width;n++){
        int i=j*width+n;
        values[i]=fp?T((i-6)*.25):positive?T(0xffffffffu-i*0x01010101u):T(-2000000011+i*173);
        string ref="data169["+std::to_string(j)+"]";
        if(width>1)ref+="."+string(1,"xyzw"[n]);
        condition+="&&"+ref+"=="+std::to_string(values[i])+(positive?"u":"");
    }
    U p=make(type,condition);I loc=slots(p);
    auto verify=[&](int j,bool zero){
        T out[6]={T(19),T(19),T(19),T(19),T(19),T(19)};
        read(p,loc+j,out+1);ok("read");
        check(out[0]==19&&out[width+1]==19,"bounds");
        for(int k=0;k<width;k++)check(out[k+1]==(zero?T(0):values[j*width+k]),"vector values");
    };
    for(int j=0;j<3;j++)verify(j,true);
    single(loc+1,values+width);ok("single");verify(0,true);verify(1,false);verify(2,true);draw(false);
    many(loc,3,values);ok("array");draw(true);
    for(int j=0;j<3;j++)verify(j,false);
    many(loc+2,2,values+2*width);ok("tail");verify(2,false);draw(true);
    many(loc,-1,values);err(GL_INVALID_VALUE);
    many(-1,1,values);err(0);
    if(fp)FN(UNIFORM1UI,Uniform1ui)(loc,18);else FN(UNIFORM1F,Uniform1f)(loc,18.f);err(GL_INVALID_OPERATION);
    T edge[4]={};if(positive)edge[0]=T(0x80000000u);else if(!fp)edge[0]=T(-2147483647-1);else edge[0]=T(0.5);
    single(loc,edge);T got[4]={};read(p,loc,got);ok("boundary");check(!memcmp(edge,got,width*sizeof(T)),"bit pattern");draw(false);
    single(loc,values);draw(true);
    auto prev=counters5();many(loc,3,values);draw(true);auto end=counters5();
    check(prev.uploads==end.uploads&&prev.compiled==end.compiled,"unchanged");
    drop(p);
 };
 if(mode[0]=='f'){
    if(width==1)run(F(0),[&](I loc,const F* v){FN(UNIFORM1F,Uniform1f)(loc,v[0]);},FN(UNIFORM1FV,Uniform1fv),FN(GETUNIFORMFV,GetUniformfv));
    if(width==2)run(F(0),[&](I loc,const F* v){FN(UNIFORM2F,Uniform2f)(loc,v[0],v[1]);},FN(UNIFORM2FV,Uniform2fv),FN(GETUNIFORMFV,GetUniformfv));
    if(width==3)run(F(0),[&](I loc,const F* v){FN(UNIFORM3F,Uniform3f)(loc,v[0],v[1],v[2]);},FN(UNIFORM3FV,Uniform3fv),FN(GETUNIFORMFV,GetUniformfv));
    if(width==4)run(F(0),[&](I loc,const F* v){FN(UNIFORM4F,Uniform4f)(loc,v[0],v[1],v[2],v[3]);},FN(UNIFORM4FV,Uniform4fv),FN(GETUNIFORMFV,GetUniformfv));
 }
 if(mode[0]=='i'){
    if(width==1)run(I(0),[&](I loc,const I* v){FN(UNIFORM1I,Uniform1i)(loc,v[0]);},FN(UNIFORM1IV,Uniform1iv),FN(GETUNIFORMIV,GetUniformiv));
    if(width==2)run(I(0),[&](I loc,const I* v){FN(UNIFORM2I,Uniform2i)(loc,v[0],v[1]);},FN(UNIFORM2IV,Uniform2iv),FN(GETUNIFORMIV,GetUniformiv));
    if(width==3)run(I(0),[&](I loc,const I* v){FN(UNIFORM3I,Uniform3i)(loc,v[0],v[1],v[2]);},FN(UNIFORM3IV,Uniform3iv),FN(GETUNIFORMIV,GetUniformiv));
    if(width==4)run(I(0),[&](I loc,const I* v){FN(UNIFORM4I,Uniform4i)(loc,v[0],v[1],v[2],v[3]);},FN(UNIFORM4IV,Uniform4iv),FN(GETUNIFORMIV,GetUniformiv));
 }
 if(mode[0]=='u'){
    if(width==1)run(U(0),[&](I loc,const U* v){FN(UNIFORM1UI,Uniform1ui)(loc,v[0]);},FN(UNIFORM1UIV,Uniform1uiv),FN(GETUNIFORMUIV,GetUniformuiv));
    if(width==2)run(U(0),[&](I loc,const U* v){FN(UNIFORM2UI,Uniform2ui)(loc,v[0],v[1]);},FN(UNIFORM2UIV,Uniform2uiv),FN(GETUNIFORMUIV,GetUniformuiv));
    if(width==3)run(U(0),[&](I loc,const U* v){FN(UNIFORM3UI,Uniform3ui)(loc,v[0],v[1],v[2]);},FN(UNIFORM3UIV,Uniform3uiv),FN(GETUNIFORMUIV,GetUniformuiv));
    if(width==4)run(U(0),[&](I loc,const U* v){FN(UNIFORM4UI,Uniform4ui)(loc,v[0],v[1],v[2],v[3]);},FN(UNIFORM4UIV,Uniform4uiv),FN(GETUNIFORMUIV,GetUniformuiv));
 }
 if(mode[0]=='m'){
    int c=width,r=mode[2]-'0',sz=c*r;
    string type="mat"+std::to_string(c)+(r==c?"":"x"+std::to_string(r)),condition="true";
    F values[64]={},transpose[64]={};
    for(int j=0;j<3;j++)for(int x=0;x<c;x++)for(int y=0;y<r;y++){
        int v=1+j*20+x*4+y;
        values[j*sz+x*r+y]=transpose[j*sz+y*c+x]=F(v);
        condition+="&&data169["+std::to_string(j)+"]["+std::to_string(x)+"]["+std::to_string(y)+"]=="+std::to_string(v)+".0";
    }
    U p=make(type,condition);I loc=slots(p);auto read=FN(GETUNIFORMFV,GetUniformfv);
    void (APIENTRY *set)(GLint,GLsizei,GLboolean,const GLfloat*)=nullptr;
    if(mode=="m22")set=FN(UNIFORMMATRIX2FV,UniformMatrix2fv);
    if(mode=="m23")set=FN(UNIFORMMATRIX2X3FV,UniformMatrix2x3fv);
    if(mode=="m24")set=FN(UNIFORMMATRIX2X4FV,UniformMatrix2x4fv);
    if(mode=="m32")set=FN(UNIFORMMATRIX3X2FV,UniformMatrix3x2fv);
    if(mode=="m33")set=FN(UNIFORMMATRIX3FV,UniformMatrix3fv);
    if(mode=="m34")set=FN(UNIFORMMATRIX3X4FV,UniformMatrix3x4fv);
    if(mode=="m42")set=FN(UNIFORMMATRIX4X2FV,UniformMatrix4x2fv);
    if(mode=="m43")set=FN(UNIFORMMATRIX4X3FV,UniformMatrix4x3fv);
    if(mode=="m44")set=FN(UNIFORMMATRIX4FV,UniformMatrix4fv);
    require(set!=nullptr,"setter");
    auto compare=[&](int j,bool zero){F out[18];for(F& v:out)v=-88;
        read(p,loc+j,out+1);ok("matrix");check(out[0]==-88&&out[sz+1]==-88,"matrix guard");
        for(int k=0;k<sz;k++)check(out[k+1]==(zero?0:values[j*sz+k]),"matrix data");
    };
    compare(0,true);set(loc+1,2,GL_TRUE,transpose+sz);ok("partial");
    compare(0,true);compare(1,false);compare(2,false);draw(false);
    set(loc,3,GL_FALSE,values);ok("full");draw(true);
    for(int j=0;j<3;j++)compare(j,false);
    auto a=counters5();set(loc,3,GL_TRUE,transpose);draw(true);auto z=counters5();
    check(a.uploads==z.uploads&&a.compiled==z.compiled,"transpose cache");
    set(loc+2,2,GL_TRUE,transpose+2*sz);compare(2,false);draw(true);
    set(loc,-1,0,values);err(GL_INVALID_VALUE);
    FN(UNIFORM4FV,Uniform4fv)(loc,1,values);err(GL_INVALID_OPERATION);compare(0,false);
    drop(p);
 }
 require(frames>0,"case");FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);U vb=U(source);FN(DELETEBUFFERS,DeleteBuffers)(1,&vb);
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS uniforms169 %s checks=%d frames=%d\n",argv[1],checks,frames);
}
