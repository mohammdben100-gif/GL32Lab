#define INCLUDE64
#include "lab/feature63.cpp"
#undef main
int main(int argc,char**argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;
 require(argc==2&&wglMakeCurrent(w.dc,w.rc),"initial");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"hardware path");setup();
 string k=argv[1];bool overflow=k=="overflow",tf=overflow||k=="capture"||k=="discard";
 bool gs=k!="basic"&&k!="culled",small=k=="inline";
 const E generated=GL_PRIMITIVES_GENERATED,written=GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN;
 U ids[4]={};FN(GENQUERIES,GenQueries)(4,ids);ok("generate queries");
 auto start=[&](E t,U id){FN(BEGINQUERY,BeginQuery)(t,id);};
 auto end=[&](E t){FN(ENDQUERY,EndQuery)(t);};
 auto result=[&](U id,U expected){
    U ready=42,got=~0u;
    FN(GETQUERYOBJECTUIV,GetQueryObjectuiv)(id,GL_QUERY_RESULT_AVAILABLE,&ready);ok("availability");
    require(ready<=1,"boolean readiness");
    FN(GETQUERYOBJECTUIV,GetQueryObjectuiv)(id,GL_QUERY_RESULT,&got);ok("query result");
    I signedValue=-1;FN(GETQUERYOBJECTIV,GetQueryObjectiv)(id,GL_QUERY_RESULT,&signedValue);ok("signed result");
    FN(GETQUERYOBJECTUIV,GetQueryObjectuiv)(id,GL_QUERY_RESULT_AVAILABLE,&ready);ok("available");
    printf("query=%u actual=%u expected=%u signed=%d ready=%u\n",id,got,expected,signedValue,ready);
    require(ready&&signedValue==I(expected)&&got==expected,"primitive count");
 };
 for(auto t:{generated,written}){
    I bits=0;FN(GETQUERYIV,GetQueryiv)(t,GL_QUERY_COUNTER_BITS,&bits);ok("counter bits");require(bits>=32,"counter bits");
 }
 require(!FN(ISQUERY,IsQuery)(ids[0]),"unused query");
 start(generated,ids[0]);ok("start generated");
 start(written,ids[1]);ok("start written");
 for(int i=0;i<2;i++){
    I active=-1;FN(GETQUERYIV,GetQueryiv)(i?written:generated,GL_CURRENT_QUERY,&active);
    require(active==I(ids[i])&&FN(ISQUERY,IsQuery)(ids[i]),"current query");
 }
 if(k=="invalid"){
    start(written,ids[2]);require(glGetError()==GL_INVALID_OPERATION,"nested same target");
    end(GL_SAMPLES_PASSED);require(glGetError()==GL_INVALID_OPERATION,"wrong end");
    start(GL_SAMPLES_PASSED,ids[0]);require(glGetError()==GL_INVALID_OPERATION,"active id");
    end(generated);end(written);ok("end valid");
    start(written,ids[0]);require(glGetError()==GL_INVALID_OPERATION,"type lifetime");
    result(ids[0],0);result(ids[1],0);
 }else{
    U p=FN(CREATEPROGRAM,CreateProgram)();
    auto stage=[&](E t,const string& s){auto id=shader(t,s);FN(ATTACHSHADER,AttachShader)(p,id);FN(DELETESHADER,DeleteShader)(id);};
    stage(GL_VERTEX_SHADER,v4);
    if(gs)stage(GL_GEOMETRY_SHADER,"#version 150\nlayout(triangles) in;layout(points,max_vertices="+string(small?"8":"128")+") out;"
        "out float val;void main(){for(int i=0;i<"+string(small?"8":"128")+";i++){if(i%3==1)continue;"
        "gl_Position=vec4(float(i%16)/10.0-0.8,float(i/16)/5.0-0.8,0.0,1.0);val=float(i);EmitVertex();EndPrimitive();}}");
    stage(GL_FRAGMENT_SHADER,"#version 150\nout vec4 c;void main(){c=vec4(1.0);}");
    if(tf){const char* name="val";FN(TRANSFORMFEEDBACKVARYINGS,TransformFeedbackVaryings)(p,1,&name,GL_INTERLEAVED_ATTRIBS);}
    FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");FN(LINKPROGRAM,LinkProgram)(p);I good=0;
    FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&good);require(good,"link");
    FN(USEPROGRAM,UseProgram)(p);zero4();U b=0;
    F values[180];std::fill(values,values+180,-23.f);
    if(tf){
       E t=GL_TRANSFORM_FEEDBACK_BUFFER;FN(GENBUFFERS,GenBuffers)(1,&b);FN(BINDBUFFER,BindBuffer)(t,b);
       FN(BUFFERDATA,BufferData)(t,sizeof values,values,GL_DYNAMIC_COPY);
       FN(BINDBUFFERRANGE,BindBufferRange)(t,0,b,4,overflow?400:704);
       if(k=="discard")glEnable(GL_RASTERIZER_DISCARD);
       FN(BEGINTRANSFORMFEEDBACK,BeginTransformFeedback)(GL_POINTS);ok("begin stream");
    }
    if(k=="culled"){glEnable(GL_CULL_FACE);glCullFace(GL_FRONT_AND_BACK);}
    if(k=="generatedDiscard")glEnable(GL_RASTERIZER_DISCARD);
    draw5();draw5();ok("two draws");
    if(k=="culled"||k=="generatedDiscard")pixel(24,25,0,0,0);
    if(tf){FN(ENDTRANSFORMFEEDBACK,EndTransformFeedback)();ok("end stream");}
    end(generated);end(written);ok("end queries");
    U count=gs?(small?10:170):2;
    result(ids[0],count);result(ids[1],tf?(overflow?100:count):0);
    if(tf){
        FN(GETBUFFERSUBDATA,GetBufferSubData)(GL_TRANSFORM_FEEDBACK_BUFFER,0,sizeof values,values);ok("read");
        unsigned j=1;
        for(int d=0;d<2;d++)for(int i=0;i<128;i++)if(i%3!=1&&(!overflow||j<=100)){
            if(values[j]!=i)printf("offset=%u expected=%d got=%g\n",j,i,values[j]);
            require(values[j++]==i,"feedback prefix");
        }
        require(values[0]==-23.f,"front guard");
        for(;j<180;++j)require(values[j]==-23.f,"tail guard");
        FN(DELETEBUFFERS,DeleteBuffers)(1,&b);
    }
    drop(p);
 }
 start(generated,ids[0]);end(generated);ok("reuse");result(ids[0],0);
 FN(DELETEQUERIES,DeleteQueries)(4,ids);ok("delete queries");
 require(!FN(ISQUERY,IsQuery)(ids[0]),"deleted query");
 printf("PASS query91 %s\n",k.c_str());
}
