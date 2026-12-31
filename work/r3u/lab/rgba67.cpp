#define INCLUDE64
#include "feature63.cpp"
#undef main
#include <cstdint>
#include <array>
using Pixel67=std::array<uint32_t,4>;
using Grid67=std::array<Pixel67,12>;
static void checkGrid(const Grid67& expected,const Grid67& actual,const char* test){
    ok(test);
    for(unsigned p=0;p<12;++p)for(unsigned k=0;k<4;++k)if(expected[p][k]!=actual[p][k]){
        printf("%s xy=%u,%u channel=%u expected=%08x actual=%08x\n",test,p%4,p/4,k,expected[p][k],actual[p][k]);
        require(false,test);
    }
    printf("%s 48/48 exact\n",test);
}
int main(int argc,char**argv){
    SetErrorMode(3);setbuf(stdout,nullptr);require(argc==3,"args");Window w;require(wglMakeCurrent(w.dc,w.rc),"context");
    dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"D3D11");setup();
    bool sign=string(argv[1])=="int";string mode=argv[2];
    GLenum fmt=sign?GL_RGBA32I:GL_RGBA32UI,type=sign?GL_INT:GL_UNSIGNED_INT;
    Grid67 original{},actual{};
    for(unsigned j=0;j<12;j++)original[j]={0xffffffffu-j,0x80000000u+j,0x7fffffffu-j,0x01000001u+j};
    Pixel67 clear={0x80000000u,0xffffffffu,0x7fffffffu,0x87654321u},sub={9u,0xdeadbeefu,0xcafebabeu,0xf0000001u};
    GLuint ids[2];glGenTextures(2,ids);
    for(unsigned j=0;j<2;j++){
        glBindTexture(GL_TEXTURE_2D,ids[j]);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glTexImage2D(GL_TEXTURE_2D,0,fmt,4,3,0,GL_RGBA_INTEGER,type,j?nullptr:original.data());ok("create integer texture");
        GLint q=0;glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_INTERNAL_FORMAT,&q);ok("storage query");require(GLenum(q)==fmt,"exact format");
    }
    glBindTexture(GL_TEXTURE_2D,ids[0]);glTexSubImage2D(GL_TEXTURE_2D,0,2,1,1,1,GL_RGBA_INTEGER,type,sub.data());ok("subupdate");
    original[6]=sub;
    GLuint f=fbo63();
    bool render=mode=="fetch"||mode=="sample";
    FN(FRAMEBUFFERTEXTURE,FramebufferTexture)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,ids[render?1:0],0);check63();
    glViewport(0,0,4,3);ok("attachment");
    if(mode=="transfer"){
        glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA_INTEGER,type,actual.data());checkGrid(original,actual,"get texture");
        glBindTexture(GL_TEXTURE_2D,ids[1]);
        glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,0,0,4,3);ok("copy");
        actual={};glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA_INTEGER,type,actual.data());checkGrid(original,actual,"copy to texture");
        auto saved=actual;glReadPixels(0,0,4,3,GL_RGBA,GL_UNSIGNED_BYTE,actual.data());
        require(glGetError()==GL_INVALID_OPERATION&&saved==actual,"integer framebuffer noninteger read rejection");
    }else if(mode=="clear"||mode=="masked"){
        bool masked=mode=="masked";
        if(masked){glColorMask(1,0,1,0);glEnable(GL_SCISSOR_TEST);glScissor(1,0,2,2);}
        GLint s[4];memcpy(s,clear.data(),16);
        if(sign)FN(CLEARBUFFERIV,ClearBufferiv)(GL_COLOR,0,s);
        else FN(CLEARBUFFERUIV,ClearBufferuiv)(GL_COLOR,0,clear.data());
        ok("integer clear");
        if(masked){glColorMask(1,1,1,1);glDisable(GL_SCISSOR_TEST);}
        for(unsigned j=0;j<12;++j)for(unsigned k=0;k<4;++k)
            if(!masked||(j<8&&j%4>=1&&j%4<3&&k%2==0))original[j][k]=clear[k];
    }else if(render){
        string fs=string("#version 150 core\nuniform ")+(sign?"i":"u")+"sampler2D src;out "+(sign?"i":"u")+"vec4 dst;void main(){";
        fs+=mode=="fetch"?"dst=texelFetch(src,ivec2(gl_FragCoord.xy),0);}":"dst=texture(src,gl_FragCoord.xy/vec2(textureSize(src,0)));}";
        U p=program(v4,fs.c_str());FN(UNIFORM1I,Uniform1i)(location5(p,"src"),0);draw5();drop(p);
    }else require(false,"unknown mode");
    actual={};glReadPixels(0,0,4,3,GL_RGBA_INTEGER,type,actual.data());checkGrid(original,actual,"read pixels");
    unbind63();FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&f);glDeleteTextures(2,ids);glFinish();ok("final");
    printf("PASS %s %s\n",argv[1],argv[2]);
}
