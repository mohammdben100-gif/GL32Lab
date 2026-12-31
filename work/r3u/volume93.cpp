#define INCLUDE64
#include "lab/feature63.cpp"
#undef main
// Every run keeps the 2048-deep image. Vary allocation history, alignment,
// packing, byte signatures and source lifetime independently of the output.
int main(int argc,char** argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window win;require(wglMakeCurrent(win.dc,win.rc),"context");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"D3D");setup();
 const int trials=argc>1?atoi(argv[1]):64, pressure=argc>2?atoi(argv[2]):0;
 require(trials>0&&trials<=4096&&pressure>=0&&pressure<=8,"bounded workload");
 const auto store=FN(TEXIMAGE3D,TexImage3D);
 const auto sub=FN(TEXSUBIMAGE3D,TexSubImage3D);
 const auto arg=FN(UNIFORM1I,Uniform1i);
 const E t=GL_TEXTURE_3D;
 std::vector<U> held(pressure),fill(1024*1024);
 for(int i=0;i<pressure;i++){
    std::fill(fill.begin(),fill.end(),0x82819170u+i);
    glGenTextures(1,&held[i]);glBindTexture(GL_TEXTURE_2D,held[i]);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1024,1024,0,GL_RGBA,GL_UNSIGNED_BYTE,fill.data());ok("pressure");
 }
 printf("pid=%lu tid=%lu ptr=%u pressureMiB=%d renderer=%s\n",GetCurrentProcessId(),GetCurrentThreadId(),unsigned(sizeof(void*)),4*pressure,glGetString(GL_RENDERER));
 U p=0,id=0,fbo=0;int bad=0,position=-1;
 auto bind=FN(BINDFRAMEBUFFER,BindFramebuffer);
 if(argc>3)FN(GENFRAMEBUFFERS,GenFramebuffers)(1,&fbo);
 for(int k=0;k<trials;k++){
    const int d=2048,w=3+2*(k%3),h=1+2*((k/3)%3),a=1<<(k%4);
    const int row=(w*4+a-1)&~(a-1),plane=h*row,size=plane*d;
    MEMORYSTATUSEX m={};m.dwLength=sizeof(m);require(GlobalMemoryStatusEx(&m),"memory");
    if(id&&k%2==0){glDeleteTextures(1,&id);require(!glIsTexture(id),"delete");id=0;}
    if(!id){
       glGenTextures(1,&id);glBindTexture(t,id);
       glTexParameteri(t,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(t,GL_TEXTURE_MAG_FILTER,GL_NEAREST);ok("bind");
    }
    printf("trial=%d start=%lu availableMiB=%llu id=%u w=%d h=%d d=%d row=%d slice=%d align=%d\n",k,GetTickCount(),m.ullAvailPhys>>20,id,w,h,d,row,plane,a);
    std::vector<BYTE> expected(size+64,0xa5),raw(expected);
    BYTE* pixels=expected.data()+32;
    for(int i=0;i<d*h;i++)for(int j=0;j<w;j++){
        U u=0x80000001u|((i*w+j)*2654435761u+GetCurrentProcessId()*193u+k*211u);
        memcpy(pixels+i*row+j*4,&u,4);
    }
    if(k==0){std::fill(pixels,pixels+size,0);pixels[0]=77;}
    glPixelStorei(GL_PACK_ALIGNMENT,4);glPixelStorei(GL_UNPACK_ALIGNMENT,4);
    int prior=0;
    for(int axis=0;axis<2;axis++){
       int x=axis?1:d,y=axis?d:1;
       std::vector<BYTE> tmp(d*4),out(d*4);tmp[0]=77;
       store(t,0,GL_RGBA8,x,y,1,0,GL_RGBA,GL_UNSIGNED_BYTE,tmp.data());ok("resize");
       BYTE v[]={83,64,120,255};
       sub(t,0,x-1,y-1,0,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,v);ok("edge");
       store(t,0,GL_RGBA8,x+!axis,y+axis,1,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
       require(glGetError()==GL_INVALID_VALUE,"oversized prior axis");
       glGetTexImage(t,0,GL_RGBA,GL_UNSIGNED_BYTE,out.data());ok("resize read");
       memcpy(&tmp[d*4-4],v,4);
       if(tmp!=out){
           int n=0;
           for(size_t i=0;i<out.size();i++)if(tmp[i]!=out[i]&&n++<8)
              printf("prior_axis=%d byte=%d got=%d expected=%d\n",axis,int(i),out[i],tmp[i]);
           glGetTexImage(t,0,GL_RGBA,GL_UNSIGNED_BYTE,out.data());ok("prior repeat");
           printf("prior_axis=%d diff=%d second_match=%d\n",axis,n,tmp==out);
           ++prior;
       }
    }
    glPixelStorei(GL_PACK_ALIGNMENT,a);glPixelStorei(GL_UNPACK_ALIGNMENT,a);
    auto src=expected;
    store(t,0,GL_RGBA8,w,h,d,0,GL_RGBA,GL_UNSIGNED_BYTE,src.data()+32);ok("deep");
    std::fill(src.begin(),src.end(),0xde);
    BYTE v[]={BYTE(83+k),64,120,255};
    sub(t,0,w-1,h-1,d-1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,v);ok("deep edge");
    memcpy(pixels+size-row+(w-1)*4,v,4);
    // Record, write, immediately invalidate the source and then check
    // padding, both neighbours and the image through three independent paths.
    U rand93=(k+1u)*2654435761u+pressure;
    auto random93=[&](U n){rand93^=rand93<<13;rand93^=rand93>>17;rand93^=rand93<<5;return rand93%n;};
    for(int boundary:{0,510,1023,2045}){
        int dx=random93(w),dy=random93(h),rw=1+random93(w-dx),rh=1+random93(h-dy);
        int pitch=(rw*4+a-1)&~(a-1);
        std::vector<BYTE> part(pitch*rh*3,0xfa);
        printf("box z=%d x=%d y=%d w=%d h=%d pitch=%d\n",boundary,dx,dy,rw,rh,pitch);
        for(int slice=0;slice<3;++slice)for(int y=0;y<rh;++y)for(int x=0;x<rw;++x){
            U texel=random93(0xffffffffu);
            memcpy(part.data()+(slice*rh+y)*pitch+x*4,&texel,4);
            memcpy(pixels+(slice+boundary)*plane+(y+dy)*row+(dx+x)*4,&texel,4);
        }
        sub(t,0,dx,dy,boundary,rw,rh,3,GL_RGBA,GL_UNSIGNED_BYTE,part.data());ok("slice group");
        std::fill(part.begin(),part.end(),0x37);
    }
    int extent=0;glGetTexLevelParameteriv(t,0,GL_TEXTURE_DEPTH,&extent);require(extent==d,"depth");
    store(t,0,GL_RGBA8,w,h,d+1,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    require(glGetError()==GL_INVALID_VALUE,"oversized deep");
    glGetTexImage(t,0,GL_RGBA,GL_UNSIGNED_BYTE,raw.data()+32);ok("deep raw");
    int diff=0;
    for(size_t i=0;i<raw.size();i++)if(raw[i]!=expected[i]){
       if(diff++<8)printf("byte=%d actual=%d expected=%d\n",int(i)-32,raw[i],expected[i]);
    }
    if(diff){
       auto retry=raw;
       glGetTexImage(t,0,GL_RGBA,GL_UNSIGNED_BYTE,retry.data()+32);ok("deep second");
       printf("diagnostic_second_match=%d\n",retry==expected);
    }
    glPixelStorei(GL_PACK_ALIGNMENT,4);
    if(!p){
       p=program(v4,"#version 150\nuniform sampler3D rawData;uniform int position;uniform int xx;uniform int yy;out vec4 c;void main(){c=texelFetch(rawData,ivec3(xx,yy,position),0);}");
       arg(location5(p,"rawData"),0);position=location5(p,"position");
    }
    int shader=0;
    for(int z:{0,511,512,1024,2046,2047}){
       int x=z==d-1?w-1:0,y=z==d-1?h-1:0;
       arg(location5(p,"xx"),x);arg(location5(p,"yy"),y);arg(position,z);
       zero4();draw5();U color=0,exp=0;
       glReadPixels(20,20,1,1,GL_RGBA,GL_UNSIGNED_BYTE,&color);ok("shader");
       memcpy(&exp,pixels+z*plane+y*row+x*4,4);
       printf("z%d=%08x/%08x ",z,color,exp);shader+=color!=exp;
    }
    int layer=0;
    if(fbo){
       bind(GL_FRAMEBUFFER,fbo);
       for(int z:{0,511,512,1024,2046,2047}){
          FN(FRAMEBUFFERTEXTURELAYER,FramebufferTextureLayer)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,id,0,z);
          ok("layer");
          require(FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"complete");
          for(int corner=0;corner<(h==1?1:2);corner++){
             int x=corner?w-1:0,y=corner?h-1:0;U color=0,exp=0;
             glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,&color);ok("framebuffer pixel");
             memcpy(&exp,pixels+z*plane+y*row+x*4,4);
             if(color!=exp){printf("layer%d(%d,%d)=%08x/%08x ",z,x,y,color,exp);layer++;}
          }
       }
       FN(FRAMEBUFFERTEXTURELAYER,FramebufferTextureLayer)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,0,0,0);
       bind(GL_FRAMEBUFFER,0);ok("detach");
    }
    printf("raw_diff=%d shader_diff=%d layer_diff=%d end=%lu\n",diff,shader,layer,GetTickCount());
    bad+=prior||diff||shader||layer;
 }
 if(fbo)FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&fbo);
 if(pressure)glDeleteTextures(pressure,held.data());
 glDeleteTextures(1,&id);drop(p);ok("cleanup");
 printf("failures=%d/%d\n",bad,trials);if(!bad)puts("PASS volume93");return bad?1:0;
}
