#pragma once
namespace gpu {
static string cubeCode71(const string& n,const string& ret){
    string tex="lab_tex_"+n,pick="lab_cube_"+n;
    string s="int2 lab_size_"+n+"(int level){uint w,h,d,m;"+tex+".GetDimensions(level,w,h,d,m);return int2(w,h);}\n";
    // Integer filtering is nearest-only. Select the face and its GL s,t
    // coordinates explicitly, since the FL10 cube sampler filters floats.
    s+=ret+" "+pick+"(float3 v){float3 a=abs(v);int side;float2 st;float scale;"
      "if(a.z>=max(a.x,a.y)){side=v.z>=0?4:5;st=float2(v.z>=0?v.x:-v.x,-v.y);scale=a.z;}"
      "else if(a.y>=a.x){side=v.y>=0?2:3;st=float2(v.x,v.y>=0?v.z:-v.z);scale=a.y;}"
      "else{side=v.x>=0?0:1;st=float2(v.x>=0?-v.z:v.z,-v.y);scale=a.x;}"
      "int2 size=lab_size_"+n+"(0);int2 xy=min(size-1,int2(saturate(st/scale*0.5+0.5)*size));"
      "return "+tex+".Load(int4(xy,side,0));}\n";
    for(string args:{""," ,float bias"})s+=ret+" lab_sample_"+n+"(float3 p"+args+"){return "+pick+"(p);}\n";
    s+=ret+" lab_lod_"+n+"(float3 p,float lod){return "+pick+"(p);}\n";
    s+=ret+" lab_grad_"+n+"(float3 p,float3 dx,float3 dy){return "+pick+"(p);}\n";
    return s;
}
static string rectCode71(const string& n,const string& ret,bool fragment){
    string tex="lab_tex_"+n,dim="lab_size_"+n+"()",sm="lab_sample_"+n;
    string s="int2 "+dim+"{uint w,h;"+tex+".GetDimensions(w,h);return int2(w,h);}\n";
    s+=ret+" lab_load_"+n+"(int2 p){return "+tex+".Load(int3(p.x,"+dim+".y-1-p.y,0));}\n";
    s+=ret+" lab_fetch_offset_"+n+"(int2 p,int2 o){return lab_load_"+n+"(p+o);}\n";
    s+=ret+" "+sm+"(float2 p){";
    if(ret=="float4"){
        s+="float2 uv=p/float2("+dim+");uv.y=1.0-uv.y;return "+tex+(fragment?".Sample(lab_s_"+n+",uv);":".SampleLevel(lab_s_"+n+",uv,0.0);");
    }else s+="return lab_load_"+n+"(clamp(int2(floor(p)),int2(0,0),"+dim+"-1));";
    s+="}\n";
    s+=ret+" lab_grad_"+n+"(float2 p,float2 dx,float2 dy){";
    if(ret=="float4")s+="float2 size=float2("+dim+");float2 scale=float2(1.0,-1.0)/size;return "+tex+".SampleGrad(lab_s_"+n+",p*scale+float2(0,1),dx*scale,dy*scale);";
    else s+="return "+sm+"(p);";
    s+="}\n";
    s+=ret+" lab_offset_"+n+"(float2 p,int2 o){return "+sm+"(p+float2(o));}\n";
    s+=ret+" lab_grad_offset_"+n+"(float2 p,float2 dx,float2 dy,int2 o){return lab_grad_"+n+"(p+float2(o),dx,dy);}\n";
    s+=projections74(GL_TEXTURE_RECTANGLE,n,ret,fragment);
    return s;
}
}
