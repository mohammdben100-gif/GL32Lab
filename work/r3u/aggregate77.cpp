#define GL32_APP_TEST
#include "lab/probe5.cpp"
#undef main
int main(int argc,char**argv){
    SetErrorMode(3);setbuf(stdout,nullptr);Window w;
    require(argc==2&&wglMakeCurrent(w.dc,w.rc),"context");dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"D3D11");setup();
    string mode=argv[1];
    bool matrix=mode=="matrix",member=mode=="member",item=mode=="item",negative=mode=="duplicate",gs=mode=="gs",separate=mode=="separate";
    string fields=matrix?"out mat2x3 a;":member?"struct Data {vec2 uv;float w;};out Data a;":"out vec2 a[2];";
    fields+="out float b;";
    string fill=matrix?"a=mat2x3(k,2.0,3.0,4.0,5.0,6.0);":member?"a.uv=vec2(k,2.0);a.w=77.0;":"a[0]=vec2(k,2.0);a[1]=vec2(3.0,k+4.0);";
    fill+="b=k+10.0;";
    U prog=FN(CREATEPROGRAM,CreateProgram)();
    auto add=[&](E t,string s){U sh=shader(t,"#version 150 core\n"+s);FN(ATTACHSHADER,AttachShader)(prog,sh);FN(DELETESHADER,DeleteShader)(sh);};
    add(GL_VERTEX_SHADER,"in vec2 pos;"+(gs?string():fields)+"void main(){gl_Position=vec4(pos,0.0,1.0);float k=float(gl_VertexID)+1.0;"+(gs?string():fill)+"}");
    if(gs)add(GL_GEOMETRY_SHADER,"layout(triangles) in;layout(triangle_strip,max_vertices=3) out;"+fields+
        "void main(){for(int j=0;j<3;j++){gl_Position=gl_in[j].gl_Position;float k=float(j)+1.0;"+fill+"EmitVertex();}EndPrimitive();}");
    add(GL_FRAGMENT_SHADER,"out vec4 c;void main(){c=vec4(1.0);}");
    const char* names[]={member?"a.uv":item?"a[1]":"a",negative?"a[1]":"b"};
    FN(BINDATTRIBLOCATION,BindAttribLocation)(prog,0,"pos");
    FN(TRANSFORMFEEDBACKVARYINGS,TransformFeedbackVaryings)(prog,2,names,separate?GL_SEPARATE_ATTRIBS:GL_INTERLEAVED_ATTRIBS);
    FN(LINKPROGRAM,LinkProgram)(prog);I linked=0;FN(GETPROGRAMIV,GetProgramiv)(prog,GL_LINK_STATUS,&linked);
    char msg[512]={};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(prog,512,nullptr,msg);
    if(negative){require(!linked&&msg[0],"overlapping array and element");puts("PASS duplicate rejection");return 0;}
    if(!linked)puts(msg);require(linked,"link aggregate");
    FN(USEPROGRAM,UseProgram)(prog);
    for(int i=0;i<2;i++){
        I len=-1,count=0;E type=0;char name[32]={};
        FN(GETTRANSFORMFEEDBACKVARYING,GetTransformFeedbackVarying)(prog,i,32,&len,&count,&type,name);
        printf("field %s size=%d type=%x\n",name,count,type);
        require(string(name)==names[i]&&len==I(strlen(name))&&count==(i||matrix||item||member?1:2)&&
            type==E(i?GL_FLOAT:matrix?GL_FLOAT_MAT2x3:GL_FLOAT_VEC2),"reflection");
    }
    U buf[2];FN(GENBUFFERS,GenBuffers)(2,buf);E target=GL_TRANSFORM_FEEDBACK_BUFFER;auto bind=FN(BINDBUFFER,BindBuffer);
    float raw[40];int slots=separate?2:1;std::fill(raw,raw+40,-99.f);
    for(int i=0;i<slots;i++){
        bind(target,buf[i]);FN(BUFFERDATA,BufferData)(target,sizeof raw,raw,GL_DYNAMIC_COPY);
        FN(BINDBUFFERRANGE,BindBufferRange)(target,i,buf[i],4,144);
    }
    ok("setup");FN(BEGINTRANSFORMFEEDBACK,BeginTransformFeedback)(GL_TRIANGLES);
    draw5();FN(ENDTRANSFORMFEEDBACK,EndTransformFeedback)();ok("end");
    for(int slot=0;slot<slots;slot++){
        bind(target,buf[slot]);FN(GETBUFFERSUBDATA,GetBufferSubData)(target,0,sizeof raw,raw);ok("read");
        int at=0;auto expect=[&](float x){if(x!=raw[at])printf("slot=%d index=%d expected=%g got=%g\n",slot,at,x,raw[at]);require(x==raw[at++],"component or guard");};
        expect(-99.f);
        for(int j=0;j<3;j++){
            float k=float(j+1);
            if(slot==0){
                if(!item){expect(k);expect(2);}
                if(!member){expect(3);expect(matrix?4.f:k+4.f);}
                if(matrix){expect(5);expect(6);}
            }
            if(!separate||slot==1)expect(k+10.f);
        }
        while(at<40)expect(-99.f);
    }
    FN(DELETEBUFFERS,DeleteBuffers)(2,buf);drop(prog);ok("cleanup");printf("PASS aggregate %s\n",mode.c_str());
}
