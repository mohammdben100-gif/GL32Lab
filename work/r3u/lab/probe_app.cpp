#define GL32_APP_TEST
#include "probe5.cpp"
static U buildApp(string v,string g,string f,bool positive=true){
    auto p=FN(CREATEPROGRAM,CreateProgram)();
    for(auto id:{shader(GL_VERTEX_SHADER,v),g.empty()?0u:shader(GL_GEOMETRY_SHADER,g),shader(GL_FRAGMENT_SHADER,f)})
        if(id){FN(ATTACHSHADER,AttachShader)(p,id);FN(DELETESHADER,DeleteShader)(id);}
    FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");FN(LINKPROGRAM,LinkProgram)(p);
    I status=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&status);
    if(!status){char msg[4096]{};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,sizeof msg,nullptr,msg);puts(msg);}
    require((status!=0)==positive,"shader link");
    if(!positive){FN(DELETEPROGRAM,DeleteProgram)(p);return 0;}
    FN(USEPROGRAM,UseProgram)(p);return p;
}
static void blocksApp(){
    string v=R"(#version 150
uniform Light{vec4 base;float scale;} l;
out Data{vec3 shade;float w;} A;
in vec2 pos;
void main(){gl_Position=vec4(pos,0.,1.); A.shade=l.base.rgb; A.w=l.scale; if(pos.x<0.0)return; A.w=l.scale;})";
    string f=R"(#version 150
layout(shared) uniform Light{vec4 base;float scale;} q;
in Data{vec3 shade;float w;} B;
out vec4 col;
void main(){if(gl_FragCoord.x<48.0){col=vec4(B.shade*B.w,1.0);return;}col=q.base;})";
    U p=program(v,f);
    U index[2]={};const char* names[]={"Light.base","Light.scale"};
    FN(GETUNIFORMINDICES,GetUniformIndices)(p,2,names,index);
    I offsets[2]={},bytes=0;
    FN(GETACTIVEUNIFORMSIV,GetActiveUniformsiv)(p,2,index,GL_UNIFORM_OFFSET,offsets);
    FN(GETACTIVEUNIFORMBLOCKIV,GetActiveUniformBlockiv)(p,0,GL_UNIFORM_BLOCK_DATA_SIZE,&bytes);
    ok("reflection");require(bytes==32&&offsets[0]==0&&offsets[1]==16,"shared layout");
    F fields[8]={.5f,1,.25f,1,.5f,0,0,0};U buf=0;
    FN(GENBUFFERS,GenBuffers)(1,&buf);FN(BINDBUFFER,BindBuffer)(GL_UNIFORM_BUFFER,buf);
    FN(BUFFERDATA,BufferData)(GL_UNIFORM_BUFFER,sizeof fields,fields,GL_STATIC_DRAW);
    FN(BINDBUFFERBASE,BindBufferBase)(GL_UNIFORM_BUFFER,0,buf);
    zero4();draw5();pixel(15,57,64,128,32);pixel(80,17,128,255,64);
    drop(p);FN(DELETEBUFFERS,DeleteBuffers)(1,&buf);
    puts("block_io_return=PASS");
    auto other=f;auto field=other.find("vec3 shade;float w;");
    other.replace(field,19,"float w;vec3 shade;");
    buildApp(v,"",other,false);
    other=f;other.replace(f.find("shared"),6,"std140");buildApp(v,"",other,false);
    ok("negative links");puts("block_mismatch=PASS");
}
static const string fsId=R"(#version 150
in FragmentData{vec2 uv;} frag;
out vec4 col;
void main(){col=vec4(frag.uv,float(gl_PrimitiveID)*0.25,1.0);})";
static void adjacentApp(bool lines){
    const string v=R"(#version 150
out VertexData{vec2 coord;} fromV;
void main(){float x=float(gl_VertexID);fromV.coord=vec2(x/8.,0.75); gl_Position=vec4(x/8.,0.,0.,1.);})";
    string g="#version 150\nlayout("+string(lines?"lines_adjacency":"triangles_adjacency")+") in;";
    g+=R"(
