#pragma once
#include "dx_typed76.hpp"
namespace gpu {
// GL 1D arrays are represented by single-row slices. The layer is a
// separate coordinate, never a normalized or filtered spatial dimension.
static bool shadow72(const string& s){return s.size()>6&&s.compare(s.size()-6,6,"Shadow")==0;}
static E extraTarget70(const string& s){
    if(shadow72(s)){
        if(s=="sampler1DShadow")return GL_TEXTURE_1D;
        if(s=="sampler2DShadow")return GL_TEXTURE_2D;
        if(s=="sampler1DArrayShadow")return GL_TEXTURE_1D_ARRAY;
        if(s=="sampler2DArrayShadow")return GL_TEXTURE_2D_ARRAY;
        if(s=="samplerCubeShadow")return GL_TEXTURE_CUBE_MAP;
        if(s=="sampler2DRectShadow")return GL_TEXTURE_RECTANGLE;
    }
    if(s=="isamplerCube"||s=="usamplerCube")return GL_TEXTURE_CUBE_MAP;
    if(s=="sampler2DRect"||s=="isampler2DRect"||s=="usampler2DRect")return GL_TEXTURE_RECTANGLE;
    if(s=="sampler1DArray"||s=="isampler1DArray"||s=="usampler1DArray")return GL_TEXTURE_1D_ARRAY;
    if(s=="sampler1D"||s=="isampler1D"||s=="usampler1D")return GL_TEXTURE_1D;
    if(s=="sampler3D"||s=="isampler3D"||s=="usampler3D")return GL_TEXTURE_3D;
    if(s=="sampler2DArray"||s=="isampler2DArray"||s=="usampler2DArray")return GL_TEXTURE_2D_ARRAY;
    return 0;
}
static string samplerCode70(const string& glsl,const string& n,int unit,bool fragment){
    E e=extraTarget70(glsl);
    bool line=e==GL_TEXTURE_1D,rows=e==GL_TEXTURE_1D_ARRAY,volume=e==GL_TEXTURE_3D;
    string ret=sampledType(glsl),tex="lab_tex_"+n;
    string size="lab_size_"+n,load="lab_load_"+n;
    string dim=line?"int":rows?"int2":"int3",coord=line?"float":rows?"float2":"float3";
    string shift=line||rows?"int":volume?"int3":"int2";
    string code=dim+" "+size+"(int l){";
    if(line)code+="uint w,m;"+tex+".GetDimensions(l,w,m);return int(w);}";
    else{
        code+="uint w,h,d,m;"+tex+".GetDimensions(l,w,h,d,m);";
        if(!volume)code+="d=(lab_mip["+std::to_string(unit/4)+"]["+std::to_string(unit%4)+"]>>18)&1023u;";
        code+=rows?"return int2(w,d);}":"return int3(w,h,d);}";
    }
    code+=ret+" "+load+"("+dim+" p,int l){";
    if(!rows&&!line)code+="p.y="+size+"(l).y-1-p.y;";
    string address=line?"int2(p,l)":rows?"int4(p.x,0,p.y,l)":"int4(p,l)";
    code+="return "+tex+".Load("+address+");}\n";
    string off=rows?"int2(o,0)":e==GL_TEXTURE_2D_ARRAY?"int3(o,0)":"o";
    code+=ret+" lab_fetch_offset_"+n+"("+dim+" p,int l,"+shift+" o){return "+load+"(p+"+off+",l);}\n";
    return code+typedLookup76(e,n,ret,unit,fragment);
}
}
