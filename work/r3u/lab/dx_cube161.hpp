#pragma once
// The native cube sampler can select a different mip even at explicit
// level zero on Gen4. Load from the same resource through a 2D array view.
// Project the gradient along the chosen face, without taking derivatives
// of a discontinuous face index.
static string cubeSampler161(const string& name,int slot,bool fragment){
    string n="lab_face161_"+name,tex="lab_tex_"+name;
    string size="lab_size_"+name,pick="lab_side161_"+name,axis="lab_axis161_"+name;
    string cfg="lab_mip["+std::to_string(slot/4)+"]["+std::to_string(slot%4)+"]";
    string s="int2 "+size+"(int l){uint w,h,d,m;"+tex+".GetDimensions(0,w,h,d,m);"
        "uint cfg="+cfg+";return max(int2(1,1),int2(w-((cfg>>28)&3u),h-((cfg>>30)&3u))>>l);}\n";
    s+="int3 lab_size_"+n+"(int l){return int3("+size+"(l),6);}\n";
    s+="float4 lab_load_"+n+"(int3 p,int l){return "+tex+".Load(int4(p,l));}\n";
    s+=filterFloat76(GL_TEXTURE_2D_ARRAY,n,slot,name);
    s+="float3 "+axis+"(float3 v,int f){"
       "if(f==0)return float3(-v.z,-v.y,v.x);if(f==1)return float3(v.z,-v.y,-v.x);"
       "if(f==2)return float3(v.x,v.z,v.y);if(f==3)return float3(v.x,-v.z,-v.y);"
       "if(f==4)return float3(v.x,-v.y,v.z);return float3(-v.x,-v.y,-v.z);}\n";
    s+="float4 "+pick+"(float3 v,float3 dx,float3 dy,float l,bool grad){"
       "float3 a=abs(v);int f=a.z>=max(a.x,a.y)?(v.z>=0?4:5):(a.y>=a.x?(v.y>=0?2:3):(v.x>=0?0:1));"
       "float3 u="+axis+"(v,f);float div=1.0/max(u.z,1e-30);float2 st=u.xy*div;"
       "if(grad){float3 x="+axis+"(dx,f),y="+axis+"(dy,f);float2 scale=0.5*div*float2("+size+"(0));"
       "float2 q=(x.xy-st*x.z)*scale,r=(y.xy-st*y.z)*scale;"
       "l+=0.5*log2(max(1e-30,max(dot(q,q),dot(r,r))));}"
       "return lab_mip76_"+n+"(float3(0.5*(st+1.0),f),l,int2(0,0));}\n";
    s+="float4 lab_lod_"+name+"(float3 v,float l){return "+pick+"(v,(float3)0,(float3)0,l,false);}\n";
    s+="float4 lab_grad_"+name+"(float3 v,float3 x,float3 y){return "+pick+"(v,x,y,0.0,true);}\n";
    if(fragment){
        s+="float4 lab_sample_"+name+"(float3 v,float b){return "+pick+"(v,lab_dx(v),lab_dy(v),b,true);}\n";
        s+="float4 lab_sample_"+name+"(float3 v){return lab_sample_"+name+"(v,0.0);}\n";
    }else s+="float4 lab_sample_"+name+"(float3 v){return lab_lod_"+name+"(v,0.0);}\n";
    return s;
}