layout(triangle_strip,max_vertices=3) out;
in VertexData{vec2 coord;} I[];
out FragmentData{vec2 uv;} O;
void main(){
 int j=gl_in.length()-1;
 for(int k=0;k<3;k++){
    gl_Position=vec4(k==1?3.0:-1.0,k==2?3.0:-1.0,0.0,1.0);
    gl_PrimitiveID=gl_PrimitiveIDIn+2;
    O.uv=vec2(I[j].coord.x,gl_in[j-1].gl_Position.x);
    EmitVertex();
 }
 EndPrimitive();
})";
    U p=buildApp(v,g,fsId);
    I mode=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_GEOMETRY_INPUT_TYPE,&mode);
    require(mode==(lines?GL_LINES_ADJACENCY:GL_TRIANGLES_ADJACENCY),"geometry input");
    glDrawArrays(GL_TRIANGLES,0,3);require(glGetError()==GL_INVALID_OPERATION,"reject wrong topology");
    for(E m:{E(mode),lines?E(GL_LINE_STRIP_ADJACENCY):E(GL_TRIANGLE_STRIP_ADJACENCY)}){
        zero4();glDrawArrays(m,0,lines?4:6);ok("adjacency");
        // GL 3.2 table 2.4, n=1. The last neighbor in strip order
        // is vertex 4 (index 3). Independent triangle order uses 6.
        int last=(lines||m==GL_TRIANGLE_STRIP_ADJACENCY)?3:5;
        pixel(48,40,int(std::round(255.*last/8)),lines?64:128,128);
    }
    drop(p);puts(lines?"line_adjacency=PASS":"triangle_adjacency=PASS");
}
static void multisampleApp(int rate,bool array){
    printf("depthRate=%d array=%d\n",rate,array);
    E target=array?GL_TEXTURE_2D_MULTISAMPLE_ARRAY:GL_TEXTURE_2D_MULTISAMPLE;
    U textures[2]={},fb;glGenTextures(2,textures);
    FN(GENFRAMEBUFFERS,GenFramebuffers)(1,&fb);auto bind=FN(BINDFRAMEBUFFER,BindFramebuffer);bind(GL_FRAMEBUFFER,fb);
    for(int i=0;i<2;i++){
        glBindTexture(target,textures[i]);E fmt=i?GL_DEPTH24_STENCIL8:GL_RGBA8;
        if(array)FN(TEXIMAGE3DMULTISAMPLE,TexImage3DMultisample)(target,rate,fmt,96,96,2,GL_TRUE);
        else FN(TEXIMAGE2DMULTISAMPLE,TexImage2DMultisample)(target,rate,fmt,96,96,GL_TRUE);
        ok("sampled texture");
        E att=i?GL_DEPTH_STENCIL_ATTACHMENT:GL_COLOR_ATTACHMENT0;
        if(array)FN(FRAMEBUFFERTEXTURE,FramebufferTexture)(GL_FRAMEBUFFER,att,textures[i],0);
        else FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,att,target,textures[i],0);
        ok("sampled attachment");
        auto query=FN(GETFRAMEBUFFERATTACHMENTPARAMETERIV,GetFramebufferAttachmentParameteriv);
        I value=0;query(GL_FRAMEBUFFER,att,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE,&value);require(value==GL_TEXTURE,"type");
        query(GL_FRAMEBUFFER,att,GL_FRAMEBUFFER_ATTACHMENT_LAYERED,&value);require(bool(value)==array,"layers");
        glGetTexLevelParameteriv(target,0,GL_TEXTURE_INTERNAL_FORMAT,&value);require(value==I(fmt),"format");
    }
    require(FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"layered target");
    zero4();glClearDepth(1);glClear(GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);glEnable(GL_DEPTH_TEST);
    string g=array?R"(#version 150
