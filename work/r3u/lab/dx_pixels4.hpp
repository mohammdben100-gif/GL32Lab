#pragma once
namespace gpu {
static void APIENTRY dClearIndex(F v){c->compat.old.clearIndex=v;}
static void APIENTRY dIndexMask(U bits){c->compat.old.indexMask=bits;}
static void APIENTRY dPrioritizeTextures(I count,const U* ids,const F* p){
    if(!seq(count))return;for(int i=0;i<count;i++)if(dIsTexture(ids[i]))c->compat.priorities[ids[i]]=std::clamp(p[i],0.f,1.f);
}
static B APIENTRY dAreTexturesResident(I n,const U* ids,B* status){
    if(!seq(n))return false;
    for(int i=0;i<n;i++)if(!dIsTexture(ids[i])){fail(GL_INVALID_VALUE);return false;}
    bool all=true;for(int i=0;i<n;i++){auto& im=c->textures.at(ids[i]);status[i]=im.mem||im.srv;all&=status[i]!=0;}return all;
}
static void APIENTRY dClearAccum(F r,F g,F b,F a){
    c->compat.old.clearAccum={r,g,b,a};for(F& v:c->compat.old.clearAccum)v=std::clamp(v,-1.f,1.f);
}
static void clearAccum4(){
    auto& d=c->compat;auto& f=c->fb[c->draw];
    if(c->draw||!f.view||f.scaled||uint64_t(f.width)*f.height>8388608){fail();return;}
    d.accumW=f.width;d.accumH=f.height;d.accum.assign(size_t(f.width)*f.height,d.old.clearAccum);
}
static void APIENTRY dPixelZoom(F x,F y){
    if(!std::isfinite(x)||!std::isfinite(y)||fabs(x)>1024||fabs(y)>1024){fail(GL_INVALID_VALUE);return;}
    c->compat.old.zx=x;c->compat.old.zy=y;
}
static void APIENTRY dPixelTransferf(E p,F v){
    auto& o=c->compat.old;
    if(p==GL_MAP_COLOR){o.mapColor=v!=0;return;}
    const E ids[]={GL_RED_SCALE,GL_GREEN_SCALE,GL_BLUE_SCALE,GL_ALPHA_SCALE};
    for(int i=0;i<4;i++)if(p==ids[i]||p==ids[i]+1){(p==ids[i]?o.scale:o.bias)[i]=v;return;}
    fail(GL_INVALID_ENUM);
}
static void APIENTRY dPixelTransferi(E p,I v){dPixelTransferf(p,F(v));}
template<class T>static void pixelTable(E map,I n,const T* src,T* out){
    if(map<GL_PIXEL_MAP_R_TO_R||map>GL_PIXEL_MAP_A_TO_A){fail(GL_INVALID_ENUM);return;}
    auto& v=c->compat.pixelMaps[map];double k=std::is_floating_point_v<T>?1.:double(std::numeric_limits<T>::max());
    if(out){if(v.empty())*out=0;else for(double a:v)*out++=T(a*k);return;}
    if(n<1||n>4096||!src){fail(GL_INVALID_VALUE);return;}
    v.resize(n);for(int i=0;i<n;i++)v[i]=std::clamp(double(src[i])/k,0.,1.);
}
static void APIENTRY raw140PixelMapfv(E p,I n,const F* v){pixelTable<F>(p,n,v,nullptr);}
static void APIENTRY raw140PixelMapuiv(E p,I n,const U* v){pixelTable<U>(p,n,v,nullptr);}
static void APIENTRY raw140PixelMapusv(E p,I n,const GLushort* v){pixelTable<GLushort>(p,n,v,nullptr);}
template<class T>static void getPixelTable141(E map,T* out){
    if(map<GL_PIXEL_MAP_R_TO_R||map>GL_PIXEL_MAP_A_TO_A){fail(GL_INVALID_ENUM);return;}
    if(!bound(GL_PIXEL_PACK_BUFFER)){
        if(!out){fail();return;}
        pixelTable<T>(map,0,nullptr,out);return;
    }
    // Pixel maps use a contiguous typed span, independent of the pack row/byte settings.
    size_t n=std::max<size_t>(1,c->compat.pixelMaps[map].size());
    if(!packSpan141(uintptr_t(out),n*sizeof(T),sizeof(T)))return;
    vector<T> values(n);pixelTable<T>(map,0,nullptr,values.data());
    dBufferSubData(GL_PIXEL_PACK_BUFFER,GLintptr(uintptr_t(out)),GLsizeiptr(n*sizeof(T)),values.data());
}
static void APIENTRY dGetPixelMapfv(E p,F* v){getPixelTable141(p,v);}
static void APIENTRY dGetPixelMapuiv(E p,U* v){getPixelTable141(p,v);}
static void APIENTRY dGetPixelMapusv(E p,GLushort* v){getPixelTable141(p,v);}
static B byte4(F v){return B(255.f*std::clamp(v,0.f,1.f)+.5f);}
static void dPixelTransfer4(BYTE* v){
    auto& d=c->compat;for(int k=0;k<4;k++){
        F f=std::clamp(v[k]/255.f*d.old.scale[k]+d.old.bias[k],0.f,1.f);
        if(d.old.mapColor){auto& tab=d.pixelMaps[GL_PIXEL_MAP_R_TO_R+k];f=tab.empty()?0:F(tab[size_t(f*(tab.size()-1)+.5f)]);}
        v[k]=byte4(f);
    }
}
static bool writable4(){
    auto& f=c->fb[c->draw];
    if(!f.view||f.scaled||f.layered||!f.writable||fbFormat(f)!=DXGI_FORMAT_R8G8B8A8_UNORM||
       c->draw||c->depth||c->stencil||c->blend||c->colorMask!=15||c->logic||c->scissor){fail();return false;}
    return true;
}
static void put4(I x,I y,U w,U h,const B* top){
    auto& f=c->fb[c->draw];Ptr<ID3D11Resource> dst;f.view->GetResource(&dst);
    D3D11_BOX box={U(x),f.height-y-h,0,U(x)+w,f.height-y,1};
    c->io->OMSetRenderTargets(0,nullptr,nullptr);c->io->UpdateSubresource(dst.Get(),0,&box,top,w*4,0);c->stat.uploads++;c->dirty=true;
}
static void APIENTRY dAccum(E op,F value){
    if(!outside()||!writable4())return;
    auto& d=c->compat;auto& f=c->fb[c->draw];if(d.accumW!=f.width||d.accumH!=f.height)clearAccum4();
    if(d.accum.empty()||c->read){fail();return;}auto& a=d.accum;
    if(op==GL_ADD||op==GL_MULT){for(auto& v:a)for(F& t:v)t=op==GL_ADD?t+value:t*value;return;}
    if(op!=GL_LOAD&&op!=GL_RETURN&&op!=GL_ACCUM){fail(GL_INVALID_ENUM);return;}
    vector<B> tmp(a.size()*4);
    if(op==GL_RETURN){
        for(U j=0;j<f.height;j++)for(U i=0;i<f.width;i++)for(int k=0;k<4;k++)tmp[((f.height-j-1)*f.width+i)*4+k]=byte4(a[j*f.width+i][k]*value);
        put4(0,0,f.width,f.height,tmp.data());return;
    }
    U pack=c->pack;c->pack=1;readPixelsRaw116(0,0,f.width,f.height,GL_RGBA,GL_UNSIGNED_BYTE,tmp.data());c->pack=pack;
    if(c->error)return;for(size_t j=0;j<a.size();j++)for(int k=0;k<4;k++)a[j][k]=(op==GL_LOAD?0:a[j][k])+tmp[j*4+k]*(value/255.f);
}
static void APIENTRY raw140DrawPixels(I w,I h,E fmt,E type,const void* data){
    auto& o=c->compat.old;if(!outside()||!o.valid||!o.zx||!o.zy)return;
    if(fmt!=GL_RGBA||type!=GL_UNSIGNED_BYTE){fail(GL_INVALID_ENUM);return;}
    if(w<0||h<0||w>4096||h>4096){fail(GL_INVALID_VALUE);return;}if(!w||!h)return;
    if(!data||!writable4())return;
    F x=o.raster[0],y=o.raster[1],r=x+w*o.zx,t=y+h*o.zy;
    auto& f=c->fb[0];auto edge=[](F v,U bound){return I(std::clamp(std::ceil(v-.5f),0.f,F(bound)));};
    I left=edge(std::min(x,r),f.width),right=edge(std::max(x,r),f.width),bottom=edge(std::min(y,t),f.height),top=edge(std::max(y,t),f.height);
    if(left>=right||bottom>=top)return;
    U pitch=(w*4+c->unpack-1)&~(c->unpack-1);vector<B> v(size_t(right-left)*(top-bottom)*4);
    for(int j=bottom;j<top;j++)for(int i=left;i<right;i++){
        I sx=std::clamp(I((i+.5f-x)/o.zx),0,w-1),sy=std::clamp(I((j+.5f-y)/o.zy),0,h-1);
        B* p=v.data()+4*((top-j-1)*(right-left)+i-left);
        memcpy(p,(const B*)data+sy*pitch+sx*4,4);dPixelTransfer4(p);
    }put4(left,bottom,right-left,top-bottom,v.data());
}
static void APIENTRY dCopyPixels(I x,I y,I w,I h,E type){
    if(type!=GL_COLOR){fail(GL_INVALID_ENUM);return;}
    if(w<0||h<0||w>4096||h>4096){fail(GL_INVALID_VALUE);return;}if(!w||!h)return;
    vector<B> tmp(size_t(w)*h*4);U pack=c->pack,unpack=c->unpack;c->pack=c->unpack=1;
    auto& o=c->compat.old;auto scale=o.scale,bias=o.bias;bool map=o.mapColor;
    o.scale={1,1,1,1};o.bias={};o.mapColor=false;
    readPixelsRaw116(x,y,w,h,GL_RGBA,GL_UNSIGNED_BYTE,tmp.data());o.scale=scale;o.bias=bias;o.mapColor=map;
    if(!c->error)raw140DrawPixels(w,h,GL_RGBA,GL_UNSIGNED_BYTE,tmp.data());c->pack=pack;c->unpack=unpack;
}
static void APIENTRY raw140Bitmap(I w,I h,F bx,F by,F dx,F dy,const GLubyte* data){
    auto& o=c->compat.old;if(!outside()||!o.valid)return;
    if(w<0||h<0||w>4096||h>4096){fail(GL_INVALID_VALUE);return;}
    if(w&&h&&data){
        if(!writable4())return;
        int pitch=((w+7)/8+c->unpack-1)&~(c->unpack-1);
        I x=I(floor(o.raster[0]-bx)),y=I(floor(o.raster[1]-by));
        vector<B> row(w*4);for(int i=0;i<w;i++)for(int k=0;k<4;k++)row[i*4+k]=byte4(o.rasterColor[k]);
        for(int j=0;j<h;j++)if(U(y+j)<c->fb[0].height){
            int start=-1;for(int i=0;i<=w;i++){
                bool bit=i<w&&U(x+i)<c->fb[0].width&&(data[j*pitch+i/8]&(128>>(i%8)));
                if(bit&&start<0)start=i;
                if(!bit&&start>=0){put4(x+start,y+j,i-start,1,row.data());start=-1;}
            }
        }
    }
    o.raster[0]+=dx;o.raster[1]+=dy;
}
}
