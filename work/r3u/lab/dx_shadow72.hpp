#pragma once
namespace gpu {
// SampleCmpLevelZero on array resources is not expressible in ps_4_0
// (X4532). Keep the comparison and filtering entirely in the shader.
static string shadowArray72(const string& n,int index,bool rows,bool fragment){
    string tap="lab_tap_"+n,wrap="lab_wrap_"+n,fetch="lab_filter_"+n,fn="lab_sample_"+n;
    string addr="lab_mip["+std::to_string(index/4)+"]["+std::to_string(index%4)+"]";
    string s="int "+wrap+"(int x,int w,uint op){if(op==1u)return clamp(x,0,w-1);"
        "int span=op==2u?2*w:w;int m=x%span;if(m<0)m+=span;return m<w?m:span-1-m;}\n";
    s+="float "+tap+"(int2 q,int2 wh,int layer,float r,uint cfg){"
       "int x="+wrap+"(q.x,wh.x,cfg&3u);int y="+wrap+"(q.y,wh.y,(cfg>>2)&3u);"
       "bool outside=((cfg&3u)==3u&&uint(q.x)>=uint(wh.x))||((cfg&12u)==12u&&uint(q.y)>=uint(wh.y));"
       "float z=outside?asfloat(lab_state173_"+n+".edge.x):lab_tex_"+n+".Load(int4(x,wh.y-y-1,layer,0));uint op=(cfg>>6)&7u;"
       "bool ok=op==7u||(op==1u&&r<z)||(op==2u&&r==z)||(op==3u&&r<=z)||"
       "(op==4u&&r>z)||(op==5u&&r!=z)||(op==6u&&r>=z);return ok?1.0:0.0;}\n";
    string pv=rows?"float3":"float4",g=rows?"float":"float2";
    s+="float "+fetch+"("+pv+" p,float footprint){uint w,h,k,m;lab_tex_"+n+".GetDimensions(0,w,h,k,m);"
       "int2 wh=int2(w,h);uint cfg="+addr+";int layer=clamp(int(floor("+(rows?"p.y":"p.z")+"+0.5)),0,int(k)-1);"
       "float r="+(rows?"p.z":"p.w")+";float2 uv="+(rows?"float2(p.x,0.5)":"p.xy")+"*float2(wh);"
       "if((cfg&(footprint>1.0?1024u:512u))==0u)return "+tap+"(int2(floor(uv)),wh,layer,r,cfg);"
       "uv-=0.5;int2 i=int2(floor(uv));float2 f=frac(uv);float v=lerp("+tap+"(i,wh,layer,r,cfg),"+tap+"(i+int2(1,0),wh,layer,r,cfg),f.x);";
    if(rows)s+="return v;}\n";
    else s+="return lerp(v,lerp("+tap+"(i+int2(0,1),wh,layer,r,cfg),"+tap+"(i+int2(1,1),wh,layer,r,cfg),f.x),f.y);}\n";
    string dim="lab_size_"+n+"(0)."+(rows?"x":"xy"),coord=rows?"p.x":"p.xy";
    s+="float lab_grad_"+n+"("+pv+" p,"+g+" dx,"+g+" dy){dx*="+dim+";dy*="+dim+";return "+fetch+"(p,max(dot(dx,dx),dot(dy,dy)));}\n";
    s+="float "+fn+"("+pv+" p){return "+(fragment?"lab_grad_"+n+"(p,ddx("+coord+"),ddy("+coord+"))":fetch+"(p,0.0)")+";}\n";
    if(rows)s+="float lab_lod_"+n+"(float3 p,float l){return "+fetch+"(p,l>0.0?2.0:0.0);}\n";
    return s;
}
// Single-level depth maps. Use the hardware comparison sampler so that
// filtering acts on comparison results, not on interpolated depth.
static string shadowCode72(E shape,const string& n,int index,bool fragment){
    bool a=shape==GL_TEXTURE_1D,b=shape==GL_TEXTURE_1D_ARRAY,d=shape==GL_TEXTURE_2D_ARRAY;
    bool cube=shape==GL_TEXTURE_CUBE_MAP,r=shape==GL_TEXTURE_RECTANGLE;
    string tex="lab_tex_"+n,smp="lab_s_"+n,sz="lab_size_"+n,fn="lab_sample_"+n;
    string obj=a?"Texture1D":b||d?"Texture2DArray":cube?"TextureCube":"Texture2D";
    string p=cube||d?"float4":"float3",g=a||b?"float":cube?"float3":"float2",off=a||b?"int":"int2";
    string s=obj+"<float> "+tex+":register(t"+std::to_string(index+1)+");SamplerComparisonState "+smp+":register(s"+std::to_string(index)+");\n";
    s+=string(a?"int":d?"int3":"int2")+" "+sz+"("+(r?"":"int l")+"){uint w,h,k,m;"+tex+".GetDimensions("+
       (r?"w,h":a?"l,w,m":b||d?"l,w,h,k,m":"l,w,h,m")+");return "+
       (a?"int(w)":b?"int2(w,k)":d?"int3(w,h,k)":"int2(w,h)")+";}\n";
    string uv=a?"p.x":b?"float3(p.x,0.5,p.y)":cube?"p.xyz":d?"float3(p.x,1.0-p.y,p.z)":r?
           "float2(p.x,0.0-p.y)/float2("+sz+"())+float2(0,1)":"float2(p.x,1.0-p.y)";
    if(b||d)s+=shadowArray72(n,index,b,fragment);
    else s+="float "+fn+"("+p+" p){return "+tex+".SampleCmpLevelZero("+smp+","+uv+","+(d||cube?"p.w":"p.z")+");}\n";
    bool lod=!cube&&!d&&!r;
    if(fragment&&lod)s+="float "+fn+"("+p+" p,float bias){return "+fn+"(p);}\n";
    if(lod&&!b)s+="float lab_lod_"+n+"("+p+" p,float l){return "+fn+"(p);}\n";
    if(!b&&!d)s+="float lab_grad_"+n+"("+p+" p,"+g+" dx,"+g+" dy){return "+fn+"(p);}\n";
    if(!cube){
        string shift=a?"p.x+=float(o)/float("+sz+"(0));":b?"p.x+=float(o)/float("+sz+"(0).x);":
                        r?"p.xy+=float2(o);":"p.xy+=float2(o)/float2("+sz+"(0).xy);";
        s+="float lab_offset_"+n+"("+p+" p,"+off+" o){"+shift+"return "+fn+"(p);}\n";
        s+="float lab_grad_offset_"+n+"("+p+" p,"+g+" dx,"+g+" dy,"+off+" o){"+shift+"return lab_grad_"+n+"(p,dx,dy);}\n";
        if(lod)s+="float lab_lod_offset_"+n+"("+p+" p,float l,"+off+" o){"+shift+"return lab_lod_"+n+"(p,l);}\n";
        if(!b&&!d){
            string proj="lab_proj_"+n;
            s+="float "+proj+"(float4 p){return "+fn+"(p.xyz/p.w);}\n";
            s+="float lab_projgrad_"+n+"(float4 p,"+g+" dx,"+g+" dy){return "+proj+"(p);}\n";
            if(lod)s+="float lab_projlod_"+n+"(float4 p,float l){return "+proj+"(p);}\n";
            s+="float lab_proj_offset_"+n+"(float4 p,"+off+" o){return lab_offset_"+n+"(p.xyz/p.w,o);}\n";
            s+="float lab_projgrad_offset_"+n+"(float4 p,"+g+" dx,"+g+" dy,"+off+" o){return lab_offset_"+n+"(p.xyz/p.w,o);}\n";
            if(lod)s+="float lab_projlod_offset_"+n+"(float4 p,float l,"+off+" o){return lab_offset_"+n+"(p.xyz/p.w,o);}\n";
        }
    }
    return s;
}
}
