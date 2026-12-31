#define main oldV3
#include "probe3.cpp"
#undef main
static const string v4="#version 150\nin vec2 pos;void main(){gl_Position=vec4(pos,0.0,1.0);}";
static void zero4(){glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);}
#include <chrono>
#define FN(t,n) GL(t)("gl" #n)
static void draw5(){glDrawArrays(GL_TRIANGLES,0,3);ok("draw");}
static I location5(U p,const char* n){auto a=FN(GETUNIFORMLOCATION,GetUniformLocation)(p,n);require(a>=0,n);return a;}
static DXStats counters5(){
    static auto read=proc<DXInfo>("gl32LabD3DInfoV2");
    DXStats v;require(read(&v)&&v.vendor==0x8086&&v.level==0xa000,"device counters");return v;
}
#ifndef GL32_APP_TEST
static void arrays5(){
    auto p=program(v4,R"(#version 150 core
uniform vec4 palette[3];
uniform int pick;
uniform float weights[2];
out vec4 col;
void main(){
    int sizeA=palette.length();
    col=palette[pick%sizeA]*weights[1]+palette[0]*weights[0];
})");
    auto a=location5(p,"palette"),w=location5(p,"weights"),i=location5(p,"pick");
    require(location5(p,"palette[0]")==a&&location5(p,"palette[2]")==a+2&&FN(GETUNIFORMLOCATION,GetUniformLocation)(p,"palette[3]")==-1,"array location");
    F data[]={1,0,0,1, 0,1,0,1, 0,0,1,1},mix[]={.25,.75};
    FN(UNIFORM4FV,Uniform4fv)(a,3,data);FN(UNIFORM1FV,Uniform1fv)(w,2,mix);FN(UNIFORM1I,Uniform1i)(i,5);
    zero4();draw5();pixel(17,82,64,0,191);
    FN(UNIFORM4F,Uniform4f)(a+2,0,1,1,1);draw5();pixel(17,82,64,191,191);
    F back[4]={};FN(GETUNIFORMFV,GetUniformfv)(p,a,back);require(!memcmp(back,data,16),"neighbor unchanged");
    const char* names[]={"palette[0]","weights"};U index[2];I size[2]={};
    FN(GETUNIFORMINDICES,GetUniformIndices)(p,2,names,index);
    FN(GETACTIVEUNIFORMSIV,GetActiveUniformsiv)(p,2,index,GL_UNIFORM_SIZE,size);
    require(size[0]==3&&size[1]==2,"uniform lengths");
    I count=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_ACTIVE_UNIFORMS,&count);require(count==3,"array reflection");
    FN(UNIFORM1FV,Uniform1fv)(a,2,mix);require(glGetError()==GL_INVALID_OPERATION,"wrong array type rejected");
    drop(p);puts("uniform_arrays=PASS");
    p=program("#version 150\nin vec2 pos;uniform mat2 maps[2];uniform int choice;out vec2 v;void main(){v=maps[choice]*vec2(1.0,0.0);gl_Position=vec4(pos,0.0,1.0);}",
              "#version 150\nin vec2 v;out vec4 col;void main(){col=vec4(v,0.0,1.0);}");
    F mat[]={1,0,0,1,.25,.5,.75,1};
    auto id=location5(p,"maps");FN(UNIFORMMATRIX2FV,UniformMatrix2fv)(id,2,GL_TRUE,mat);
    FN(UNIFORM1I,Uniform1i)(location5(p,"choice"),1);zero4();draw5();pixel(41,42,64,191,0);
    FN(GETUNIFORMFV,GetUniformfv)(p,id+1,back);
    require(back[0]==.25&&back[1]==.75&&back[2]==.5&&back[3]==1,"matrix array transpose");
    drop(p);puts("matrix_arrays=PASS");
}
static void block5(){
    string header="#version 150\nlayout(std140) uniform Sky{vec4 tones[3];mat2 warp[2];float power;}";
    U p=program(header+" vertexData;in vec2 pos;out vec2 uv;void main(){uv=vertexData.warp[1]*vec2(1.0,0.0);gl_Position=vec4(pos,0.0,1.0);}",
        header+" scene;in vec2 uv;out vec4 col;void main(){col=scene.tones[2]*scene.power+vec4(uv,0.0,0.0);}");
    U indices[3]={};const char* names[]={"Sky.tones[0]","Sky.warp[0]","Sky.power"};
    FN(GETUNIFORMINDICES,GetUniformIndices)(p,3,names,indices);
    I strides[3]{},offsets[3]{},bytes=0;
    auto query=FN(GETACTIVEUNIFORMSIV,GetActiveUniformsiv);
    query(p,3,indices,GL_UNIFORM_ARRAY_STRIDE,strides);query(p,3,indices,GL_UNIFORM_OFFSET,offsets);
    FN(GETACTIVEUNIFORMBLOCKIV,GetActiveUniformBlockiv)(p,0,GL_UNIFORM_BLOCK_DATA_SIZE,&bytes);
    ok("named std140 array reflection");
    printf("block offsets=%d,%d,%d strides=%d,%d,%d size=%d\n",offsets[0],offsets[1],offsets[2],strides[0],strides[1],strides[2],bytes);
    require(offsets[0]==0&&offsets[1]==48&&offsets[2]==112&&strides[0]==16&&strides[1]==32&&strides[2]==0&&bytes==128,"std140 layout");
    F fields[32]={};fields[10]=1;fields[11]=1;fields[20]=.25f;fields[21]=.5f;fields[28]=.75f;
    U buf=0;FN(GENBUFFERS,GenBuffers)(1,&buf);FN(BINDBUFFER,BindBuffer)(GL_UNIFORM_BUFFER,buf);
    FN(BUFFERDATA,BufferData)(GL_UNIFORM_BUFFER,sizeof fields,fields,GL_STATIC_DRAW);
    FN(BINDBUFFERBASE,BindBufferBase)(GL_UNIFORM_BUFFER,0,buf);
    zero4();draw5();pixel(33,69,64,128,191);
    FN(DELETEBUFFERS,DeleteBuffers)(1,&buf);drop(p);puts("std140_instance_arrays=PASS");
}
static void stages5(){
    auto p=program("#version 150\nin vec2 pos;flat out int code;out vec2 uv;void main(){code=gl_VertexID+5;uv=vec2(0.25,0.5);gl_Position=vec4(pos,0.0,1.0);}",
       "#version 150\nflat in int code;in vec2 uv;out vec4 col;void main(){col=vec4(uv,float(code-5)*0.5,1.0);}");
    zero4();FN(PROVOKINGVERTEX,ProvokingVertex)(GL_FIRST_VERTEX_CONVENTION);draw5();pixel(44,44,64,128,0);
    FN(PROVOKINGVERTEX,ProvokingVertex)(GL_LAST_VERTEX_CONVENTION);draw5();pixel(44,44,64,128,255);drop(p);
    puts("mixed_flat_integer=PASS");
    p=program(v4,R"(#version 150
out vec4 col;
void main(){
    mat2 k=mat2(0.5);
    mat2 m=mat2(1.0,0.5,0.25,1.0);
    vec2 result=m*vec2(1.0,0.0);
    vec2 scaled=k*result;
    bool valid=all(lessThan(vec2(0.0),scaled)) && all(greaterThanEqual(result,scaled));
    float angle=atan(1.0,1.0);
    col=vec4(scaled,(valid && angle>0.78 && angle<0.79)?1.0:0.0,1.0);
})");
    zero4();draw5();pixel(12,44,128,64,255);drop(p);puts("constructors_relations=PASS");
    p=FN(CREATEPROGRAM,CreateProgram)();
    U shaders[]={shader(GL_VERTEX_SHADER,"#version 150\nin vec2 pos;out vec2 tint;out float factor;void main(){tint=vec2(0.75,0.25);factor=0.5;gl_Position=vec4(pos,0.0,1.0);}"),
        shader(GL_GEOMETRY_SHADER,R"(#version 150
layout(triangles) in;
layout(triangle_strip, max_vertices=3) out;
in float factor[];in vec2 tint[];out vec2 dual;out float value;
void main(){
 for(int i=0;i<3;i++){
    gl_Position=gl_in[i].gl_Position;dual=tint[i];value=factor[i]+float(gl_PrimitiveIDIn);
    EmitVertex();
 }
 EndPrimitive();
})"),
        shader(GL_FRAGMENT_SHADER,"#version 150\nin float value;in vec2 dual;out vec4 col;void main(){col=vec4(dual,value,1.0);}")};
    for(U id:shaders){FN(ATTACHSHADER,AttachShader)(p,id);FN(DELETESHADER,DeleteShader)(id);}
    FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");FN(LINKPROGRAM,LinkProgram)(p);
    I status=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&status);
    if(!status){char msg[4096]{};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,sizeof msg,nullptr,msg);puts(msg);}
    require(status,"geometry multi-varying link");FN(USEPROGRAM,UseProgram)(p);
    zero4();draw5();pixel(30,60,191,64,128);drop(p);puts("geometry_interfaces=PASS");
    p=FN(CREATEPROGRAM,CreateProgram)();
    for(auto id:{shader(GL_VERTEX_SHADER,"#version 150\nuniform vec4 tones[2];void main(){gl_Position=tones[1];}"),
                 shader(GL_FRAGMENT_SHADER,"#version 150\nuniform vec4 tones[3];out vec4 col;void main(){col=tones[2];}")}){
        FN(ATTACHSHADER,AttachShader)(p,id);FN(DELETESHADER,DeleteShader)(id);
    }
    FN(LINKPROGRAM,LinkProgram)(p);FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&status);
    require(!status,"inconsistent array sizes link rejection");FN(DELETEPROGRAM,DeleteProgram)(p);ok("negative shader");puts("link_rejection=PASS");
}
#include "probe_samples5.hpp"
#include "probe_outputs5.hpp"
int main(int argc,char** argv){
    SetErrorMode(3);setbuf(stdout,nullptr);Window w;require(wglMakeCurrent(w.dc,w.rc),"context");
    dx=true;evidence.open("checks5.csv");evidence<<"command,scenario\n";setup();
    printf("arch=%d backend=%s native_msaa=%u\n",int(sizeof(void*)*8),glGetString(GL_VERSION),counters5().msaa);
    string mode=argc>1?argv[1]:"suite";
    if(mode=="bench"){bench5();return 0;}
    if(mode!="grid"){arrays5();block5();stages5();colors5(false);}
    if(addr("glSampleMaski")){grid5();colors5(true);legacySample5();}
    glFinish();ok("finish");puts("probe5=PASS");return 0;
}
#endif
