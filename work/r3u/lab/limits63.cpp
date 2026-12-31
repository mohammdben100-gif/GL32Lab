#define GL32_LIMITS_TEST
#include "probe_app.cpp"
static void blocks63(){
    string src[3],sum[3];
    for(int stage=0;stage<3;stage++){
        src[stage]="#version 150 core\n";
        for(int j=0;j<12;j++){
            string id=std::to_string(stage*12+j);
            src[stage]+="layout(std140) uniform Spec"+id+" { vec4 elem"+id+"; };\n";
            sum[stage]+=(j?"+elem":"elem")+id;
        }
    }
    src[0]+="in vec2 pos;out vec4 shade;void main(){shade="+sum[0]+";gl_Position=vec4(pos,0.0,1.0);}";
    src[1]+="layout(triangles) in;layout(triangle_strip,max_vertices=3) out;in vec4 shade[];out vec4 tone;void main(){for(int j=0;j<3;j++){tone=shade[j]+"+sum[1]+";gl_Position=gl_in[j].gl_Position;EmitVertex();}EndPrimitive();}";
    src[2]+="in vec4 tone;out vec4 result;void main(){result=tone+"+sum[2]+";}";
    U p=buildApp(src[0],src[1],src[2]);
    I count=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_ACTIVE_UNIFORM_BLOCKS,&count);require(count==36,"36 blocks");
    U buffers[36];FN(GENBUFFERS,GenBuffers)(36,buffers);
    for(int j=0;j<36;j++){
        string key="Spec"+std::to_string(j);
        U index=FN(GETUNIFORMBLOCKINDEX,GetUniformBlockIndex)(p,key.c_str());require(index!=GL_INVALID_INDEX,"block index");
        U slot=35-j;FN(UNIFORMBLOCKBINDING,UniformBlockBinding)(p,index,slot);
        GLfloat values[4]={0,0,0,0};values[j/12]=(j/12+1)/48.f;
        FN(BINDBUFFER,BindBuffer)(GL_UNIFORM_BUFFER,buffers[j]);
        FN(BUFFERDATA,BufferData)(GL_UNIFORM_BUFFER,16,values,GL_DYNAMIC_DRAW);
        FN(BINDBUFFERBASE,BindBufferBase)(GL_UNIFORM_BUFFER,slot,buffers[j]);
        I bound=-1;FN(GETINTEGERI_V,GetIntegeri_v)(GL_UNIFORM_BUFFER_BINDING,slot,&bound);ok("block upload");
        require(U(bound)==buffers[j],"block binding");
    }
    zero4();draw5();pixel(35,23,64,128,191);
    FN(BINDBUFFERBASE,BindBufferBase)(GL_UNIFORM_BUFFER,35,buffers[35]);
    zero4();draw5();pixel(35,23,58,128,207);
    FN(UNIFORMBLOCKBINDING,UniformBlockBinding)(p,0,36);require(glGetError()==GL_INVALID_VALUE,"binding bounds");
    for(auto name:{GL_MAX_UNIFORM_BUFFER_BINDINGS,GL_MAX_COMBINED_UNIFORM_BLOCKS,GL_MAX_VERTEX_UNIFORM_BLOCKS,GL_MAX_GEOMETRY_UNIFORM_BLOCKS,GL_MAX_FRAGMENT_UNIFORM_BLOCKS}){
        I v=0;glGetIntegerv(name,&v);printf("limit=0x%x value=%d\n",name,v);require(v==(name==GL_MAX_UNIFORM_BUFFER_BINDINGS||name==GL_MAX_COMBINED_UNIFORM_BLOCKS?36:12),"reported blocks");
    }
    drop(p);FN(DELETEBUFFERS,DeleteBuffers)(36,buffers);
}
static void wide63(bool array){
    U texture=0,fb=0;E t=array?GL_TEXTURE_2D_MULTISAMPLE_ARRAY:GL_TEXTURE_2D_MULTISAMPLE;
    glGenTextures(1,&texture);glBindTexture(t,texture);
    if(array)FN(TEXIMAGE3DMULTISAMPLE,TexImage3DMultisample)(t,2,GL_RGBA8,96,96,33,GL_TRUE);
    else FN(TEXIMAGE2DMULTISAMPLE,TexImage2DMultisample)(t,8,GL_RGBA8,1920,96,GL_TRUE);
    ok("wide or layered storage");
    FN(GENFRAMEBUFFERS,GenFramebuffers)(1,&fb);FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,fb);
    if(array)FN(FRAMEBUFFERTEXTURELAYER,FramebufferTextureLayer)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,texture,0,32);
    else FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,t,texture,0);
    ok("attach");require(FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"size complete");
    glClearColor(.75f,.25f,.5f,1.f);glClear(GL_COLOR_BUFFER_BIT);ok("clear");
    int offset=array?0:1824;
    FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_DRAW_FRAMEBUFFER,0);
    FN(BLITFRAMEBUFFER,BlitFramebuffer)(offset,0,offset+96,96,0,0,96,96,GL_COLOR_BUFFER_BIT,GL_NEAREST);
    FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,0);ok("resolve");
    pixel(95,48,191,64,128);glDeleteTextures(1,&texture);FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&fb);
}
int main(int argc,char**argv){
    SetErrorMode(3);setbuf(stdout,nullptr);Window w;require(argc==2&&wglMakeCurrent(w.dc,w.rc),"activate");
    dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"D3D required");setup();
    string s=argv[1];if(s=="blocks")blocks63();else if(s=="wide"||s=="layers")wide63(s=="layers");else return 2;
    glFinish();ok("release");printf("%s=PASS\n",argv[1]);return 0;
}
