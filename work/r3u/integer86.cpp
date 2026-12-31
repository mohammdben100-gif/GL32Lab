#define GL32_APP_TEST
#include "lab/probe5.cpp"
#undef main
int main(int argc,char**argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;require(argc==2&&wglMakeCurrent(w.dc,w.rc),"bootstrap");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"hardware");setup();
 string mode=argv[1];bool sign=mode[0]=='i';int bits=atoi(argv[1]+1);
 E type=sign?GL_INT:GL_UNSIGNED_INT,base[]={GL_RED_INTEGER,GL_RG_INTEGER,GL_RGB_INTEGER,GL_RGBA_INTEGER};
 E internal[][4]={{GL_R8I,GL_RG8I,GL_RGB8I,GL_RGBA8I},{GL_R16I,GL_RG16I,GL_RGB16I,GL_RGBA16I},{GL_R32I,GL_RG32I,GL_RGB32I,GL_RGBA32I},
                  {GL_R8UI,GL_RG8UI,GL_RGB8UI,GL_RGBA8UI},{GL_R16UI,GL_RG16UI,GL_RGB16UI,GL_RGBA16UI},{GL_R32UI,GL_RG32UI,GL_RGB32UI,GL_RGBA32UI}};
 U mask=bits==32?~0u:(1u<<bits)-1,top=1u<<(bits-1),total=0;
 auto expected=[&](U q){q&=mask;return sign&&(q&top)?q|~mask:q;};
 for(int channels=4;channels>0;--channels){
    E storage=internal[(sign?0:3)+(bits==8?0:bits==16?1:2)][channels-1];
    U src[60],ref[60],out[60]={};
    for(int i=0;i<15;i++)for(int j=0;j<4;j++){
        U v=expected(i==0?mask:i==1?top:i==2?(sign?top-1:mask-1):0x91827364u*(i+3*j));
        if(j<channels)src[i*channels+j]=v;ref[4*i+j]=j<channels?v:U(j==3);
    }
    U tex;glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D,0,storage,5,3,0,base[channels-1],type,src);ok("integer allocation");
    I q=0;glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_INTERNAL_FORMAT,&q);require(E(q)==storage,"storage query");
    E sizes[]={GL_TEXTURE_RED_SIZE,GL_TEXTURE_GREEN_SIZE,GL_TEXTURE_BLUE_SIZE,GL_TEXTURE_ALPHA_SIZE};
    for(int j=0;j<4;j++){glGetTexLevelParameteriv(GL_TEXTURE_2D,0,sizes[j],&q);require(q==(j<channels?bits:0),"channel size");}
    auto compare=[&](const char* op){
        ok(op);for(int j=0;j<60;j++)if(out[j]!=ref[j]){
            printf("%s channels=%d index=%d expected=%08x got=%08x\n",op,channels,j,ref[j],out[j]);require(false,op);
        }
    };
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA_INTEGER,type,out);compare("integer read");
    U fb;FN(GENFRAMEBUFFERS,GenFramebuffers)(1,&fb);FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,fb);
    FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
    require(FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"FBO");
    glColorMask(1,0,1,0);glEnable(GL_SCISSOR_TEST);glScissor(1,1,3,2);
    U fill[]={expected(0x91abcdf1),0,expected(0xfd2468bd),0};
    auto start=counters5();
    for(int i=0;i<4;i++){
        if(sign)FN(CLEARBUFFERIV,ClearBufferiv)(GL_COLOR,0,(const I*)fill);
        else FN(CLEARBUFFERUIV,ClearBufferuiv)(GL_COLOR,0,fill);
    }
    ok("clear");auto after=counters5();total+=after.reads-start.reads;
    glDisable(GL_SCISSOR_TEST);glColorMask(1,1,1,1);
    for(int y=1;y<3;y++)for(int x=1;x<4;x++)for(int j=0;j<channels;j+=2)ref[4*(5*y+x)+j]=fill[j];
    glReadPixels(0,0,5,3,GL_RGBA_INTEGER,type,out);compare("integer FB masked");
    FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,0);FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&fb);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA_INTEGER,type,out);compare("integer texture masked");
    glDeleteTextures(1,&tex);printf("channels=%d masked-readbacks=%u\n",channels,unsigned(after.reads-start.reads));
 }
 require(!total,"unnecessary staging readbacks");ok("cleanup");printf("PASS integer86 %s\n",mode.c_str());
}
