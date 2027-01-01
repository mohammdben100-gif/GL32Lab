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
 int checks=0,frames=0;
 auto check=[&](bool good,const char* key){require(good,key);++checks;};
 auto err=[&](E e){E actual=glGetError();if(actual!=e)printf("error=%04x expected=%04x\n",actual,e);check(e==actual&&glGetError()==0,"error code");};
 auto cp=FN(CREATEPROGRAM,CreateProgram);auto cs=FN(CREATESHADER,CreateShader);
 auto sp=FN(ISPROGRAM,IsProgram);auto ss=FN(ISSHADER,IsShader);
 auto dp=FN(DELETEPROGRAM,DeleteProgram);auto ds=FN(DELETESHADER,DeleteShader);
 auto qp=FN(GETPROGRAMIV,GetProgramiv);auto qs=FN(GETSHADERIV,GetShaderiv);
 auto src=FN(SHADERSOURCE,ShaderSource);auto get=FN(GETSHADERSOURCE,GetShaderSource);
 auto compile=FN(COMPILESHADER,CompileShader);auto link=FN(LINKPROGRAM,LinkProgram);
 auto attach=FN(ATTACHSHADER,AttachShader);auto detach=FN(DETACHSHADER,DetachShader);
 auto attached=FN(GETATTACHEDSHADERS,GetAttachedShaders);
 auto ps=FN(GETPROGRAMINFOLOG,GetProgramInfoLog);auto sh=FN(GETSHADERINFOLOG,GetShaderInfoLog);
 auto use=FN(USEPROGRAM,UseProgram);
 U vao;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 setup();I vb;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&vb);
 string ver=core?"#version 150 core\n":"#version 150 compatibility\n";
 string vs=ver+"in vec2 pos;void main(){gl_Position=vec4(pos,0,1);}";
 string fs=ver+"out vec4 color;void main(){color=vec4(0,1,0,1);}";
 auto draw=[&]{zero4();draw5();pixel(31,45,0,255,0);++frames;};
 auto text=[&](auto query,string expected){
    for(int cap:{0,1,3,17,512}){
        char out[514];memset(out,'!',sizeof out);I len=84;query(cap,&len,out+1);err(0);
        int want=cap?std::min<int>(cap-1,expected.size()):0;
        check(len==want&&out[0]=='!'&&out[cap+1]=='!',"length");
        if(cap)check(out[want+1]==0&&string(out+1)==expected.substr(0,want),"prefix");
    }
    char c='!';I n=99;query(-1,&n,&c);err(GL_INVALID_VALUE);check(n==99&&c=='!',"invalid length");
 };
 if(mode=="empty"||mode=="source"||mode=="type"||mode=="logs"||mode=="life"){
    U p=cp(),v=cs(GL_VERTEX_SHADER);I n=-1;
    check(sp(p)&&ss(v)&&!ss(p)&&!sp(v)&&!sp(0)&&!ss(0),"namespace");
    if(mode=="empty"){
        qs(v,GL_SHADER_SOURCE_LENGTH,&n);check(n==0,"no source");
        qs(v,GL_INFO_LOG_LENGTH,&n);check(n==0,"no shader log");
        qp(p,GL_INFO_LOG_LENGTH,&n);check(n==0,"no program log");
        text([&](int cap,I* len,char* out){get(v,cap,len,out);},"");
        text([&](int cap,I* len,char* out){ps(p,cap,len,out);},"");
        text([&](int cap,I* len,char* out){sh(v,cap,len,out);},"");
    }else if(mode=="source"){
        const char* strings[]={ver.c_str(),"in vec2 pos;garbage","void main(){gl_Position=vec4(pos,0,1);}"};
        I lengths[]={-1,12,-1};src(v,3,strings,lengths);err(0);
        qs(v,GL_SHADER_SOURCE_LENGTH,&n);check(n==I(vs.size()+1),"length");
        text([&](int cap,I* len,char* out){get(v,cap,len,out);},vs);
        compile(v);qs(v,GL_COMPILE_STATUS,&n);check(n,"compiled");
        qs(v,GL_INFO_LOG_LENGTH,&n);check(n==0,"empty compile log");
    }else if(mode=="type"){
        n=124;qs(p,GL_SHADER_TYPE,&n);err(GL_INVALID_OPERATION);check(n==124,"wrong shader");
        qp(v,GL_LINK_STATUS,&n);err(GL_INVALID_OPERATION);check(n==124,"wrong program");
        qp(~0u,GL_LINK_STATUS,&n);err(GL_INVALID_VALUE);qs(~0u,GL_SHADER_TYPE,&n);err(GL_INVALID_VALUE);
        I len=23;char out='!';get(p,1,&len,&out);err(GL_INVALID_OPERATION);
        ps(v,1,&len,&out);err(GL_INVALID_OPERATION);check(out=='!'&&len==23,"type guard");
        attach(v,v);err(GL_INVALID_OPERATION);attach(p,p);err(GL_INVALID_OPERATION);
        dp(v);err(GL_INVALID_OPERATION);ds(p);err(GL_INVALID_OPERATION);
        check(sp(p)&&ss(v),"preserve");
    }else if(mode=="logs"){
        const char* bad="#version 150\nvoid main(){gl_Position = ;}";
        src(v,1,&bad,nullptr);compile(v);qs(v,GL_COMPILE_STATUS,&n);check(!n,"compile failed");
        auto verify=[&](auto query,auto info,U id){
            I size=-1;query(id,GL_INFO_LOG_LENGTH,&size);check(size>1&&size<65536,"log length");
            std::vector<char> out(size+1,'!');I len=0;info(id,size,&len,out.data());ok("log");
            check(len==size-1&&out[len]==0&&out[size]=='!',"guarded log");
            text([&](int cap,I* ret,char* dest){info(id,cap,ret,dest);},out.data());
        };
        verify(qs,sh,v);attach(p,v);link(p);qp(p,GL_LINK_STATUS,&n);check(n==0,"link failed");
        verify(qp,ps,p);detach(p,v);
    }else{
        auto f=shader(GL_FRAGMENT_SHADER,fs);const char* code=vs.c_str();
        src(v,1,&code,nullptr);compile(v);attach(p,v);attach(p,f);attach(p,f);err(GL_INVALID_OPERATION);
        U list[3]={0,0,123};attached(p,2,&n,list);
        check(n==2&&list[0]!=list[1]&&list[2]==123&&(list[0]==v||list[1]==v)&&(list[0]==f||list[1]==f),"attached");
        FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");link(p);qp(p,GL_LINK_STATUS,&n);check(n,"linked");use(p);
        I cap=-1;qp(p,GL_ACTIVE_ATTRIBUTES,&cap);check(cap==1,"attribute count");
        char buf[6]={};I size=-1;E ty=0;
        FN(GETACTIVEATTRIB,GetActiveAttrib)(p,0,6,&n,&size,&ty,buf);
        check(n==3&&size==1&&ty==GL_FLOAT_VEC2&&string(buf)=="pos","attr");
        ds(v);ds(f);check(ss(v)&&ss(f),"pending shaders");
        detach(p,f);check(!ss(f)&&ss(v),"detach");
        attached(p,2,&n,list);check(n==1&&list[0]==v,"one left");
        draw();dp(p);check(sp(p),"pending program");qp(p,GL_DELETE_STATUS,&n);check(n,"delete flag");
        draw();use(0);check(!sp(p)&&!ss(v),"released");p=v=0;
    }
    dp(p);ds(v);ok("release objects");
 }else{
    U p=program(vs,ver+(mode=="row"?"layout(std140,row_major)":"layout(std140)")+" uniform Palette {vec4 ink;mat2 basis;};uniform vec2 shift[2];out vec4 color;"
        "void main(){color=ink+vec4(shift[0]+shift[1]+basis[0]+basis[1],0,0);}");
    auto indices=FN(GETUNIFORMINDICES,GetUniformIndices);
    auto many=FN(GETACTIVEUNIFORMSIV,GetActiveUniformsiv);
    auto one=FN(GETACTIVEUNIFORMNAME,GetActiveUniformName);
    auto block=FN(GETUNIFORMBLOCKINDEX,GetUniformBlockIndex);
    auto fields=FN(GETACTIVEUNIFORMBLOCKIV,GetActiveUniformBlockiv);
    auto name=FN(GETACTIVEUNIFORMBLOCKNAME,GetActiveUniformBlockName);
    const char* names[]={"ink","basis","shift[0]","shift","absent"};
    U ids[6]={0,0,0,0,0,128};indices(p,5,names,ids);err(0);
    check(ids[0]<3&&ids[1]<3&&ids[2]<3&&ids[3]==ids[2]&&ids[4]==GL_INVALID_INDEX&&ids[5]==128,"indices");
    if(mode=="indices"){
        for(int offset=0;offset<3;offset++){
            U list[]={ids[1],ids[0],ids[2]};list[offset]=GL_INVALID_INDEX;
            I data[3]={42,43,44};many(p,3,list,GL_UNIFORM_TYPE,data);err(GL_INVALID_VALUE);
            check(data[0]==42&&data[1]==43&&data[2]==44,"atomic invalid query");
        }
        I data[3]={41,42,43};many(p,3,ids,GL_TEXTURE_2D,data);err(GL_INVALID_ENUM);check(data[0]==41&&data[2]==43,"enum");
    }else if(mode=="zero"){
        I output=99;many(p,0,nullptr,GL_TEXTURE_2D,&output);err(GL_INVALID_ENUM);check(output==99,"zero guard");
        many(p,0,nullptr,GL_UNIFORM_TYPE,&output);err(0);check(output==99,"empty query");
        many(p,-1,ids,GL_UNIFORM_TYPE,&output);err(GL_INVALID_VALUE);
    }else{
        U idx=block(p,"Palette");check(idx!=GL_INVALID_INDEX&&block(p,"none")==GL_INVALID_INDEX,"block");
        text([&](int cap,I* ret,char* dst){name(p,idx,cap,ret,dst);},"Palette");
        for(int j=0;j<3;j++)text([&](int cap,I* ret,char* dst){one(p,ids[j],cap,ret,dst);},names[j]);
        auto field=[&](E key,I expect){I out[2]={-51,62};fields(p,idx,key,out);err(0);check(out[0]==expect&&out[1]==62,"field");};
        field(GL_UNIFORM_BLOCK_DATA_SIZE,48);field(GL_UNIFORM_BLOCK_NAME_LENGTH,8);field(GL_UNIFORM_BLOCK_ACTIVE_UNIFORMS,2);
        field(GL_UNIFORM_BLOCK_REFERENCED_BY_VERTEX_SHADER,0);field(GL_UNIFORM_BLOCK_REFERENCED_BY_FRAGMENT_SHADER,1);
        field(GL_UNIFORM_BLOCK_REFERENCED_BY_GEOMETRY_SHADER,0);
        auto members=[&](E key,I a,I b,I c){I out[4]={-5,-5,-5,61};many(p,3,ids,key,out);err(0);
           if(out[0]!=a||out[1]!=b||out[2]!=c)printf("key=%x got=%d,%d,%d\n",key,out[0],out[1],out[2]);
           check(out[0]==a&&out[1]==b&&out[2]==c&&out[3]==61,"metadata");};
        members(GL_UNIFORM_OFFSET,0,16,-1);members(GL_UNIFORM_MATRIX_STRIDE,0,16,-1);members(GL_UNIFORM_ARRAY_STRIDE,0,0,-1);
        members(GL_UNIFORM_BLOCK_INDEX,idx,idx,-1);members(GL_UNIFORM_SIZE,1,1,2);members(GL_UNIFORM_NAME_LENGTH,4,6,9);
        members(GL_UNIFORM_IS_ROW_MAJOR,0,mode=="row"?1:0,0);members(GL_UNIFORM_TYPE,GL_FLOAT_VEC4,GL_FLOAT_MAT2,GL_FLOAT_VEC2);
        I out[3]={-1,-1,44};fields(p,idx,GL_UNIFORM_BLOCK_ACTIVE_UNIFORM_INDICES,out);err(0);
        check(((out[0]==I(ids[0])&&out[1]==I(ids[1]))||(out[1]==I(ids[0])&&out[0]==I(ids[1])))&&out[2]==44,"members");
    }
    drop(p);
 }
 FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);U saved=U(vb);FN(DELETEBUFFERS,DeleteBuffers)(1,&saved);
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS objects170 %s checks=%d frames=%d\n",argv[1],checks,frames);
}
