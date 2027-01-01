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
 U vao[2],vbo;FN(GENVERTEXARRAYS,GenVertexArrays)(2,vao);auto use=FN(BINDVERTEXARRAY,BindVertexArray);use(vao[0]);
 setup();I source;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&source);
 FN(GENBUFFERS,GenBuffers)(1,&vbo);auto bind=FN(BINDBUFFER,BindBuffer);bind(GL_ARRAY_BUFFER,vbo);
 auto ptr=FN(VERTEXATTRIBIPOINTER,VertexAttribIPointer);
 auto pf=FN(VERTEXATTRIBPOINTER,VertexAttribPointer);
 auto get=FN(GETVERTEXATTRIBPOINTERV,GetVertexAttribPointerv);
 auto enable=FN(ENABLEVERTEXATTRIBARRAY,EnableVertexAttribArray);
 auto disable=FN(DISABLEVERTEXATTRIBARRAY,DisableVertexAttribArray);
 auto si=FN(GETVERTEXATTRIBIIV,GetVertexAttribIiv);auto ui=FN(GETVERTEXATTRIBIUIV,GetVertexAttribIuiv);
 auto fl=FN(GETVERTEXATTRIBFV,GetVertexAttribfv);auto db=FN(GETVERTEXATTRIBDV,GetVertexAttribdv);
 auto iv=FN(GETVERTEXATTRIBIV,GetVertexAttribiv);
 I max=0;glGetIntegerv(GL_MAX_VERTEX_ATTRIBS,&max);require(max>=16,"slots");U last=max-1;
 E current=GL_CURRENT_VERTEX_ATTRIB;
 int checks=0,frames=0;
 auto check=[&](bool good,const char* key){require(good,key);++checks;};
 auto error=[&](E e){E g=glGetError();if(e!=g)printf("error=%04x want=%04x\n",g,e);check(e==g&&glGetError()==0,"error");};
 string ver=core?"#version 150 core\n":"#version 150 compatibility\n";
 string fs=ver+"in vec3 shade;out vec4 color;void main(){color=vec4(shade,1);}";
 auto draw=[&]{zero4();draw5();pixel(34,25,0,255,0);++frames;};
 if(mode=="signed"||mode=="unsigned"){
    bool sign=mode=="signed";string kind=sign?"ivec4":"uvec4";
    U p=program(ver+"in vec2 pos;in "+kind+" tag;uniform "+kind+" want;out vec3 shade;void main(){"
        "gl_Position=vec4(pos,0.0,1.0);shade=(tag.x==want.x&&tag.y==want.y&&tag.z==want.z&&tag.w==want.w)?vec3(0,1,0):vec3(1,0,0);}",fs);
    I slot=FN(GETATTRIBLOCATION,GetAttribLocation)(p,"tag"),loc=location5(p,"want");require(slot>0,"slot");
    auto run=[&](auto set,auto* v,int n,const char* name){
        using T=std::conditional_t<std::is_signed_v<std::remove_reference_t<decltype(v[0])>>,I,U>;
        T expected[4]={0,0,0,1};for(int i=0;i<n;i++)expected[i]=T(v[i]);
        printf("%s\n",name);
        set(slot);ok("set");
        for(int r=0;r<2;r++){
            use(vao[r]);T got[6]={31,0,0,0,0,47};
            if constexpr(std::is_signed_v<T>)si(slot,current,got+1);else ui(slot,current,got+1);
            ok("query");check(got[0]==31&&got[5]==47,"guard");
            for(int j=0;j<4;j++)check(got[j+1]==expected[j],"value");
        }
        use(vao[0]);
        if constexpr(std::is_signed_v<T>)FN(UNIFORM4IV,Uniform4iv)(loc,1,expected);
        else FN(UNIFORM4UIV,Uniform4uiv)(loc,1,expected);
        ok("uniform");draw();auto a=counters5();set(slot);draw();auto b=counters5();
        check(a.uploads==b.uploads&&a.compiled==b.compiled,"unchanged");
        set(max);error(GL_INVALID_VALUE);
    };
    I i[]={-2147483647-1,2147483647,-16777217,-1};
    U u[]={4294967295u,2147483648u,16777217u,0x80402010u};
    GLbyte b[]={-128,-1,0,127};GLubyte ub[]={255,128,0,127};
    GLshort s[]={-32768,-1,0,32767};GLushort us[]={65535,32768,0,32767};
    for(int j=0;j<4;j++){
        if(sign){
            run([&](U k){FN(VERTEXATTRIBI1I,VertexAttribI1i)(k,i[0]);},i,1,"VertexAttribI1i");
            run([&](U k){FN(VERTEXATTRIBI1IV,VertexAttribI1iv)(k,i);},i,1,"VertexAttribI1iv");
            run([&](U k){FN(VERTEXATTRIBI2I,VertexAttribI2i)(k,i[0],i[1]);},i,2,"VertexAttribI2i");
            run([&](U k){FN(VERTEXATTRIBI2IV,VertexAttribI2iv)(k,i);},i,2,"VertexAttribI2iv");
            run([&](U k){FN(VERTEXATTRIBI3I,VertexAttribI3i)(k,i[0],i[1],i[2]);},i,3,"VertexAttribI3i");
            run([&](U k){FN(VERTEXATTRIBI3IV,VertexAttribI3iv)(k,i);},i,3,"VertexAttribI3iv");
            run([&](U k){FN(VERTEXATTRIBI4I,VertexAttribI4i)(k,i[0],i[1],i[2],i[3]);},i,4,"VertexAttribI4i");
            run([&](U k){FN(VERTEXATTRIBI4IV,VertexAttribI4iv)(k,i);},i,4,"VertexAttribI4iv");
            run([&](U k){FN(VERTEXATTRIBI4BV,VertexAttribI4bv)(k,b);},b,4,"VertexAttribI4bv");
            run([&](U k){FN(VERTEXATTRIBI4SV,VertexAttribI4sv)(k,s);},s,4,"VertexAttribI4sv");
        }else{
            run([&](U k){FN(VERTEXATTRIBI1UI,VertexAttribI1ui)(k,u[0]);},u,1,"VertexAttribI1ui");
            run([&](U k){FN(VERTEXATTRIBI1UIV,VertexAttribI1uiv)(k,u);},u,1,"VertexAttribI1uiv");
            run([&](U k){FN(VERTEXATTRIBI2UI,VertexAttribI2ui)(k,u[0],u[1]);},u,2,"VertexAttribI2ui");
            run([&](U k){FN(VERTEXATTRIBI2UIV,VertexAttribI2uiv)(k,u);},u,2,"VertexAttribI2uiv");
            run([&](U k){FN(VERTEXATTRIBI3UI,VertexAttribI3ui)(k,u[0],u[1],u[2]);},u,3,"VertexAttribI3ui");
            run([&](U k){FN(VERTEXATTRIBI3UIV,VertexAttribI3uiv)(k,u);},u,3,"VertexAttribI3uiv");
            run([&](U k){FN(VERTEXATTRIBI4UI,VertexAttribI4ui)(k,u[0],u[1],u[2],u[3]);},u,4,"VertexAttribI4ui");
            run([&](U k){FN(VERTEXATTRIBI4UIV,VertexAttribI4uiv)(k,u);},u,4,"VertexAttribI4uiv");
            run([&](U k){FN(VERTEXATTRIBI4UBV,VertexAttribI4ubv)(k,ub);},ub,4,"VertexAttribI4ubv");
            run([&](U k){FN(VERTEXATTRIBI4USV,VertexAttribI4usv)(k,us);},us,4,"VertexAttribI4usv");
        }
        std::rotate(i,i+1,i+4);std::rotate(u,u+1,u+4);
    }
    drop(p);
 }else if(mode=="state"||mode=="wide"){
    auto verify=[&](U slot,E type,U size,U stride,U enabled,U integral,U norm,U name,uintptr_t offset){
        E keys[]={GL_VERTEX_ATTRIB_ARRAY_TYPE,GL_VERTEX_ATTRIB_ARRAY_SIZE,GL_VERTEX_ATTRIB_ARRAY_STRIDE,GL_VERTEX_ATTRIB_ARRAY_ENABLED,
            GL_VERTEX_ATTRIB_ARRAY_INTEGER,GL_VERTEX_ATTRIB_ARRAY_NORMALIZED,GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING};
        U wants[]={type,size,stride,enabled,integral,norm,name};
        for(int j=0;j<7;j++){
            auto one=[&](auto fn,auto val){using T=decltype(val);T a[]={T(37),T(29),T(53)};fn(slot,keys[j],a+1);ok("state");
                check(a[0]==37&&a[2]==53&&a[1]==T(wants[j]),"scalar");};
            one(si,I(0));one(ui,U(0));one(iv,I(0));one(fl,0.f);one(db,0.);
        }
        void* point=(void*)uintptr_t(3);get(slot,GL_VERTEX_ATTRIB_ARRAY_POINTER,&point);
        check(uintptr_t(point)==offset,"pointer");ok("ptr query");
    };
    if(mode=="wide"){
        uintptr_t offset=sizeof(void*)==8?uintptr_t(0x100000040ull):uintptr_t(0x80000040u);
        ptr(last,2,GL_INT,8,(void*)offset);ok("pointer store");
        verify(last,GL_INT,2,8,0,1,0,vbo,offset);
        pf(last,4,GL_UNSIGNED_BYTE,1,0,(void*)(offset+16));ok("pointer replace");
        verify(last,GL_UNSIGNED_BYTE,4,0,0,0,1,vbo,offset+16);
    }else{
        for(int j=0;j<max;j++){
            F v[4];GLdouble d[4];I ints[4];fl(j,current,v);db(j,current,d);iv(j,current,ints);ok("defaults");
            for(int k=0;k<4;k++)check(v[k]==(k==3)&&d[k]==(k==3)&&ints[k]==(k==3),"default lane");
        }
        for(E t:{GL_UNSIGNED_BYTE,GL_BYTE,GL_SHORT,GL_UNSIGNED_SHORT,GL_UNSIGNED_INT,GL_INT}){
            for(int n=1;n<=4;n++){
                use(vao[0]);enable(last);ptr(last,n,t,0,(void*)uintptr_t(12));ok("configure");
                verify(last,t,n,0,1,1,0,vbo,12);
                use(vao[1]);verify(last,GL_FLOAT,4,0,0,0,0,0,0);
                use(vao[0]);disable(last);pf(last,n,t,GL_TRUE,28,(void*)uintptr_t(20));
                verify(last,t,n,28,0,0,1,vbo,20);
            }
        }
    }
 }else if(mode=="bounds"){
    auto invalid=[&](auto fn,auto val){using T=decltype(val);T a[]={T(11),T(12),T(13),T(14)};
        fn(max,current,a);error(GL_INVALID_VALUE);fn(last,GL_TEXTURE_2D,a);error(GL_INVALID_ENUM);
        for(int j=0;j<4;j++)check(a[j]==11+j,"invalid guard");};
    invalid(si,I(0));invalid(ui,U(0));invalid(iv,I(0));invalid(fl,0.f);invalid(db,0.);
    void* a=(void*)uintptr_t(42);
    get(max,GL_VERTEX_ATTRIB_ARRAY_POINTER,&a);error(GL_INVALID_VALUE);
    get(last,GL_ARRAY_BUFFER,&a);error(GL_INVALID_ENUM);check(uintptr_t(a)==42,"pointer guard");
    ptr(last,3,GL_UNSIGNED_INT,16,(void*)uintptr_t(4));ok("bound");
    for(E t:{GL_FLOAT,GL_HALF_FLOAT,GL_DOUBLE,GL_BOOL}){ptr(last,1,t,0,nullptr);error(GL_INVALID_ENUM);}
    for(int n:{-1,0,5,int(GL_BGRA)}){ptr(last,n,GL_UNSIGNED_BYTE,0,nullptr);error(GL_INVALID_VALUE);}
    ptr(last,4,GL_INT,-1,nullptr);error(GL_INVALID_VALUE);
    enable(max);error(GL_INVALID_VALUE);disable(max);error(GL_INVALID_VALUE);ptr(max,1,GL_INT,0,nullptr);error(GL_INVALID_VALUE);
    if(core){bind(GL_ARRAY_BUFFER,0);ptr(last,1,GL_INT,0,(void*)uintptr_t(16));error(GL_INVALID_OPERATION);}
    I sz=0;iv(last,GL_VERTEX_ATTRIB_ARRAY_SIZE,&sz);check(sz==3,"unchanged");get(last,GL_VERTEX_ATTRIB_ARRAY_POINTER,&a);check(uintptr_t(a)==4,"preserved");
 }else{
    bool small=mode=="rgb8";
    string decl,expr;
    for(int j=0;j<7;j++){
        string key="attr"+std::to_string(j);decl+="in "+string(small?"uvec4":"ivec4")+" "+key+";";
        if(j)expr+="&&";
        expr+=key+".x=="+std::to_string(small?240-j:-32500+j)+(small?"u":"")+"&&"+key+".y=="+
            std::to_string(7+j)+(small?"u":"")+"&&"+key+".z=="+std::to_string(70+j)+(small?"u":"")+"&&"+key+".w=="+(small?"1u":"1");
    }
    U p=program(ver+"in vec2 pos;"+decl+"out vec3 shade;void main(){gl_Position=vec4(pos,0,1);shade=("+expr+")?vec3(0,1,0):vec3(1,0,0);}",fs);
    auto upload=[&](auto scalar){
        using T=decltype(scalar);T data[63];
        for(int r=0;r<3;r++)for(int j=0;j<7;j++){
            T* v=data+21*r+3*j;v[0]=T(small?240-j:-32500+j);v[1]=T(7+j);v[2]=T(70+j);}
        FN(BUFFERDATA,BufferData)(GL_ARRAY_BUFFER,sizeof(data),data,GL_DYNAMIC_DRAW);
        for(int j=0;j<7;j++){
            auto slot=FN(GETATTRIBLOCATION,GetAttribLocation)(p,("attr"+std::to_string(j)).c_str());require(slot>0,"slot");
            ptr(slot,3,small?GL_UNSIGNED_BYTE:GL_SHORT,21*sizeof(T),(void*)uintptr_t(3*j*sizeof(T)));enable(slot);ok("rgb");
        }
        zero4();glDrawArrays(GL_TRIANGLES,0,3);
        if(E e=glGetError()){char log[2048]={};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,sizeof log,nullptr,log);
            printf("draw=%04x %s\n",e,log);require(false,"rgb");}
        pixel(34,25,0,255,0);++frames;
        zero4();auto a=counters5();draw5();auto z=counters5();
        printf("steady uploads=%u copies=%u reads=%u compiled=%u\n",z.uploads-a.uploads,z.copies-a.copies,z.reads-a.reads,z.compiled-a.compiled);
        check(a.uploads==z.uploads&&a.copies==z.copies&&a.reads==z.reads&&a.compiled==z.compiled,"stable");
        pixel(34,25,0,255,0);++frames;
        for(int r=0;r<3;r++){T x=0;FN(BUFFERSUBDATA,BufferSubData)(GL_ARRAY_BUFFER,(21*r+18)*sizeof(T),sizeof(T),&x);}
        zero4();draw5();pixel(34,25,255,0,0);++frames;
    };
    if(small)upload(GLubyte(0));else upload(GLshort(0));
    drop(p);
 }
 FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(2,vao);U bs[]={U(source),vbo};FN(DELETEBUFFERS,DeleteBuffers)(2,bs);
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS attrib165 %s checks=%d frames=%d\n",argv[1],checks,frames);
}
