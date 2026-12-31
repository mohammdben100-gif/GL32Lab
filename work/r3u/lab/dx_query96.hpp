#pragma once
// Query width is returned with the data. A rejected query has no output,
// regardless of whether the context already had a pending error.
static bool clampQuery96(){
    if(c->clampFragment!=GL_FIXED_ONLY)return c->clampFragment==GL_TRUE;
    auto& f=c->fb[c->draw];
    for(int i=0;i<8;i++)if(auto b=f.output(i);b&&b->view){
        auto it=c->textures.find(b->tex);
        if(b->tex&&it!=c->textures.end()&&it->second.fmt!=DXGI_FORMAT_R8G8B8A8_UNORM)return false;
    }
    return true;
}
static unsigned readState96(E p,GLdouble* v){
    auto four=[&](const auto& data){for(int j=0;j<4;j++)v[j]=data[j];return 4u;};
    if(c->testProfile!=1)switch(p){
    case GL_CURRENT_TEXTURE_COORDS:return four(c->fixed.uv[c->unit]);
    case GL_CURRENT_SECONDARY_COLOR:for(int i=0;i<3;i++)v[i]=c->fixed.aux[i];return 3;
    case GL_CURRENT_FOG_COORD:*v=c->fixed.aux[3];return 1;
    case GL_FOG_COLOR:return four(c->fixed.fogColor);
    case GL_FOG_DENSITY:*v=c->fixed.density;return 1;
    case GL_FOG_START:*v=c->fixed.fogStart;return 1;
    case GL_FOG_END:*v=c->fixed.fogEnd;return 1;
    case GL_CURRENT_COLOR:return four(c->fixed.color);
    case GL_MODELVIEW_MATRIX:case GL_PROJECTION_MATRIX:case GL_TEXTURE_MATRIX:{
        auto& data=c->fixed.stack[p-GL_MODELVIEW_MATRIX].back();
        for(int j=0;j<16;j++)v[j]=data[j];
        return 16;}
    default:break;
    }
    switch(p){
    case GL_POINT_SIZE:*v=c->pointSize;return 1;
    case GL_LINE_WIDTH:*v=c->lineWidth;return 1;
    case GL_POINT_FADE_THRESHOLD_SIZE:*v=c->fade;return 1;
    case GL_SAMPLE_COVERAGE_VALUE:*v=c->coverageValue;return 1;
    case GL_DEPTH_RANGE:v[0]=c->nearZ;v[1]=c->farZ;return 2;
    case GL_DEPTH_CLEAR_VALUE:*v=c->clearDepth;return 1;
    case GL_COLOR_CLEAR_VALUE:case GL_BLEND_COLOR:
        four(p==GL_COLOR_CLEAR_VALUE?c->color:c->blendColor);
        if(clampQuery96())for(int i=0;i<4;i++)v[i]=std::clamp(v[i],0.,1.);
        return 4;
    case GL_POLYGON_OFFSET_FACTOR:*v=c->slope;return 1;
    case GL_POLYGON_OFFSET_UNITS:*v=c->bias;return 1;
    default:return rawState96(p,v);
    }
}
static bool scaledQuery96(E p){
    switch(p){
    case GL_CURRENT_COLOR:case GL_CURRENT_SECONDARY_COLOR:case GL_CURRENT_RASTER_COLOR:
    case GL_FOG_COLOR:case GL_LIGHT_MODEL_AMBIENT:case GL_ACCUM_CLEAR_VALUE:
    case GL_COLOR_CLEAR_VALUE:case GL_BLEND_COLOR:case GL_DEPTH_RANGE:case GL_DEPTH_CLEAR_VALUE:return true;
    default:return false;
    }
}
template<class T>static T queryInt96(double x,bool scale){
    if(std::isnan(x))return 0;
    // GL 3.2 section 6.1.2 specifies the INT entry even for GetInteger64v.
    if(scale){
        x=std::clamp(x,-1.,1.);
        return T(std::floor((4294967295.*x-1.)*.5+.5));
    }
    if(x>=double((std::numeric_limits<T>::max)()))return (std::numeric_limits<T>::max)();
    if(x<=double((std::numeric_limits<T>::min)()))return (std::numeric_limits<T>::min)();
    return T(std::round(x));
}
template<class T>static void stateQuery(E p,T* out){
    if constexpr(std::is_same_v<T,GLdouble>)readState96(p,out);
    else{
        GLdouble v[16];
        auto n=readState96(p,v); 
        if(traceOn65&&n){float f=float(v[0]);int word=0;memcpy(&word,&f,sizeof word);trace65("gl-value","state",int(p),int(n),word);}
        for(unsigned i=0;i<n;i++){
            if constexpr(std::is_same_v<T,B>)out[i]=v[i]!=0.;
            else if constexpr(std::is_integral_v<T>)out[i]=queryInt96<T>(v[i],scaledQuery96(p));
            else out[i]=T(v[i]);
        }
    }
}
static void APIENTRY dGetFloatv(E p,F* v){stateQuery(p,v);}
static void APIENTRY dGetDoublev(E p,GLdouble* v){stateQuery(p,v);}
static void APIENTRY dGetBooleanv(E p,B* v){stateQuery(p,v);}
static void APIENTRY dGetInteger64v(E p,GLint64* v){stateQuery(p,v);}
