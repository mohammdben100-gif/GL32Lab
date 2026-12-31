#pragma once
namespace gpu {
static I dimensions4(E p){
    if(p>=GL_MAP2_COLOR_4&&p<=GL_MAP2_VERTEX_4)p-=GL_MAP2_COLOR_4-GL_MAP1_COLOR_4;
    static I n[]={4,1,3,1,2,3,4,3,4};return p>=GL_MAP1_COLOR_4&&p<=GL_MAP1_VERTEX_4?n[p-GL_MAP1_COLOR_4]:0;
}
template<class T>static void makeMap4(E type,double l,double r,I s,I n,double b,double t,I vs,I m,const T* v,bool two){
    I dim=dimensions4(type);if(!dim||two!=(type>=GL_MAP2_COLOR_4)){fail(GL_INVALID_ENUM);return;}
    if(!v||n<1||m<1||n>16||m>16||s<dim||(two&&vs<dim)||r==l||b==t){fail(GL_INVALID_VALUE);return;}
    Eval4 map{dim,n,m,l,r,b,t,{}};map.points.reserve(n*m*dim);
    for(int j=0;j<m;j++)for(int i=0;i<n;i++)for(int k=0;k<dim;k++)map.points.push_back(v[size_t(j)*vs+size_t(i)*s+k]);
    c->compat.maps[type]=std::move(map);
}
static void APIENTRY dMap1d(E p,double a,double b,I stride,I n,const double* v){makeMap4(p,a,b,stride,n,0,1,0,1,v,false);}
static void APIENTRY dMap1f(E p,F a,F b,I stride,I n,const F* v){makeMap4(p,a,b,stride,n,0,1,0,1,v,false);}
static void APIENTRY dMap2d(E p,double a,double b,I stride,I n,double l,double r,I vs,I m,const double* v){makeMap4(p,a,b,stride,n,l,r,vs,m,v,true);}
static void APIENTRY dMap2f(E p,F a,F b,I stride,I n,F l,F r,I vs,I m,const F* v){makeMap4(p,a,b,stride,n,l,r,vs,m,v,true);}
template<class T>static void values4(E t,E what,T* result){
    if(!dimensions4(t)){fail(GL_INVALID_ENUM);return;}
    auto it=c->compat.maps.find(t);if(it==c->compat.maps.end()){fail();return;}auto& m=it->second;
    bool two=t>=GL_MAP2_COLOR_4;
    if(what==GL_DOMAIN){result[0]=T(m.l);result[1]=T(m.r);if(two){result[2]=T(m.b);result[3]=T(m.t);}}
    else if(what==GL_ORDER){result[0]=T(m.nu);if(two)result[1]=T(m.nv);}
    else if(what==GL_COEFF){for(auto& q:m.points)*result++=T(q);}else fail(GL_INVALID_ENUM);
}
static void APIENTRY dGetMapdv(E t,E what,double* v){values4(t,what,v);}
static void APIENTRY dGetMapfv(E t,E what,F* v){values4(t,what,v);}
static void APIENTRY dGetMapiv(E t,E what,I* v){values4(t,what,v);}
static void APIENTRY dMapGrid1d(I n,double a,double b){if(n<1){fail(GL_INVALID_VALUE);return;}c->compat.grid[0]={n,a,b};}
static void APIENTRY dMapGrid1f(I n,F a,F b){dMapGrid1d(n,a,b);}
static void APIENTRY dMapGrid2d(I n,double a,double b,I m,double l,double r){
    if(n<1||m<1){fail(GL_INVALID_VALUE);return;}c->compat.grid[1]={n,a,b};c->compat.grid[2]={m,l,r};
}
static void APIENTRY dMapGrid2f(I n,F a,F b,I m,F l,F r){dMapGrid2d(n,a,b,m,l,r);}
static void weights4(double u,int n,double* a){
    a[0]=1;for(int j=1;j<n;j++){a[j]=0;for(int k=j;k>0;k--)a[k]=(1-u)*a[k]+u*a[k-1];a[0]*=1-u;}
}
static void evaluate4(double u,double v,bool two){
    if(!c->fixed.inside){fail();return;}
    auto& f=c->fixed;auto color=f.color,uv=f.uv[0],normal=c->compat.old.normal;F index=c->compat.old.index;
    for(auto& [name,m]:c->compat.maps){
        if(!on4(name)||two!=(name>=GL_MAP2_COLOR_4))continue;
        if((name==GL_MAP1_VERTEX_3||name==GL_MAP2_VERTEX_3)&&on4(name+1))continue;
        double a[16],b[16];weights4((u-m.l)/(m.r-m.l),m.nu,a);weights4((v-m.b)/(m.t-m.b),m.nv,b);
        Four value{};for(int j=0;j<m.nv;j++)for(int i=0;i<m.nu;i++)
            for(int k=0;k<m.dim;k++)value[k]+=F(a[i]*b[j]*m.points[(j*m.nu+i)*m.dim+k]);
        if(m.dim<4)value[3]=1;
        switch(name-(two?GL_MAP2_COLOR_4:GL_MAP1_COLOR_4)){
        case 0:f.color=value;break;case 1:c->compat.old.index=value[0];break;
        case 2:value[3]=0;c->compat.old.normal=value;break;
        case 7:case 8:vertex(value[0],value[1],value[2],value[3]);break;default:f.uv[0]=value;}
    }
    f.color=color;f.uv[0]=uv;c->compat.old.normal=normal;c->compat.old.index=index;
}
static void APIENTRY dEvalCoord1d(double u){evaluate4(u,0,false);}
static void APIENTRY dEvalCoord1f(F u){evaluate4(u,0,false);}
static void APIENTRY dEvalCoord1dv(const double* p){dEvalCoord1d(*p);}
static void APIENTRY dEvalCoord1fv(const F* p){dEvalCoord1f(*p);}
static void APIENTRY dEvalCoord2d(double u,double v){evaluate4(u,v,true);}
static void APIENTRY dEvalCoord2f(F u,F v){evaluate4(u,v,true);}
static void APIENTRY dEvalCoord2dv(const double* p){dEvalCoord2d(p[0],p[1]);}
static void APIENTRY dEvalCoord2fv(const F* p){dEvalCoord2f(p[0],p[1]);}
static void APIENTRY dEvalPoint1(I n){dEvalCoord1d(c->compat.grid[0].val(n));}
static void APIENTRY dEvalPoint2(I n,I m){dEvalCoord2d(c->compat.grid[1].val(n),c->compat.grid[2].val(m));}
static void APIENTRY dEvalMesh1(E mode,I a,I b){
    if(mode!=GL_POINT&&mode!=GL_LINE){fail(GL_INVALID_ENUM);return;}
    if(int64_t(b)-a>1048575){fail(GL_INVALID_VALUE);return;}if(!outside()||a>b)return;
    dBegin(mode==GL_POINT?GL_POINTS:GL_LINE_STRIP);if(!c->fixed.inside)return;
    for(int64_t i=a;i<=b;i++)dEvalPoint1(i);dEnd();
}
static void APIENTRY dEvalMesh2(E mode,I a,I b,I l,I r){
    if(mode!=GL_POINT&&mode!=GL_LINE&&mode!=GL_FILL){fail(GL_INVALID_ENUM);return;}
    if(!outside()||a>b||l>r)return;
    if(int64_t(b)-a>100000||int64_t(r)-l>100000||(int64_t(b)-a+1)*(int64_t(r)-l+1)>250000){fail(GL_INVALID_VALUE);return;}
    dBegin(mode==GL_LINE?GL_LINES:mode==GL_POINT?GL_POINTS:GL_QUADS);if(!c->fixed.inside)return;
    for(int64_t j=l;j<=r;j++)for(int64_t i=a;i<=b;i++){
        if(mode==GL_POINT)dEvalPoint2(i,j);
        else if(mode==GL_FILL&&i<b&&j<r){dEvalPoint2(i,j);dEvalPoint2(i+1,j);dEvalPoint2(i+1,j+1);dEvalPoint2(i,j+1);}
        else if(mode==GL_LINE){if(i<b){dEvalPoint2(i,j);dEvalPoint2(i+1,j);}if(j<r){dEvalPoint2(i,j);dEvalPoint2(i,j+1);}}
    }dEnd();
}
}
