#pragma once
namespace gpu {
template<class T>static Four loadColor4(const T* v){return {channel(v[0]),channel(v[1]),channel(v[2]),channel(v[3])};}
template<class T>static void readColor4(Four col,T* out){
    for(int i=0;i<4;i++)if constexpr(std::is_integral_v<T>)out[i]=T(double(std::clamp(col[i],-1.f,1.f))*2147483647.);else out[i]=col[i];
}
template<class T>static void lights(E light,E p,const T* v,T* result,bool scalar=false){
    if(light<GL_LIGHT0||light>GL_LIGHT7){fail(GL_INVALID_ENUM);return;}
    auto& l=c->compat.old.lamp[light-GL_LIGHT0];F* a=nullptr;Four* f=nullptr;
    switch(p){
    case GL_AMBIENT:f=&l.ambient;break;case GL_DIFFUSE:f=&l.diffuse;break;case GL_SPECULAR:f=&l.specular;break;
    case GL_POSITION:f=&l.pos;break;case GL_SPOT_DIRECTION:f=&l.dir;break;
    case GL_CONSTANT_ATTENUATION:a=&l.constant;break;case GL_LINEAR_ATTENUATION:a=&l.linear;break;case GL_QUADRATIC_ATTENUATION:a=&l.quad;break;
    case GL_SPOT_EXPONENT:a=&l.power;break;case GL_SPOT_CUTOFF:a=&l.spot;break;default:fail(GL_INVALID_ENUM);return;}
    if(a){if(result)*result=T(*a);else if(*v<0||(p==GL_SPOT_CUTOFF&&*v>90&&*v!=180)||(p==GL_SPOT_EXPONENT&&*v>128))fail(GL_INVALID_VALUE);else *a=F(*v);return;}
    if(scalar){fail(GL_INVALID_ENUM);return;}
    if(p==GL_POSITION||p==GL_SPOT_DIRECTION){
        if(result){for(int i=0;i<(p==GL_POSITION?4:3);i++)result[i]=T((*f)[i]);}
        else *f=eye4({F(v[0]),F(v[1]),F(v[2]),p==GL_POSITION?F(v[3]):0.f});
    }else if(result)readColor4(*f,result);else *f=loadColor4(v);
}
template<class T>static void model4(E p,const T* v,bool scalar){
    auto& o=c->compat.old;
    if(p==GL_LIGHT_MODEL_LOCAL_VIEWER)o.local=*v!=0;
    else if(p==GL_LIGHT_MODEL_TWO_SIDE)o.two=*v!=0;
    else if(p==GL_LIGHT_MODEL_AMBIENT&&!scalar)o.global=loadColor4(v);
    else fail(GL_INVALID_ENUM);
}
static bool material4(E p){return p==GL_DIFFUSE||p==GL_AMBIENT||p==GL_SPECULAR||p==GL_EMISSION||p==GL_AMBIENT_AND_DIFFUSE;}
static void APIENTRY dColorMaterial(E f,E p){
    if((f!=GL_FRONT&&f!=GL_BACK&&f!=GL_FRONT_AND_BACK)||!material4(p)){fail(GL_INVALID_ENUM);return;}
    c->compat.old.colorFace=f;c->compat.old.material=p;
}
static void paint4(Mat4& m,E p,Four v){
    if(p==GL_AMBIENT||p==GL_AMBIENT_AND_DIFFUSE)m.ambient=v;
    if(p==GL_DIFFUSE||p==GL_AMBIENT_AND_DIFFUSE)m.diffuse=v;
    if(p==GL_SPECULAR)m.specular=v;if(p==GL_EMISSION)m.emission=v;
}
template<class T>static void materialSet(E f,E p,const T* v,bool scalar){
    if((f!=GL_FRONT&&f!=GL_BACK&&f!=GL_FRONT_AND_BACK)||(p!=GL_SHININESS&&(scalar||!material4(p)))){fail(GL_INVALID_ENUM);return;}
    if(p==GL_SHININESS&&(*v<0||*v>128)){fail(GL_INVALID_VALUE);return;}
    for(int i=0;i<2;i++)if(f==GL_FRONT_AND_BACK||f==E(i?GL_BACK:GL_FRONT)){
        auto& m=c->compat.old.mat[i];if(p==GL_SHININESS)m.power=*v;else paint4(m,p,loadColor4(v));
    }
}
template<class T>static void materialGet(E f,E p,T* out){
    if((f!=GL_FRONT&&f!=GL_BACK)||p==GL_AMBIENT_AND_DIFFUSE||(!material4(p)&&p!=GL_SHININESS)){fail(GL_INVALID_ENUM);return;}
    auto& m=c->compat.old.mat[f==GL_BACK];
    if(p==GL_SHININESS)*out=T(m.power);else readColor4(p==GL_AMBIENT?m.ambient:p==GL_DIFFUSE?m.diffuse:p==GL_EMISSION?m.emission:m.specular,out);
}
static bool plane4(const Four& v,Four& out){
    // Solve transpose(modelview) * eyePlane = objectPlane.
    auto& m=c->fixed.stack[0].back();double a[4][5]{};
    for(int i=0;i<4;i++){for(int j=0;j<4;j++)a[i][j]=m[i*4+j];a[i][4]=v[i];}
    for(int i=0;i<4;i++){
        int best=i;for(int j=i+1;j<4;j++)if(fabs(a[j][i])>fabs(a[best][i]))best=j;
        if(fabs(a[best][i])<1e-18)return false;
        if(i!=best)std::swap(a[i],a[best]);
        double d=a[i][i];for(auto& x:a[i])x/=d;
        for(int j=0;j<4;j++)if(j!=i){double x=a[j][i];for(int k=0;k<5;k++)a[j][k]-=x*a[i][k];}
    }
    for(int i=0;i<4;i++)out[i]=F(a[i][4]);return true;
}
static void APIENTRY dClipPlane(E n,const double* v){
    if(n<GL_CLIP_PLANE0||n>GL_CLIP_PLANE0+7){fail(GL_INVALID_ENUM);return;}
    if(!plane4({F(v[0]),F(v[1]),F(v[2]),F(v[3])},c->compat.old.clips[n-GL_CLIP_PLANE0]))fail();
}
static void APIENTRY dGetClipPlane(E n,double* out){
    if(n<GL_CLIP_PLANE0||n>GL_CLIP_PLANE0+7){fail(GL_INVALID_ENUM);return;}
    auto& plane=c->compat.old.clips[n-GL_CLIP_PLANE0];std::copy(plane.begin(),plane.end(),out);
}
template<class T>static void texgen4(E axis,E p,const T* v,T* result,bool scalar=false){
    if(axis<GL_S||axis>GL_Q){fail(GL_INVALID_ENUM);return;}auto& g=c->compat.old.coord[axis-GL_S];
    if(p==GL_TEXTURE_GEN_MODE){
        if(result)*result=T(g.gen);
        else if(*v==GL_OBJECT_LINEAR||*v==GL_EYE_LINEAR)g.gen=E(*v);else fail(GL_INVALID_ENUM);
        return;
    }
    if(scalar||(p!=GL_OBJECT_PLANE&&p!=GL_EYE_PLANE)){fail(GL_INVALID_ENUM);return;}
    auto& f=p==GL_OBJECT_PLANE?g.obj:g.eye;
    if(result){for(int i=0;i<4;i++)result[i]=T(f[i]);}
    else{Four a={F(v[0]),F(v[1]),F(v[2]),F(v[3])};if(p==GL_OBJECT_PLANE)f=a;else if(!plane4(a,f))fail();}
}
static void APIENTRY dEdgeFlag(B b){c->compat.old.edge=b!=0;}
static void APIENTRY dEdgeFlagv(const B* b){dEdgeFlag(*b);}
static void APIENTRY dShadeModel(E e){if(e!=GL_FLAT&&e!=GL_SMOOTH){fail(GL_INVALID_ENUM);return;}c->compat.old.shade=e;}
static void APIENTRY dLineStipple(I n,GLushort pat){auto& o=c->compat.old;o.pattern=pat;o.repeat=std::clamp(n,1,256);}
static void APIENTRY raw140PolygonStipple(const GLubyte* p){memcpy(c->compat.old.stipple.data(),p,128);}
// Bound outputs are byte offsets, even when the pointer value is zero.
static bool packSpan141(uintptr_t off,uint64_t bytes,U alignment){
    auto b=buffer(GL_PIXEL_PACK_BUFFER);if(!b)return false;
    if(b->mapped||off%alignment||off>b->bytes||bytes>b->bytes-off){fail();return false;}
    return true;
}
static void APIENTRY dGetPolygonStipple(GLubyte* p){
    const auto& ps=c->pack116;
    uint64_t pitch=(((uint64_t(ps.row?ps.row:32)+7)/8+c->pack-1)&~uint64_t(c->pack-1));
    uint64_t skip=uint64_t(ps.rows)*pitch+ps.pixels/8;
    U shift=ps.pixels%8;
    uint64_t span=31*pitch+(shift?5:4);
    bool pbo=bound(GL_PIXEL_PACK_BUFFER)!=0;
    if(pbo){
        uintptr_t off=uintptr_t(p);
        if(!packSpan141(off,skip+span,1))return;
        auto flags=GL_MAP_WRITE_BIT|((shift||pitch>4)?GL_MAP_READ_BIT:GL_MAP_INVALIDATE_RANGE_BIT);
        p=static_cast<GLubyte*>(dMapBufferRange(GL_PIXEL_PACK_BUFFER,GLintptr(off+skip),GLsizeiptr(span),flags));
        if(!p)return;
    }else{
        if(!p||skip+span>SIZE_MAX-uintptr_t(p)){fail();return;}
        p+=size_t(skip);
    }
    const auto& bits=c->compat.old.stipple;
    if(!shift&&!ps.lsb&&pitch==4)memcpy(p,bits.data(),128);
    else if(!shift){
        for(U y=0;y<32;++y)for(U j=0;j<4;++j){
            U v=bits[4*y+j];
            if(ps.lsb){
                v=((v&0x55)<<1)|((v&0xaa)>>1);
                v=((v&0x33)<<2)|((v&0xcc)>>2);
                v=((v&0x0f)<<4)|(v>>4);
            }
            p[size_t(y*pitch)+j]=GLubyte(v);
        }
    }else for(U y=0;y<32;++y)for(U x=0;x<32;++x){
        U i=x+shift,mask=ps.lsb?1u<<(i%8):128u>>(i%8);
        auto& dst=p[size_t(y*pitch)+i/8];
        dst=(dst&~mask)|((bits[4*y+x/8]&(128>>(x%8)))?mask:0);
    }
    if(pbo)dUnmapBuffer(GL_PIXEL_PACK_BUFFER);
}
static Four illumination(Four eye){
    auto& a=c->compat.old;Mat4 m=a.mat[0];
    if(on4(GL_COLOR_MATERIAL)&&a.colorFace!=GL_BACK)paint4(m,a.material,c->fixed.color);
    Four out=m.emission,n=a.normal;plane4(a.normal,n);n[3]=0;
    if(on4(GL_NORMALIZE))n=unit4(n);
    for(int j=0;j<3;j++)out[j]+=m.ambient[j]*a.global[j];
    for(int i=0;i<8;i++)if(on4(GL_LIGHT0+i)){
        auto& l=a.lamp[i];Four d=l.pos;F intensity=1;
        if(d[3]){
            for(int k=0;k<3;k++)d[k]=d[k]/d[3]-eye[k];F distance=std::sqrt(dot3(d,d));
            intensity=1/std::max(.00001f,l.constant+l.linear*distance+l.quad*distance*distance);
        }
        d=unit4(d);
        if(l.spot<180){F factor=-dot3(d,unit4(l.dir));if(factor<std::cos(.0174532925f*l.spot))continue;intensity*=std::pow(std::max(0.f,factor),l.power);}
        F diffuse=std::max(0.f,dot3(n,d));Four half=d,v=a.local?unit4({-eye[0],-eye[1],-eye[2],0}):Four{0,0,1,0};
        for(int k=0;k<3;k++)half[k]+=v[k];F spec=diffuse>0?std::pow(std::max(0.f,dot3(n,unit4(half))),m.power):0;
        for(int j=0;j<3;j++)out[j]+=intensity*(l.ambient[j]*m.ambient[j]+diffuse*l.diffuse[j]*m.diffuse[j]+spec*l.specular[j]*m.specular[j]);
    }
    out[3]=m.diffuse[3];for(auto& t:out)t=std::clamp(t,0.f,1.f);return out;
}
static void append4(Four pos){
    auto& f=c->fixed;auto& a=c->compat.old;Four uv=f.uv[0],color=f.color;
    if(on4(GL_LIGHTING))color=illumination(eye4(pos));
    for(int i=0;i<4;i++)if(on4(GL_TEXTURE_GEN_S+i)){
        auto& g=a.coord[i];uv[i]=g.gen==GL_EYE_LINEAR?dot4(eye4(pos),g.eye):dot4(pos,g.obj);
    }
    f.list.push_back({pos,color,uv,f.aux,a.edge});
}
static LegacyVertex mix4(const LegacyVertex& x,const LegacyVertex& y,F a){
    LegacyVertex r=x;for(auto member:{&LegacyVertex::pos,&LegacyVertex::color,&LegacyVertex::uv,&LegacyVertex::aux})
        for(int i=0;i<4;i++)(r.*member)[i]+=a*((y.*member)[i]-(x.*member)[i]);return r;
}
static void finish4(){
    auto& f=c->fixed;auto& o=c->compat.old;int step=f.primitive==GL_TRIANGLES?3:f.primitive==GL_QUADS?4:f.primitive==GL_LINES?2:0;
    if(o.shade==GL_FLAT&&step)for(size_t k=0;k+step<=f.list.size();k+=step)for(int j=0;j<step-1;j++)f.list[k+j].color=f.list[k+step-1].color;
    if(c->poly==GL_LINE&&step>=3){
        vector<LegacyVertex> edges;
        for(size_t k=0;k+step<=f.list.size();k+=step)for(int i=0;i<step;i++)if(f.list[k+i].edge){
            edges.push_back(f.list[k+i]);edges.push_back(f.list[k+(i+1)%step]);
        }
        f.list.swap(edges);f.primitive=GL_LINES;step=2;
    }
    if(f.primitive==GL_LINES&&on4(GL_LINE_STIPPLE)){
        vector<LegacyVertex> segments;for(size_t k=0;k+1<f.list.size();k+=2){
            Four a,b;if(!projected(f.list[k].pos,a)||!projected(f.list[k+1].pos,b)){fail();f.list.clear();return;}
            F length=std::max(1.f,std::max(fabsf(a[0]-b[0]),fabsf(a[1]-b[1])));
            for(int j=0;j<length;j+=o.repeat)if(o.pattern&(1<<((j/o.repeat)&15))){
                if(segments.size()>=1048576){fail(GL_OUT_OF_MEMORY);f.list.clear();return;}
                segments.push_back(mix4(f.list[k],f.list[k+1],j/length));segments.push_back(mix4(f.list[k],f.list[k+1],std::min(1.f,(j+o.repeat)/length)));
            }
        }f.list.swap(segments);
    }
    for(int j=0;j<8;j++)if(on4(GL_CLIP_PLANE0+j)){
        Four eq=o.clips[j];auto dist=[&](const LegacyVertex& v){return dot4(eye4(v.pos),eq);};
        if(f.primitive==GL_POINTS){f.list.erase(std::remove_if(f.list.begin(),f.list.end(),[&](auto& x){return dist(x)<0;}),f.list.end());continue;}
        if(step<3){fail();f.list.clear();return;}
        vector<LegacyVertex> result;
        for(size_t k=0;k+step<=f.list.size();k+=step){
            vector<LegacyVertex> clipped;for(int i=0;i<step;i++){
                auto& a=f.list[k+(i+step-1)%step];auto& b=f.list[k+i];F da=dist(a),db=dist(b);
                if((da<0)!=(db<0))clipped.push_back(mix4(a,b,da/(da-db)));if(db>=0)clipped.push_back(b);
            }
            for(size_t i=1;i+1<clipped.size();i++)result.insert(result.end(),{clipped[0],clipped[i],clipped[i+1]});
        }f.list.swap(result);f.primitive=GL_TRIANGLES;step=3;
    }
}
static void APIENTRY dLightiv(E e,E p,const I* v){lights<I>(e,p,v,nullptr,false);}
static void APIENTRY dLightModeliv(E p,const I* v){model4(p,v,false);}
static void APIENTRY dMaterialiv(E f,E p,const I* v){materialSet(f,p,v,false);}
static void APIENTRY dTexGeniv(E e,E p,const I* v){texgen4<I>(e,p,v,nullptr,false);}
static void APIENTRY dLighti(E e,E p,I x){lights<I>(e,p,&x,nullptr,true);}
static void APIENTRY dLightModeli(E p,I x){model4(p,&x,true);}
static void APIENTRY dMateriali(E f,E p,I x){materialSet(f,p,&x,true);}
static void APIENTRY dTexGeni(E e,E p,I x){texgen4<I>(e,p,&x,nullptr,true);}
static void APIENTRY dGetLightiv(E e,E p,I* v){lights<I>(e,p,nullptr,v);}
static void APIENTRY dGetMaterialiv(E f,E p,I* v){materialGet(f,p,v);}
static void APIENTRY dGetTexGeniv(E e,E p,I* v){texgen4<I>(e,p,nullptr,v);}
static void APIENTRY dLightfv(E e,E p,const F* v){lights<F>(e,p,v,nullptr,false);}
static void APIENTRY dLightModelfv(E p,const F* v){model4(p,v,false);}
static void APIENTRY dMaterialfv(E f,E p,const F* v){materialSet(f,p,v,false);}
static void APIENTRY dTexGenfv(E e,E p,const F* v){texgen4<F>(e,p,v,nullptr,false);}
static void APIENTRY dLightf(E e,E p,F x){lights<F>(e,p,&x,nullptr,true);}
static void APIENTRY dLightModelf(E p,F x){model4(p,&x,true);}
static void APIENTRY dMaterialf(E f,E p,F x){materialSet(f,p,&x,true);}
static void APIENTRY dTexGenf(E e,E p,F x){texgen4<F>(e,p,&x,nullptr,true);}
static void APIENTRY dGetLightfv(E e,E p,F* v){lights<F>(e,p,nullptr,v);}
static void APIENTRY dGetMaterialfv(E f,E p,F* v){materialGet(f,p,v);}
static void APIENTRY dGetTexGenfv(E e,E p,F* v){texgen4<F>(e,p,nullptr,v);}
static void APIENTRY dTexGendv(E e,E p,const double* v){texgen4<double>(e,p,v,nullptr,false);}
static void APIENTRY dTexGend(E e,E p,double x){texgen4<double>(e,p,&x,nullptr,true);}
static void APIENTRY dGetTexGendv(E e,E p,double* v){texgen4<double>(e,p,nullptr,v);}
}
