#pragma once
namespace gpu {
static void APIENTRY dSampleCoverage(F v,B invert){
    F value=std::isnan(v)?0.f:std::clamp(v,0.f,1.f);
    c->coverageValue=value;c->invertCoverage=invert!=0;c->dirty=true;
}
static void APIENTRY dHint(E target,E mode){
    if(target!=GL_FRAGMENT_SHADER_DERIVATIVE_HINT||(mode!=GL_FASTEST&&mode!=GL_NICEST&&mode!=GL_DONT_CARE)){fail(GL_INVALID_ENUM);return;}
    c->derivative=mode;
}
static void APIENTRY dCullFace(E face){
    if(face!=GL_FRONT&&face!=GL_BACK&&face!=GL_FRONT_AND_BACK){fail(GL_INVALID_ENUM);return;}
    c->cullFace=face;c->dirty=true;
}
static void APIENTRY dFrontFace(E face){
    if(face!=GL_CW&&face!=GL_CCW){fail(GL_INVALID_ENUM);return;}c->front=face;c->dirty=true;
}
static void APIENTRY dPolygonMode(E face,E mode){
    if(face!=GL_FRONT_AND_BACK||(mode!=GL_LINE&&mode!=GL_FILL)){fail(GL_INVALID_ENUM);return;}
    c->poly=mode;c->dirty=true;
}
static void APIENTRY dPolygonOffset(F slope,F units){c->slope=slope;c->bias=units;c->dirty=true;}
static void APIENTRY dScissor(I x,I y,I w,I h){
    if(w<0||h<0){fail(GL_INVALID_VALUE);return;}c->box={x,y,w,h};c->dirty=true;
}
static void APIENTRY dDepthMask(B v){c->writeDepth=v!=0;c->dirty=true;}
static void APIENTRY dDepthFunc(E v){if(v<GL_NEVER||v>GL_ALWAYS){fail(GL_INVALID_ENUM);return;}c->cmp=v;c->dirty=true;}
static void APIENTRY dDepthRange(GLdouble n,GLdouble f){
    n=std::clamp(n,0.,1.);f=std::clamp(f,0.,1.);
    // D3D viewports take ordered endpoints. Reflect clip-space Z at the
    // final vertex-producing stage to preserve both clipping planes.
    if(c->nearZ==F(n)&&c->farZ==F(f))return;
    c->nearZ=F(n);c->farZ=F(f);
    c->globals.screen[2]=c->nearZ;c->globals.screen[3]=c->farZ;
    c->dirty=c->params=true;
}
static void APIENTRY dDrawBuffers(I count,const E* b){
    if(count<0||count>8){fail(GL_INVALID_VALUE);return;}
    std::array<int,8> next;next.fill(-1);U used=0;
    for(I j=0;j<count;j++)if(b[j]!=GL_NONE){
        if((c->draw&&(b[j]<GL_COLOR_ATTACHMENT0||b[j]>GL_COLOR_ATTACHMENT7))||(!c->draw&&(b[j]!=GL_BACK||j))){fail();return;}
        U index=c->draw?b[j]-GL_COLOR_ATTACHMENT0:0;
        if(used&(1u<<index)){fail();return;}used|=1u<<index;next[j]=index;
    }
    auto& f=c->fb[c->draw];f.routes=next;f.writable=next[0]>=0;c->dirty=true;
}
static void APIENTRY dDrawBuffer(E b){dDrawBuffers(1,&b);}
static void APIENTRY dReadBuffer(E b){
    auto& f=c->fb[c->read];
    if(b!=GL_NONE&&(c->read?(b<GL_COLOR_ATTACHMENT0||b>GL_COLOR_ATTACHMENT7):b!=GL_BACK)){fail();return;}
    f.readable=b!=GL_NONE;f.readIndex=f.readable&&c->read?b-GL_COLOR_ATTACHMENT0:0;
}
static D3D11_BLEND blendFactor(E f,bool alpha=false){
    switch(f){
    case GL_ONE:return D3D11_BLEND_ONE;case GL_ZERO:return D3D11_BLEND_ZERO;
    case GL_SRC_ALPHA:return D3D11_BLEND_SRC_ALPHA;case GL_ONE_MINUS_SRC_ALPHA:return D3D11_BLEND_INV_SRC_ALPHA;
    case GL_DST_ALPHA:return D3D11_BLEND_DEST_ALPHA;case GL_ONE_MINUS_DST_ALPHA:return D3D11_BLEND_INV_DEST_ALPHA;
    case GL_SRC_COLOR:return alpha?D3D11_BLEND_SRC_ALPHA:D3D11_BLEND_SRC_COLOR;
    case GL_ONE_MINUS_SRC_COLOR:return alpha?D3D11_BLEND_INV_SRC_ALPHA:D3D11_BLEND_INV_SRC_COLOR;
    case GL_DST_COLOR:return alpha?D3D11_BLEND_DEST_ALPHA:D3D11_BLEND_DEST_COLOR;
    case GL_ONE_MINUS_DST_COLOR:return alpha?D3D11_BLEND_INV_DEST_ALPHA:D3D11_BLEND_INV_DEST_COLOR;
    case GL_CONSTANT_COLOR:case GL_CONSTANT_ALPHA:return D3D11_BLEND_BLEND_FACTOR;
    case GL_ONE_MINUS_CONSTANT_COLOR:case GL_ONE_MINUS_CONSTANT_ALPHA:return D3D11_BLEND_INV_BLEND_FACTOR;
    case GL_SRC_ALPHA_SATURATE:return alpha?D3D11_BLEND_ONE:D3D11_BLEND_SRC_ALPHA_SAT;
    default:return D3D11_BLEND(0);}
}
static D3D11_BLEND_OP blendOp(E op){
    switch(op){case GL_FUNC_ADD:return D3D11_BLEND_OP_ADD;case GL_FUNC_SUBTRACT:return D3D11_BLEND_OP_SUBTRACT;
    case GL_FUNC_REVERSE_SUBTRACT:return D3D11_BLEND_OP_REV_SUBTRACT;case GL_MIN:return D3D11_BLEND_OP_MIN;
    case GL_MAX:return D3D11_BLEND_OP_MAX;default:return D3D11_BLEND_OP(0);}
}
static void APIENTRY dBlendFuncSeparate(E s,E d,E sa,E da){
    // GL 3.2 section 4.1 allows saturation only for the source factors.
    // Validate both pairs before mutating any channel or dirty flags.
    if(d==GL_SRC_ALPHA_SATURATE||da==GL_SRC_ALPHA_SATURATE||
       !blendFactor(s)||!blendFactor(d)||!blendFactor(sa)||!blendFactor(da)){
        fail(GL_INVALID_ENUM);return;
    }
    auto color=[](E x){return x==GL_CONSTANT_COLOR||x==GL_ONE_MINUS_CONSTANT_COLOR;};
    auto alpha=[](E x){return x==GL_CONSTANT_ALPHA||x==GL_ONE_MINUS_CONSTANT_ALPHA;};
    if((color(s)&&alpha(d))||(color(d)&&alpha(s))){fail();return;}
    c->factors={s,d,sa,da};c->alphaBlend=alpha(s)||alpha(d);c->dirty=true;
}
static void APIENTRY dBlendFunc(E s,E d){dBlendFuncSeparate(s,d,s,d);}
static void APIENTRY dBlendEquationSeparate(E a,E b){
    if(!blendOp(a)||!blendOp(b)){fail(GL_INVALID_ENUM);return;}c->equations={a,b};c->dirty=true;
}
static void APIENTRY dBlendEquation(E e){dBlendEquationSeparate(e,e);}
static void APIENTRY dBlendColor(F r,F g,F b,F a){
    F col[]={r,g,b,a};for(int k=0;k<4;k++)c->blendColor[k]=std::clamp(col[k],0.f,1.f);c->dirty=true;
}
static D3D11_STENCIL_OP stencilOp(E v){
    switch(v){case GL_KEEP:return D3D11_STENCIL_OP_KEEP;case GL_ZERO:return D3D11_STENCIL_OP_ZERO;
    case GL_REPLACE:return D3D11_STENCIL_OP_REPLACE;case GL_INCR:return D3D11_STENCIL_OP_INCR_SAT;
    case GL_DECR:return D3D11_STENCIL_OP_DECR_SAT;case GL_INVERT:return D3D11_STENCIL_OP_INVERT;
    case GL_INCR_WRAP:return D3D11_STENCIL_OP_INCR;case GL_DECR_WRAP:return D3D11_STENCIL_OP_DECR;
    default:return D3D11_STENCIL_OP(0);}
}
template<class Fn>static void stencilFaces(E f,Fn fn){
    if(f!=GL_FRONT&&f!=GL_BACK&&f!=GL_FRONT_AND_BACK){fail(GL_INVALID_ENUM);return;}
    if(f!=GL_BACK)fn(c->st[0]);if(f!=GL_FRONT)fn(c->st[1]);c->dirty=true;
}
static void APIENTRY dStencilFuncSeparate(E face,E op,I ref,U mask){
    if(op<GL_NEVER||op>GL_ALWAYS){fail(GL_INVALID_ENUM);return;}
    stencilFaces(face,[&](Stencil& s){s.func=op;s.ref=std::clamp(ref,0,255);s.read=mask&255;});
}
static void APIENTRY dStencilFunc(E op,I ref,U mask){dStencilFuncSeparate(GL_FRONT_AND_BACK,op,ref,mask);}
static void APIENTRY dStencilOpSeparate(E face,E a,E b,E d){
    if(!stencilOp(a)||!stencilOp(b)||!stencilOp(d)){fail(GL_INVALID_ENUM);return;}
    stencilFaces(face,[&](Stencil& s){s.a=a;s.b=b;s.d=d;});
}
static void APIENTRY dStencilOp(E a,E b,E d){dStencilOpSeparate(GL_FRONT_AND_BACK,a,b,d);}
static void APIENTRY dStencilMaskSeparate(E face,U m){stencilFaces(face,[&](Stencil& s){s.write=m&255;});}
static void APIENTRY dStencilMask(U m){dStencilMaskSeparate(GL_FRONT_AND_BACK,m);}
static B APIENTRY dIsEnabled(E n){
    if(c->testProfile==1&&legacyCap96(n)){fail(GL_INVALID_ENUM);return false;}
    if(oldEnable(n))return on4(n);if(clientSlot(n)>=0)return c->compat.client.a[clientSlot(n)].enabled;
    switch(n){
    case GL_TEXTURE_2D:return !c->unit&&c->fixed.textured;
    case GL_COLOR_SUM:return c->fixed.sum;
    case GL_FOG:return c->fixed.fog;
    case GL_ALPHA_TEST:return c->fixed.alpha;
    case GL_SCISSOR_TEST:return c->scissor;case GL_DEPTH_TEST:return c->depth;
    case GL_DEPTH_CLAMP:return c->clampZ105;
    case GL_STENCIL_TEST:return c->stencil;case GL_CULL_FACE:return c->cull;case GL_BLEND:return c->blend;
    case GL_PRIMITIVE_RESTART:return c->restart;case GL_RASTERIZER_DISCARD:return c->discard;
    case GL_POLYGON_OFFSET_FILL:return c->offset;case GL_DITHER:return false;
    case GL_COLOR_LOGIC_OP:return c->logic;
    case GL_SAMPLE_COVERAGE:return c->coverage;
    case GL_SAMPLE_ALPHA_TO_COVERAGE:return c->alphaCoverage;
    case GL_SAMPLE_ALPHA_TO_ONE:return c->alphaOne;
    case 0x8642:return c->programPoint79;
    case GL_MULTISAMPLE:return c->multi;
    case GL_SAMPLE_MASK:if(ssaa)return c->sampleMask;break;}
    fail(GL_INVALID_ENUM);return false;
}
#include "dx_query96.hpp"
template<class T,class D,class Fn>static T* cached(std::unordered_map<string,Ptr<T>>& map,const D& desc,Fn make){
    string key((const char*)&desc,sizeof desc);
    if(map.size()>128)map.clear();auto& ptr=map[key];if(!ptr&&!valid(make(&ptr)))return nullptr;return ptr.Get();
}
static bool pipeline(const FB& f){
    auto io=c->io.Get();auto dev=c->dev.Get();
    bool polygons=c->polygons176;
    D3D11_RASTERIZER_DESC rd={};rd.FillMode=polygons&&c->poly==GL_LINE?D3D11_FILL_WIREFRAME:D3D11_FILL_SOLID;
    rd.CullMode=!polygons||!c->cull?D3D11_CULL_NONE:c->cullFace==GL_FRONT?D3D11_CULL_FRONT:D3D11_CULL_BACK;
    rd.FrontCounterClockwise=c->front==GL_CCW;rd.DepthClipEnable=!c->clampZ105;rd.ScissorEnable=c->scissor;
    if(polygons&&c->offset&&c->poly==GL_FILL){rd.DepthBias=int(std::clamp(c->bias,-16777216.f,16777216.f));rd.SlopeScaledDepthBias=c->slope;}
    auto rs=cached(c->rs,rd,[&](ID3D11RasterizerState** s){return dev->CreateRasterizerState(&rd,s);});
    if(!rs)return false;io->RSSetState(rs);
    if(c->scissor){
        auto r=c->box;long m=1;
        auto pos=[&](int64_t x,long limit){return long(std::clamp<int64_t>(x,0,limit))*m;};
        D3D11_RECT rect={pos(r[0],f.width),pos(int64_t(f.height)-r[1]-r[3],f.height),pos(int64_t(r[0])+r[2],f.width),pos(int64_t(f.height)-r[1],f.height)};
        rect.left*=gridX(f.scaled);rect.right*=gridX(f.scaled);
        rect.top*=gridY(f.scaled);rect.bottom*=gridY(f.scaled);
        io->RSSetScissorRects(1,&rect);
    }
    D3D11_DEPTH_STENCIL_DESC ds={};ds.DepthEnable=c->depth;ds.DepthWriteMask=c->writeDepth?D3D11_DEPTH_WRITE_MASK_ALL:D3D11_DEPTH_WRITE_MASK_ZERO;
    ds.DepthFunc=D3D11_COMPARISON_FUNC(1+c->cmp-GL_NEVER);ds.StencilEnable=c->stencil;
    auto& a=c->st[0];auto& b=c->st[polygons?1:0];
    auto& selected=rd.CullMode==D3D11_CULL_FRONT?b:a;
    if(c->stencil&&polygons&&!c->cull&&(a.ref!=b.ref||a.read!=b.read||a.write!=b.write)){
        bool keep=a.a==GL_KEEP&&a.b==GL_KEEP&&a.d==GL_KEEP&&b.a==GL_KEEP&&b.b==GL_KEEP&&b.d==GL_KEEP;
        if(a.ref!=b.ref||a.read!=b.read||!keep){fail();return false;}
    }
    ds.StencilReadMask=selected.read;ds.StencilWriteMask=selected.write;
    auto ops=[](Stencil& z){return D3D11_DEPTH_STENCILOP_DESC{stencilOp(z.a),stencilOp(z.b),stencilOp(z.d),D3D11_COMPARISON_FUNC(1+z.func-GL_NEVER)};};
    ds.FrontFace=ops(a);ds.BackFace=ops(b);
    auto depth=cached(c->ds,ds,[&](ID3D11DepthStencilState** s){return dev->CreateDepthStencilState(&ds,s);});
    if(!depth)return false;io->OMSetDepthStencilState(depth,selected.ref);
    D3D11_BLEND_DESC bd={};auto& blend=bd.RenderTarget[0];auto& k=c->factors;
    auto allowsBlend=[&](int i){
        auto target=f.routes[i]==0?&f:f.routes[i]>0?f.extra[f.routes[i]-1].get():nullptr;
        return target&&componentClass(fbFormat(*target))=='f';
    };
    blend.BlendEnable=c->blend&&!c->logic&&allowsBlend(0);blend.RenderTargetWriteMask=c->colorMask;
    blend.SrcBlend=blendFactor(k[0]);blend.DestBlend=blendFactor(k[1]);
    blend.SrcBlendAlpha=blendFactor(k[2],true);blend.DestBlendAlpha=blendFactor(k[3],true);
    blend.BlendOp=blendOp(c->equations[0]);blend.BlendOpAlpha=blendOp(c->equations[1]);
    for(U i=1;i<8;++i)if(f.routes[i]>=0){
        auto& target=bd.RenderTarget[i];target=blend;
        target.BlendEnable=c->blendTargets[i]&&!c->logic&&allowsBlend(i);
        target.RenderTargetWriteMask=c->colorMasks[i];
        if(target.BlendEnable!=blend.BlendEnable||target.RenderTargetWriteMask!=blend.RenderTargetWriteMask)bd.IndependentBlendEnable=TRUE;
    }
    if(bd.IndependentBlendEnable)for(U i=1;i<8;++i)if(f.routes[i]<0)bd.RenderTarget[i]=blend;
    auto bs=cached(c->bs,bd,[&](ID3D11BlendState** s){return dev->CreateBlendState(&bd,s);});
    if(!bs)return false;
    F val[4];std::fill_n(val,4,c->blendColor[3]);io->OMSetBlendState(bs,c->alphaBlend?val:c->blendColor,~0u);return true;
}
}
