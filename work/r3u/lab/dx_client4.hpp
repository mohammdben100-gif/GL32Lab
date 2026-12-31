#pragma once
namespace gpu {
static int typeBytes4(E t){
    switch(t){case GL_UNSIGNED_BYTE:case GL_BYTE:return 1;case GL_SHORT:case GL_UNSIGNED_SHORT:return 2;
    case GL_UNSIGNED_INT:case GL_INT:case GL_FLOAT:return 4;case GL_DOUBLE:return 8;}return 0;
}
static void array4(int n,int size,E type,int stride,const void* data){
    if(!outside())return;if(size<1||size>4||stride<0){fail(GL_INVALID_VALUE);return;}
    if(!typeBytes4(type)){fail(GL_INVALID_ENUM);return;}
    if(bound(GL_ARRAY_BUFFER)){fail();return;}
    auto& a=c->compat.client.a[n];a={size,type,stride,data,a.enabled};
}
static void APIENTRY dVertexPointer(I n,E t,I s,const void* p){if(n<2){fail(GL_INVALID_VALUE);return;}array4(0,n,t,s,p);}
static void APIENTRY dNormalPointer(E t,I s,const void* p){array4(1,3,t,s,p);}
static void APIENTRY dColorPointer(I n,E t,I s,const void* p){if(n<3){fail(GL_INVALID_VALUE);return;}array4(2,n,t,s,p);}
static void APIENTRY dIndexPointer(E t,I s,const void* p){array4(3,1,t,s,p);}
static void APIENTRY dEdgeFlagPointer(I s,const void* p){array4(4,1,GL_UNSIGNED_BYTE,s,p);}
static void APIENTRY dFogCoordPointer(E t,I s,const void* p){if(t!=GL_FLOAT&&t!=GL_DOUBLE){fail(GL_INVALID_ENUM);return;}array4(5,1,t,s,p);}
static void APIENTRY dSecondaryColorPointer(I n,E t,I s,const void* p){if(n!=3){fail(GL_INVALID_VALUE);return;}array4(6,n,t,s,p);}
static void APIENTRY dTexCoordPointer(I n,E t,I s,const void* p){array4(clientSlot(GL_TEXTURE_COORD_ARRAY),n,t,s,p);}
static void APIENTRY dClientActiveTexture(E v){if(v<GL_TEXTURE0||v>=GL_TEXTURE0+8){fail(GL_INVALID_ENUM);return;}c->compat.client.unit=v-GL_TEXTURE0;}
static void clientToggle(E e,bool v){int i=clientSlot(e);if(i<0){fail(GL_INVALID_ENUM);return;}c->compat.client.a[i].enabled=v;}
static void APIENTRY dEnableClientState(E e){clientToggle(e,true);}
static void APIENTRY dDisableClientState(E e){clientToggle(e,false);}
static void APIENTRY dGetPointerv(E p,void** v){
    int slot=-1;switch(p){
    case GL_VERTEX_ARRAY_POINTER:slot=0;break;case GL_NORMAL_ARRAY_POINTER:slot=1;break;
    case GL_COLOR_ARRAY_POINTER:slot=2;break;case GL_INDEX_ARRAY_POINTER:slot=3;break;
    case GL_EDGE_FLAG_ARRAY_POINTER:slot=4;break;case GL_FOG_COORD_ARRAY_POINTER:slot=5;break;
    case GL_SECONDARY_COLOR_ARRAY_POINTER:slot=6;break;case GL_TEXTURE_COORD_ARRAY_POINTER:slot=7+c->compat.client.unit;break;
    case GL_SELECTION_BUFFER_POINTER:*v=c->compat.capture.select;return;
    case GL_FEEDBACK_BUFFER_POINTER:*v=c->compat.capture.feedback;return;
    default:fail(GL_INVALID_ENUM);return;}
    *v=const_cast<void*>(c->compat.client.a[slot].data);
}
template<class T>static F readA4(const B* p,bool norm){T x;memcpy(&x,p,sizeof x);return norm?channel(x):F(x);}
static void APIENTRY dArrayElement(I index){
    if(index<0){fail(GL_INVALID_VALUE);return;}
    auto& f=c->fixed;auto& old=c->compat.old;
    for(int i=14;i>=0;i--){
        auto& a=c->compat.client.a[i];if(!a.enabled)continue;
        int size=typeBytes4(a.type);uint64_t offset=uint64_t(index)*(a.stride?a.stride:a.size*size);
        if(!a.data||offset+size*a.size>UINTPTR_MAX-uintptr_t(a.data)){fail();return;}
        auto p=(const B*)a.data+offset;Four val{0,0,0,1};bool norm=i==1||i==2||i==6;
        for(int k=0;k<a.size;k++,p+=size)switch(a.type){
        case GL_FLOAT:val[k]=readA4<F>(p,false);break;case GL_DOUBLE:val[k]=readA4<double>(p,false);break;
        case GL_BYTE:val[k]=readA4<GLbyte>(p,norm);break;case GL_UNSIGNED_BYTE:val[k]=readA4<B>(p,norm);break;
        case GL_SHORT:val[k]=readA4<GLshort>(p,norm);break;case GL_UNSIGNED_SHORT:val[k]=readA4<GLushort>(p,norm);break;
        case GL_INT:val[k]=readA4<I>(p,norm);break;case GL_UNSIGNED_INT:val[k]=readA4<U>(p,norm);break;}
        switch(i){
        case 0:vertex(val[0],val[1],val[2],val[3]);break;case 1:val[3]=0;normal4(val);break;
        case 2:color4(val);break;case 3:old.index=val[0];break;case 4:old.edge=val[0]!=0;break;case 5:f.aux[3]=val[0];break;
        case 6:std::copy_n(val.begin(),3,f.aux.begin());break;default:f.uv[i-7]=val;}
    }
}
static void APIENTRY dInterleavedArrays(E fmt,I stride,const void* data){
    // components for texcoords, color (negative denotes U8), normal, position
    static const I kinds[][4]={{0,0,0,2},{0,0,0,3},{0,-4,0,2},{0,-4,0,3},{0,3,0,3},{0,0,3,3},{0,4,3,3},
        {2,0,0,3},{4,0,0,4},{2,-4,0,3},{2,3,0,3},{2,0,3,3},{2,4,3,3},{4,4,3,4}};
    if(fmt<GL_V2F||fmt>GL_T4F_C4F_N3F_V4F){fail(GL_INVALID_ENUM);return;}
    if(stride<0){fail(GL_INVALID_VALUE);return;}if(bound(GL_ARRAY_BUFFER)){fail();return;}
    auto& kind=kinds[fmt-GL_V2F];int slots[]={7+c->compat.client.unit,2,1,0};auto& a=c->compat.client.a;
    if(!stride)for(auto v:kind)stride+=v<0?-v:v*4;
    int off=0;a[3].enabled=a[4].enabled=false;
    for(int j=0;j<4;j++){int n=kind[j],i=slots[j];a[i].enabled=n!=0;
        if(n){array4(i,abs(n),n<0?GL_UNSIGNED_BYTE:GL_FLOAT,stride,(const void*)(uintptr_t(data)+off));off+=n<0?-n:n*4;}}
}
static void APIENTRY dPushClientAttrib(GLbitfield m){
    auto& x=c->compat;if(x.clientStack.size()>=16){fail(GL_STACK_OVERFLOW);return;}
    if(m!=GL_CLIENT_ALL_ATTRIB_BITS&&(m&~3u)){fail(GL_INVALID_VALUE);return;}
    auto& t=x.clientStack.emplace_back(ClientSave4{m,c->pack,c->unpack,x.client,{},{}});
    if(m&GL_CLIENT_PIXEL_STORE_BIT){
        t.packState=c->pack116;t.unpackState=c->unpack140;
        t.packName=bound(GL_PIXEL_PACK_BUFFER);t.unpackName=bound(GL_PIXEL_UNPACK_BUFFER);
    }
}
static void APIENTRY dPopClientAttrib(){
    auto& x=c->compat;if(x.clientStack.empty()){fail(GL_STACK_UNDERFLOW);return;}auto& t=x.clientStack.back();
    if(t.mask&GL_CLIENT_PIXEL_STORE_BIT){
        c->pack=t.pack;c->unpack=t.unpack;c->pack116=t.packState;c->unpack140=t.unpackState;
        bound(GL_PIXEL_PACK_BUFFER)=t.packName;bound(GL_PIXEL_UNPACK_BUFFER)=t.unpackName;
    }
    if(t.mask&GL_CLIENT_VERTEX_ARRAY_BIT)x.client=t.client;x.clientStack.pop_back();
    if(!c->group->deletedBuffers.empty())c->group->collect();
}
static void APIENTRY dPushAttrib(GLbitfield m){
    auto& x=c->compat;auto& f=c->fixed;
    if(x.stack.size()>=16){fail(GL_STACK_OVERFLOW);return;}
    if(m!=GL_ALL_ATTRIB_BITS&&(m&~(GL_CURRENT_BIT|GL_ENABLE_BIT|GL_PIXEL_MODE_BIT|GL_LIGHTING_BIT|GL_LINE_BIT|GL_POLYGON_STIPPLE_BIT))){fail();return;}
    x.stack.push_back({m,x.old,f.color,f.uv[0],f.aux,f.alphaRef,c->blend,c->depth,c->cull,c->scissor,c->blendTargets,c->colorMasks});
}
static void APIENTRY dPopAttrib(){
    auto& x=c->compat;auto& a=x.old;auto& f=c->fixed;if(x.stack.empty()){fail(GL_STACK_UNDERFLOW);return;}auto& t=x.stack.back();auto& s=t.old;
    if(t.mask&GL_CURRENT_BIT){f.color=t.color;f.uv[0]=t.uv;f.aux=t.aux;a.normal=s.normal;a.edge=s.edge;a.index=s.index;a.raster=s.raster;a.rasterColor=s.rasterColor;a.valid=s.valid;}
    if(t.mask&GL_COLOR_BUFFER_BIT){c->blend=t.blend;c->blendTargets=t.blendTargets;c->colorMasks=t.masks;c->colorMask=t.masks[0];c->dirty=true;}
    if(t.mask&GL_ENABLE_BIT){a.enabled=s.enabled;c->blend=t.blend;c->blendTargets=t.blendTargets;c->depth=t.depth;c->cull=t.cull;c->scissor=t.scissor;c->dirty=true;}
    if(t.mask&GL_LIGHTING_BIT){std::copy_n(s.mat,2,a.mat);std::copy_n(s.lamp,8,a.lamp);a.global=s.global;a.shade=s.shade;a.two=s.two;a.local=s.local;}
    if(t.mask&GL_LINE_BIT){a.pattern=s.pattern;a.repeat=s.repeat;}
    if(t.mask&GL_POLYGON_STIPPLE_BIT)a.stipple=s.stipple;
    if(t.mask&GL_PIXEL_MODE_BIT){a.scale=s.scale;a.bias=s.bias;a.zx=s.zx;a.zy=s.zy;a.mapColor=s.mapColor;}
    x.stack.pop_back();
}
static void clientDraw4(E mode,I first,I n){
    if(n<0||first<0||int64_t(first)+n>INT_MAX||n>1048576){fail(GL_INVALID_VALUE);return;}
    if(!outside())return;dBegin(mode);if(!c->fixed.inside)return;
    for(I j=0;j<n;j++)dArrayElement(first+j);dEnd();
}
}
