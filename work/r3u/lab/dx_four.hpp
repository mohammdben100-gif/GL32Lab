#pragma once
namespace gpu {
static bool on4(E name){return c->compat.old.enabled.count(name)!=0;}
static bool oldEnable(E e){
    return (e>=GL_MAP1_COLOR_4&&e<=GL_MAP1_VERTEX_4)||(e>=GL_MAP2_COLOR_4&&e<=GL_MAP2_VERTEX_4)||
        (e>=GL_CLIP_PLANE0&&e<=GL_CLIP_PLANE0+7)||(e>=GL_LIGHT0&&e<=GL_LIGHT7)||(e>=GL_TEXTURE_GEN_S&&e<=GL_TEXTURE_GEN_Q)||
        e==GL_LINE_STIPPLE||e==GL_POLYGON_STIPPLE||e==GL_LIGHTING||e==GL_COLOR_MATERIAL||e==GL_NORMALIZE;
}
static int clientSlot(E n){
    switch(n){case GL_VERTEX_ARRAY:return 0;case GL_NORMAL_ARRAY:return 1;case GL_COLOR_ARRAY:return 2;case GL_INDEX_ARRAY:return 3;
    case GL_EDGE_FLAG_ARRAY:return 4;case GL_FOG_COORD_ARRAY:return 5;case GL_SECONDARY_COLOR_ARRAY:return 6;
    case GL_TEXTURE_COORD_ARRAY:return 7+c->compat.client.unit;default:return -1;}
}
static F dot4(const Four& a,const Four& b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]+a[3]*b[3];}
static F dot3(const Four& a,const Four& b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
static Four unit4(Four v){F t=std::sqrt(dot3(v,v));if(t)for(int i=0;i<3;i++)v[i]/=t;return v;}
static Four vec4mul(const Matrix& m,const Four& a){
    Four r{};for(int i=0;i<4;i++)for(int j=0;j<4;j++)r[i]+=m[j*4+i]*a[j];return r;
}
static Four eye4(const Four& p){return vec4mul(c->fixed.stack[0].back(),p);}
static bool projected(const Four& obj,Four& out){
    Four eye=eye4(obj);for(int i=0;i<8;i++)if(on4(GL_CLIP_PLANE0+i)&&dot4(eye,c->compat.old.clips[i])<0)return false;
    Four p=vec4mul(c->fixed.stack[1].back(),eye);
    if(p[3]<=0||fabs(p[0])>p[3]||fabs(p[1])>p[3]||(!c->clampZ105&&fabs(p[2])>p[3]))return false;
    out={c->x+c->w*(1+p[0]/p[3])*.5f,c->y+c->h*(1+p[1]/p[3])*.5f,c->nearZ+(c->farZ-c->nearZ)*(1+p[2]/p[3])*.5f,p[3]};return true;
}
static void raster4(bool win,F x,F y,F z=0,F w=1){
    auto& a=c->compat.old;if(c->fixed.inside){fail();return;}
    if(win){a.valid=true;a.raster={x,y,c->nearZ+std::clamp(z,0.f,1.f)*(c->farZ-c->nearZ),1};}
    else a.valid=projected({x,y,z,w},a.raster);
    if(a.valid)a.rasterColor=c->fixed.color;
}
template<class Fn>static bool record4(Fn fn){
    auto& d=c->compat;if(!d.writing||d.nesting)return false;
    if(d.pending.size()>=1048576){fail(GL_OUT_OF_MEMORY);return true;}
    d.pending.emplace_back(fn);return !d.execute;
}
static void color4(Four v){if(!record4([v](){color4(v);}))c->fixed.color=v;}
static void normal4(Four v){if(!record4([v](){normal4(v);}))c->compat.old.normal=v;}
static void append4(Four);
static void capture4();
static void finish4();
static void clearAccum4();
static void dPixelTransfer4(BYTE* v);
template<class T>static bool oldRead(E p,T* v){
    auto& d=c->compat;auto& a=d.old;
    auto vec=[&](const Four& f,int n=4){for(int i=0;i<n;i++)v[i]=T(f[i]);};
    if(oldEnable(p)){*v=on4(p);return true;}
    if(clientSlot(p)>=0){*v=d.client.a[clientSlot(p)].enabled;return true;}
    switch(p){
    case GL_CURRENT_NORMAL:vec(a.normal,3);break;
    case GL_CURRENT_RASTER_POSITION:vec(a.raster);break;
    case GL_CURRENT_RASTER_POSITION_VALID:*v=a.valid;break;
    case GL_CURRENT_RASTER_COLOR:vec(a.rasterColor);break;
    case GL_CURRENT_INDEX:*v=a.index;break;
    case GL_INDEX_WRITEMASK:*v=a.indexMask;break;
    case GL_INDEX_CLEAR_VALUE:*v=a.clearIndex;break;
    case GL_EDGE_FLAG:*v=a.edge;break;
    case GL_SHADE_MODEL:*v=a.shade;break;
    case GL_LINE_STIPPLE_PATTERN:*v=a.pattern;break;
    case GL_LINE_STIPPLE_REPEAT:*v=a.repeat;break;
    case GL_RENDER_MODE:*v=d.capture.mode;break;
    case GL_NAME_STACK_DEPTH:*v=d.capture.names.size();break;
    case GL_LIST_INDEX:*v=d.writing;break;
    case GL_LIST_BASE:*v=d.base;break;
    case GL_ATTRIB_STACK_DEPTH:*v=d.stack.size();break;
    case GL_CLIENT_ATTRIB_STACK_DEPTH:*v=d.clientStack.size();break;
    case GL_CLIENT_ACTIVE_TEXTURE:*v=d.client.unit+GL_TEXTURE0;break;
    case GL_COLOR_MATERIAL_FACE:*v=a.colorFace;break;
    case GL_COLOR_MATERIAL_PARAMETER:*v=a.material;break;
    case GL_LIGHT_MODEL_LOCAL_VIEWER:*v=a.local;break;
    case GL_LIGHT_MODEL_TWO_SIDE:*v=a.two;break;
    case GL_LIGHT_MODEL_AMBIENT:vec(a.global);break;
    case GL_MAX_LIGHTS:*v=8;break;case GL_MAX_CLIP_PLANES:*v=8;break;
    case GL_MAX_EVAL_ORDER:*v=16;break;
    case GL_ACCUM_CLEAR_VALUE:vec(a.clearAccum);break;
    case GL_ACCUM_RED_BITS:case GL_ACCUM_GREEN_BITS:case GL_ACCUM_BLUE_BITS:case GL_ACCUM_ALPHA_BITS:*v=32;break;
    case GL_MAP_COLOR:*v=a.mapColor;break;
    case GL_ZOOM_X:*v=a.zx;break;case GL_ZOOM_Y:*v=a.zy;break;
    case GL_RED_SCALE:case GL_GREEN_SCALE:case GL_BLUE_SCALE:case GL_ALPHA_SCALE:*v=a.scale[p==GL_RED_SCALE?0:1+(p-GL_GREEN_SCALE)/2];break;
    case GL_RED_BIAS:case GL_GREEN_BIAS:case GL_BLUE_BIAS:case GL_ALPHA_BIAS:*v=a.bias[p==GL_RED_BIAS?0:1+(p-GL_GREEN_BIAS)/2];break;
    default:return false;
    }return true;
}
}
