#define GL32_APP_TEST
#include "lab/probe5.cpp"
#undef main
#include <cmath>
static void invalid100(E type,string src){
    U id=FN(CREATESHADER,CreateShader)(type);auto text=src.c_str();
    FN(SHADERSOURCE,ShaderSource)(id,1,&text,nullptr);FN(COMPILESHADER,CompileShader)(id);
    I compiled=-1;FN(GETSHADERIV,GetShaderiv)(id,GL_COMPILE_STATUS,&compiled);
    if(compiled)printf("accepted %s\n",text);
    require(!compiled,"illegal redeclaration");FN(DELETESHADER,DeleteShader)(id);
}
int main(int argc,char**argv){
    SetErrorMode(3);setbuf(stdout,nullptr);Window w;
    require(argc==2&&wglMakeCurrent(w.dc,w.rc),"context");
    dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx&&counters5().vendor==0x8086,"Intel hardware");
    string mode=argv[1],pre="#version 150 core\n";
    if(mode=="invalid"){
        for(string decl:{"layout(origin_upper_left) in vec4 v;","layout(pixel_center_integer) out vec4 gl_FragCoord;",
           "layout(origin_upper_left) in vec3 gl_FragCoord;","in vec3 gl_FragCoord;",
           "layout(pixel_center_integer) in vec4 gl_FragCoord;layout(origin_upper_left) in vec4 gl_FragCoord;",
           "vec4 early(){return gl_FragCoord;}in vec4 gl_FragCoord;"}){
            invalid100(GL_FRAGMENT_SHADER,pre+decl+"out vec4 c;void main(){c=vec4(1.0);}");
        }
        invalid100(GL_VERTEX_SHADER,pre+"in vec4 gl_FragCoord;void main(){gl_Position=vec4(1.0);}");
        ok("negative");puts("PASS coord100 invalid rejected=7");return 0;
    }
    setup();
    bool upper=mode=="upper"||mode=="both"||mode=="swap"||mode=="helper";
    bool integer=mode=="integer"||mode=="both"||mode=="swap"||mode=="helper";
    string decl="in vec4 gl_FragCoord;";
    if(mode=="swap")decl="layout(pixel_center_integer,origin_upper_left) "+decl;
    else if(upper&&integer)decl="layout(origin_upper_left,pixel_center_integer) "+decl;
    else if(upper)decl="layout(origin_upper_left) "+decl;
    else if(integer)decl="layout(pixel_center_integer) "+decl;
    else if(mode=="default")decl="";
    bool helper=mode=="helper";
    if(helper)decl+="vec4 positionValue(){return gl_FragCoord;}";
    string expr=helper?"positionValue()":"gl_FragCoord";
    U p=program(v4,pre+decl+"out vec4 c;void main(){vec4 q="+expr+";c=vec4(q.xy/64.0,q.z,q.w);}");
    unsigned pixels=0;
    for(int samples:{0,1,2,4,8}){
        U fb=0,tex=0;
        E target=samples?GL_TEXTURE_2D_MULTISAMPLE:GL_TEXTURE_2D;
        glGenTextures(1,&tex);glBindTexture(target,tex);
        if(samples)FN(TEXIMAGE2DMULTISAMPLE,TexImage2DMultisample)(target,samples,GL_RGBA8,64,48,GL_TRUE);
        else glTexImage2D(target,0,GL_RGBA8,64,48,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
        FN(GENFRAMEBUFFERS,GenFramebuffers)(1,&fb);FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,fb);
        FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,target,tex,0);
        require(FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"coordinate target");
        glViewport(5,3,54,40);zero4();draw5();
        if(samples){
            FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_DRAW_FRAMEBUFFER,0);
            FN(BLITFRAMEBUFFER,BlitFramebuffer)(0,0,64,48,0,0,64,48,GL_COLOR_BUFFER_BIT,GL_NEAREST);
            FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,0);ok("resolve");
        }
        for(int x:{5,17,34,58})for(int y:{3,19,26,42}){
            unsigned char v[4]={};glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,v);ok("pixel");
            double ref[]={double(x)+(integer?0.:.5),double(upper?47-y:y)+(integer?0.:.5),32.,64.};
            for(int k=0;k<4;k++)if(std::abs(double(v[k])-255.*ref[k]/64.)>1.01){
                printf("samples=%d at=%d,%d channel=%d actual=%u expected=%f\n",samples,x,y,k,v[k],255.*ref[k]/64.);
                require(false,"coordinate center");}
            ++pixels;
        }
        FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,0);FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&fb);
        glDeleteTextures(1,&tex);ok("cleanup");
    }
    drop(p);printf("PASS coord100 %s pixels=%u\n",argv[1],pixels);
}