layout(triangles) in;
layout(triangle_strip,max_vertices=3) out;
void main(){for(int i=0;i<3;++i){gl_Position=gl_in[i].gl_Position;gl_Layer=1;EmitVertex();}EndPrimitive();})":"";
    U p=buildApp(v4,g,"#version 150\nout vec4 color;void main(){color=vec4(0.25,0.5,0.75,1.0);}");
    glEnable(GL_SAMPLE_MASK);FN(SAMPLEMASKI,SampleMaski)(0,1u<<(rate-1));draw5();glDisable(GL_SAMPLE_MASK);glDisable(GL_DEPTH_TEST);
    drop(p);bind(GL_FRAMEBUFFER,0);
    auto fragment=string("#version 150\nuniform ")+(array?"sampler2DMSArray":"sampler2DMS")+" tex;uniform int which;uniform int slice;out vec4 col;void main(){col=texelFetch(tex,"+
        (array?"ivec3(21,33,slice)":"ivec2(21,33)")+",which);}";
    p=program(v4,fragment);auto set=FN(UNIFORM1I,Uniform1i);
    for(int i=0;i<2;++i){
        glBindTexture(target,textures[i]);set(location5(p,"which"),rate-1);
        if(array){
            set(location5(p,"slice"),0);draw5();pixel(7,58,i?255:0,0,0);
            set(location5(p,"slice"),1);
        }
        draw5();pixel(7,58,i?128:64,i?0:128,i?0:191);
        if(rate>1){set(location5(p,"which"),0);draw5();pixel(7,58,i?255:0,0,0);}
    }
    drop(p);FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&fb);glDeleteTextures(2,textures);
    ok("sampled depth lifetime");printf("depth_%d_%s=PASS\n",rate,array?"array":"2D");
}
static void windowApp(Window& w){
    auto info=proc<BOOL(WINAPI*)(UINT*)>("gl32LabDrawableInfo");
    auto present=(BOOL(WINAPI*)(HDC))GetProcAddress(GetModuleHandleA("opengl32.dll"),"wglSwapBuffers");
    require(present&&!present(nullptr),"reject wrong DC");
    U p=program(v4,"#version 150\nout vec4 color;void main(){color=vec4(0.125,0.75,0.5,1.0);}");
    UINT a[4]={};int frame=0;
    for(auto dims:{std::pair<int,int>{96,96},{173,111},{65,57},{96,96}}){
        int x=dims.first,y=dims.second;
        require(SetWindowPos(w.w,nullptr,0,0,x,y,SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOZORDER),"resize");
        if(frame==2){
            require(wglMakeCurrent(nullptr,nullptr)&&wglMakeCurrent(w.dc,w.rc),"reactivation");
            I vp[4]={};glGetIntegerv(GL_VIEWPORT,vp);require(vp[2]==173&&vp[3]==111,"preserve viewport");
        }
        glViewport(0,0,x,y);zero4();draw5();pixel(x-1,y-1,32,191,128);pixel(0,0,32,191,128);
        require(present(w.dc),"DXGI present");require(info(a)&&a[0]==U(x)&&a[1]==U(y)&&a[2]==U(frame)&&a[3]==U(frame+1),"present state");
        ++frame;ok("present");
    }
    puts("drawable_resize=PASS");drop(p);
    BOOL gdi=SwapBuffers(w.dc);require(info(a),"counter");
    printf("gdi_return=%d gdi_forwarded=%d\n",gdi,int(a[3]>4));
    require(gdi&&a[3]==5,"GDI -> local WGL -> Direct3D");
    puts("gdi_swap=PASS");
}
#ifdef GL32_LIMITS_TEST
[[maybe_unused]] static int probeApplicationMain(int argc,char** argv){
#else
int main(int argc,char** argv){
#endif
    SetErrorMode(3);setbuf(stdout,nullptr);Window w;require(wglMakeCurrent(w.dc,w.rc),"context");
    dx=true;setup();printf("arch=%d device=%04x backend=%s\n",int(sizeof(void*)*8),counters5().device,glGetString(GL_VERSION));
    string mode=argc>1?argv[1]:"all";
    if(mode=="blocks"||mode=="all")blocksApp();
    if(mode=="adj"||mode=="all"){adjacentApp(true);adjacentApp(false);}
    if((mode=="depth"||mode=="all")&&addr("glSampleMaski"))for(int k:{1,2,4,8}){multisampleApp(k,false);multisampleApp(k,true);}
    if(mode=="swap"||mode=="all")windowApp(w);
    glFinish();ok("final");puts("probe_app=PASS");return 0;
}
