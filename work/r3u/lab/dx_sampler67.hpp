#pragma once
namespace gpu {
// Shader Model 4 integer resources are read with typed Load. Only texture
// coordinates use floats. Integer RGBA images have one level and nearest
// filtering, with S and T address modes supplied by sampleTextures().
static string integerSampling67(const string& n,const string& type,int unit){
    string wrap="lab_iwrap_"+n,point="lab_ipoint_"+n;
    string code="int "+wrap+"(float x,int w,uint mode){"
        "if(mode==0u)x=frac(x);else if(mode==2u)x=1.0-abs(2.0*frac(x*0.5)-1.0);"
        "return min(w-1,int(saturate(x)*float(w)));}\n";
    code+=type+" "+point+"(float2 uv){int2 dim=lab_size_"+n+"(0);uint cfg=lab_mip["+
        std::to_string(unit/4)+"]["+std::to_string(unit%4)+"];"
        "int2 p=int2("+wrap+"(uv.x,dim.x,cfg&3u),"+wrap+"(uv.y,dim.y,(cfg>>2)&3u));"
        "return lab_load_"+n+"(p,0);}\n";
    code+=type+" lab_sample_"+n+"(float2 p){return "+point+"(p);}\n";
    code+=type+" lab_sample_"+n+"(float2 p,float bias){return "+point+"(p);}\n";
    code+=type+" lab_lod_"+n+"(float2 p,float lod){return "+point+"(p);}\n";
    code+=type+" lab_grad_"+n+"(float2 p,float2 dx,float2 dy){return "+point+"(p);}\n";
    string delta="p+float2(o)/float2(lab_size_"+n+"(0))";
    for(string rest:{"",",float b"})code+=type+" lab_offset_"+n+"(float2 p,int2 o"+rest+"){return "+point+"("+delta+");}\n";
    code+=type+" lab_grad_offset_"+n+"(float2 p,float2 dx,float2 dy,int2 o){return "+point+"("+delta+");}\n";
    code+=type+" lab_lod_offset_"+n+"(float2 p,float l,int2 o){return "+point+"("+delta+");}\n";
    return code;
}
}
