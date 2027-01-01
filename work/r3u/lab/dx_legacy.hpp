#pragma once
namespace gpu {
static Matrix& top(){return c->fixed.stack[c->fixed.mode-GL_MODELVIEW].back();}
static bool outside(){if(!c->fixed.inside)return true;fail();return false;}
static void APIENTRY dMatrixMode(E m){
    if(!outside())return;
    if(m!=GL_MODELVIEW&&m!=GL_PROJECTION&&m!=GL_TEXTURE){fail(GL_INVALID_ENUM);return;}
    c->fixed.mode=m;
}
static void APIENTRY dLoadIdentity(){if(outside())top()=Identity;}
static void APIENTRY dPushMatrix(){
    if(!outside())return;auto& stack=c->fixed.stack[c->fixed.mode-GL_MODELVIEW];
    if(stack.size()>=32){fail(GL_STACK_OVERFLOW);return;}stack.push_back(stack.back());
}
static void APIENTRY dPopMatrix(){
    if(!outside())return;auto& stack=c->fixed.stack[c->fixed.mode-GL_MODELVIEW];
    if(stack.size()==1){fail(GL_STACK_UNDERFLOW);return;}stack.pop_back();
}
static void transform(const Matrix& b,bool load=false){
    if(!outside())return;
    if(load){top()=b;return;}
    auto a=top();Matrix m{};
    for(int j=0;j<4;j++)for(int i=0;i<4;i++)for(int k=0;k<4;k++)m[j*4+i]+=a[k*4+i]*b[j*4+k];
    top()=m;
}
template<class T>static void fromArray(const T* m,bool load,bool transpose){
    Matrix mat;for(int i=0;i<16;i++)mat[i]=F(m[transpose?i/4+4*(i%4):i]);transform(mat,load);
}
static void APIENTRY dLoadMatrixf(const F* m){fromArray(m,true,false);}
static void APIENTRY dLoadMatrixd(const double* m){fromArray(m,true,false);}
static void APIENTRY dMultMatrixf(const F* m){fromArray(m,false,false);}
static void APIENTRY dMultMatrixd(const double* m){fromArray(m,false,false);}
static void APIENTRY dLoadTransposeMatrixf(const F* m){fromArray(m,true,true);}
static void APIENTRY dLoadTransposeMatrixd(const double* m){fromArray(m,true,true);}
static void APIENTRY dMultTransposeMatrixf(const F* m){fromArray(m,false,true);}
static void APIENTRY dMultTransposeMatrixd(const double* m){fromArray(m,false,true);}
static void APIENTRY dTranslatef(F x,F y,F z){Matrix m=Identity;m[12]=x;m[13]=y;m[14]=z;transform(m);}
static void APIENTRY dTranslated(double x,double y,double z){dTranslatef(x,y,z);}
static void APIENTRY dScalef(F x,F y,F z){Matrix m=Identity;m[0]=x;m[5]=y;m[10]=z;transform(m);}
static void APIENTRY dScaled(double x,double y,double z){dScalef(x,y,z);}
static void APIENTRY dRotatef(F angle,F x,F y,F z){
    F len=std::hypot(x,y,z);if(len==0){fail(GL_INVALID_VALUE);return;}
    x/=len;y/=len;z/=len;F a=angle*.017453292519943295f,v=std::cos(a),s=std::sin(a),t=1-v;
    transform({x*x*t+v,x*y*t+z*s,x*z*t-y*s,0,x*y*t-z*s,y*y*t+v,y*z*t+x*s,0,x*z*t+y*s,y*z*t-x*s,z*z*t+v,0,0,0,0,1});
}
static void APIENTRY dRotated(double a,double x,double y,double z){dRotatef(a,x,y,z);}
static void APIENTRY dOrtho(double l,double r,double b,double t,double n,double f){
    if(l==r||b==t||n==f){fail(GL_INVALID_VALUE);return;}
    Matrix m=Identity;m[0]=2/(r-l);m[5]=2/(t-b);m[10]=-2/(f-n);
    m[12]=-(r+l)/(r-l);m[13]=-(t+b)/(t-b);m[14]=-(f+n)/(f-n);transform(m);
}
static void APIENTRY dFrustum(double l,double r,double b,double t,double n,double f){
    if(l==r||b==t||n==f||n<=0||f<=0){fail(GL_INVALID_VALUE);return;}
    Matrix m{};m[0]=2*n/(r-l);m[5]=2*n/(t-b);m[8]=(r+l)/(r-l);m[9]=(t+b)/(t-b);
    m[10]=-(f+n)/(f-n);m[11]=-1;m[14]=-2*f*n/(f-n);transform(m);
}
static void APIENTRY dBegin(E mode){
    if(record4([=](){dBegin(mode);}))return;
    if(!outside())return;
    if(c->program||c->feedback||c->logic){fail();return;}
    if(mode>GL_POLYGON||mode==GL_QUAD_STRIP){fail(GL_INVALID_ENUM);return;}
    auto& k=c->fixed;k.inside=true;k.primitive=mode;k.list.clear();
}
static void vertex(F x,F y,F z=0,F w=1){
    if(record4([=](){vertex(x,y,z,w);}))return;
    auto& k=c->fixed;if(!k.inside){fail();return;}
    if(k.list.size()>=1048576){fail(GL_OUT_OF_MEMORY);return;}
    append4({x,y,z,w});
}
template<class T>static F channel(T v){
    if constexpr(std::is_floating_point_v<T>)return F(v);
    return std::max(-1.f,F(v)/F(std::numeric_limits<T>::max()));
}
static bool fixedProgram(Fixed& k){
    if(k.layout)return true;
    string log;
    string header=R"(
    cbuffer Scene:register(b0){
        column_major float4x4 model;column_major float4x4 projection;column_major float4x4 texmat;
        float4 flags;float4 fog;float4 params;float4 fogColor;uint4 pattern[8];uint4 samples;
    }
    struct V{float4 p:SV_Position;float4 color:COLOR0;float4 uv:COLOR1;float4 aux:COLOR2;};
    )";
    auto vs=compile(header+R"(
    V main(float4 p:POSITION,float4 color:COLOR0,float4 uv:COLOR1,float4 aux:COLOR2){
      V o;float4 eye=mul(model,p);o.p=mul(projection,eye);o.p.z=(o.p.z*params.y+o.p.w)*0.5;
      o.color=color;o.uv=mul(texmat,uv);o.aux=aux;if(params.z==0)o.aux.w=abs(eye.z);return o;})","vs_4_0",log);
    auto ps=compile(header+R"(
    Texture2D<float4> atlas:register(t1);SamplerState filtering:register(s0);
    float4 main(V v):SV_Target0{
      uint2 g=samples.xy;uint2 offset=uint2(v.p.xy)&(g-1u);
      uint bit=offset.x+g.x*(g.y-1-offset.y);
      if((samples.z&(1u<<bit))==0u)discard;
      if(samples.w>0){
        float2 delta=(floor(v.p.xy/float2(g))+0.5)*float2(g)-v.p.xy;
        v.color+=ddx(v.color)*delta.x+ddy(v.color)*delta.y;
        v.uv+=ddx(v.uv)*delta.x+ddy(v.uv)*delta.y;
        v.aux+=ddx(v.aux)*delta.x+ddy(v.aux)*delta.y;
      }
      if(flags.w>0){
        uint2 xy=uint2(v.p.xy)/g;uint row=(uint(flags.w)-1-xy.y)&31;
        uint value=pattern[row/4][row%4];if((value&(1u<<((xy.x&31)^7)))==0u)discard;
      }
      float4 col=v.color;
      if(flags.x>0){
        float2 uv=v.uv.xy/v.uv.w;if(params.w==0)uv.y=1-uv.y;
        float4 tex=atlas.Sample(filtering,uv);
        if(flags.x==1)col*=tex;else if(flags.x==2)col=tex;else col=float4(saturate(col.rgb+tex.rgb),col.a*tex.a);
      }
      if(flags.y!=0)col.rgb=saturate(col.rgb+v.aux.xyz);
      if(fog.x>0){
        float x=fog.y*v.aux.w;
        float k=fog.x==1?(fog.w-v.aux.w)/(fog.w-fog.z):fog.x==2?exp(-x):exp(-x*x);
        col.rgb=lerp(fogColor.rgb,col.rgb,saturate(k));
      }
      float a=col.a,b=params.x;int mode=int(flags.z);
      if(mode==1||(mode==2&&a>=b)||(mode==3&&a!=b)||(mode==4&&a>b)||(mode==5&&a<=b)||(mode==6&&a==b)||(mode==7&&a<b))discard;
      if((samples.w&16u)!=0u&&float(bit)+0.5>saturate(col.a)*float(samples.w&15u))discard;
      if((samples.w&32u)!=0u)col.a=1;
      return col;})","ps_4_0",log);
    if(!vs||!ps){fail();return false;}
    if(!valid(c->dev->CreateVertexShader(vs->GetBufferPointer(),vs->GetBufferSize(),nullptr,&k.vs))||
       !valid(c->dev->CreatePixelShader(ps->GetBufferPointer(),ps->GetBufferSize(),nullptr,&k.ps)))return false;
    D3D11_INPUT_ELEMENT_DESC layout[]={{"POSITION",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
                                      {"COLOR",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,16,D3D11_INPUT_PER_VERTEX_DATA,0},
                                      {"COLOR",1,DXGI_FORMAT_R32G32B32A32_FLOAT,0,32,D3D11_INPUT_PER_VERTEX_DATA,0},
                                      {"COLOR",2,DXGI_FORMAT_R32G32B32A32_FLOAT,0,48,D3D11_INPUT_PER_VERTEX_DATA,0}};
    k.matrices=makeBuffer(sizeof(LegacyConstants),D3D11_BIND_CONSTANT_BUFFER);
    return k.matrices&&valid(c->dev->CreateInputLayout(layout,4,vs->GetBufferPointer(),vs->GetBufferSize(),&k.layout));
}
static void APIENTRY dEnd(){
    if(record4([](){dEnd();}))return;
    auto& k=c->fixed;if(!k.inside){fail();return;}k.inside=false;
    if(k.list.empty()||c->discard)return;
    if(c->compat.capture.mode!=GL_RENDER){capture4();return;}
    finish4();if(k.list.empty())return;
    auto& f=c->fb[c->draw];if(frameStatus(f)!=GL_FRAMEBUFFER_COMPLETE||f.layered||std::any_of(f.routes.begin()+1,f.routes.end(),[](int i){return i>=0;})||fbFormat(f)!=DXGI_FORMAT_R8G8B8A8_UNORM||uint64_t(c->y)+c->h>f.height||uint64_t(c->x)+c->w>f.width){fail();return;}
    if(c->cull&&c->cullFace==GL_FRONT_AND_BACK&&k.primitive>=GL_TRIANGLES)return;
    auto mode=D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
    switch(k.primitive){
    case GL_POINTS:mode=D3D11_PRIMITIVE_TOPOLOGY_POINTLIST;break;
    case GL_LINES:mode=D3D11_PRIMITIVE_TOPOLOGY_LINELIST;break;
    case GL_LINE_LOOP:k.list.push_back(k.list.front());[[fallthrough]];
    case GL_LINE_STRIP:mode=D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP;break;
    case GL_TRIANGLE_STRIP:mode=D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;break;
    case GL_TRIANGLE_FAN:case GL_POLYGON:case GL_QUADS:{
        vector<LegacyVertex> tris;
        if(k.primitive==GL_QUADS){for(size_t i=0;i+3<k.list.size();i+=4)for(int j:{0,1,2,0,2,3})tris.push_back(k.list[i+j]);}
        else for(size_t i=1;i+1<k.list.size();i++)tris.insert(tris.end(),{k.list[0],k.list[i],k.list[i+1]});
        k.list.swap(tris);break;}
    }
    c->polygons176=k.primitive>=GL_TRIANGLES;
    c->dirty=true;if(k.list.empty()||!fixedProgram(k)||!pipeline(f))return;
    auto io=c->io.Get();U size=U(k.list.size()*sizeof(LegacyVertex));
    if(!k.vbo||k.capacity<size){
        D3D11_BUFFER_DESC d={};d.ByteWidth=std::max(size,4096u);d.BindFlags=D3D11_BIND_VERTEX_BUFFER;
        d.Usage=D3D11_USAGE_DYNAMIC;d.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
        if(!valid(c->dev->CreateBuffer(&d,nullptr,&k.vbo)))return;k.capacity=d.ByteWidth;
    }
    D3D11_MAPPED_SUBRESOURCE m{};if(!valid(io->Map(k.vbo.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&m)))return;
    memcpy(m.pData,k.list.data(),size);io->Unmap(k.vbo.Get(),0);++c->stat.uploads;
    LegacyConstants data{k.stack[0].back(),k.stack[1].back(),k.stack[2].back(),
      {k.textured?(k.env==GL_MODULATE?1.f:k.env==GL_REPLACE?2.f:3.f):0.f,F(k.sum),k.alpha?F(k.alphaFunc-GL_NEVER+1):0.f,0},
      {k.fog?(k.fogMode==GL_LINEAR?1.f:k.fogMode==GL_EXP?2.f:3.f):0.f,k.density,k.fogStart,k.fogEnd},
      {k.alphaRef,c->nearZ>c->farZ?-1.f:1.f,F(k.source==GL_FOG_COORD),0},k.fogColor};
    U sx=gridX(f.scaled),sy=gridY(f.scaled);
    data.samples[0]=sx;data.samples[1]=sy;data.samples[2]=coverage5(f);data.samples[3]=sampleState5(f);
    if(k.primitive>=GL_TRIANGLES&&on4(GL_POLYGON_STIPPLE)){
        data.flags[3]=F(f.height);memcpy(data.pattern,c->compat.old.stipple.data(),128);
    }
    if(k.textured){
        static thread_local Program texProgram;
        if(texProgram.uniforms.empty()){
            texProgram.uniforms.push_back({"fixedTexture","sampler2D",GL_SAMPLER_2D,1,0,-1});
            texProgram.uniforms.back().samplers68[1]=0;texProgram.values.append(1,1);
        }
        if(!sampleTextures(texProgram))return;data.params[3]=F(c->globals.imageFlags[1][0]);
    }
    if(!k.valid||memcmp(&k.previous,&data,sizeof data)){
        io->UpdateSubresource(k.matrices.Get(),0,nullptr,&data,0,0);k.previous=data;k.valid=true;++c->stat.uploads;
    }
    io->PSSetConstantBuffers(0,1,k.matrices.GetAddressOf());
    D3D11_VIEWPORT vp={F(c->x*sx),F((f.height-c->y-c->h)*sy),F(c->w*sx),F(c->h*sy),std::min(c->nearZ,c->farZ),std::max(c->nearZ,c->farZ)};io->RSSetViewports(1,&vp);
    View* rt=f.output(0)?f.output(0)->view.Get():nullptr;io->OMSetRenderTargets(1,&rt,f.depth.Get());
    U stride=sizeof(LegacyVertex),off=0;io->IASetInputLayout(k.layout.Get());io->IASetPrimitiveTopology(mode);
    io->IASetVertexBuffers(0,1,k.vbo.GetAddressOf(),&stride,&off);io->VSSetConstantBuffers(0,1,k.matrices.GetAddressOf());
    io->VSSetShader(k.vs.Get(),nullptr,0);io->GSSetShader(nullptr,nullptr,0);io->PSSetShader(k.ps.Get(),nullptr,0);
    if(k.primitive==GL_POINTS&&c->pointSize!=1&&!expandPrimitive(true,true))return;
    if(k.primitive>=GL_LINES&&k.primitive<=GL_LINE_STRIP&&c->lineWidth!=1&&!expandPrimitive(false,true))return;
    depthWrite75(c->fb[c->draw]);
    issueDraw91([&]{io->Draw(U(k.list.size()),0);},false,Counter91::Input);++c->stat.draws;
}
static void rect(F x,F y,F x2,F y2){
    if(record4([=](){rect(x,y,x2,y2);}))return;
    if(!outside())return;dBegin(GL_QUADS);if(!c->fixed.inside)return;
    vertex(x,y);vertex(x2,y);vertex(x2,y2);vertex(x,y2);dEnd();
}
}
