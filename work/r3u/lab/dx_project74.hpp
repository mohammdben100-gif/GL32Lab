#pragma once
#include "dx_float76.hpp"
namespace gpu {
// Project the spatial components by the final component. Derivatives in
// textureProjGrad are already in projected space and must not be divided.
static string projections74(E shape,const string& name,const string& ret,bool fragment){
    bool line=shape==GL_TEXTURE_1D,vol=shape==GL_TEXTURE_3D,rect=shape==GL_TEXTURE_RECTANGLE;
    string g=line?"float":vol?"float3":"float2",o=line?"int":vol?"int3":"int2";
    string s;
    for(int count=line?2:vol?4:3;count<=4;count+=(line?2:1)){
        string p=string("p.")+(line?"x":vol?"xyz":"xy")+"/p."+(count==2?"y":count==3?"z":"w");
        auto make=[&](string dst,string src,string args,string pass){
            s+=ret+" lab_"+dst+"_"+name+"(float"+std::to_string(count)+" p"+args+"){return lab_"+src+"_"+name+"("+p+pass+");}\n";
        };
        make("proj","sample","","");
        make("projgrad","grad",","+g+" dx,"+g+" dy",",dx,dy");
        make("proj_offset","offset",","+o+" delta",",delta");
        make("projgrad_offset","grad_offset",","+g+" dx,"+g+" dy,"+o+" delta",",dx,dy,delta");
        if(!rect){
            make("projlod","lod",",float lod",",lod");
            make("projlod_offset","lod_offset",",float lod,"+o+" delta",",lod,delta");
            if(fragment){
                make("proj","sample",",float bias",",bias");
                make("proj_offset","offset",","+o+" delta,float bias",",delta,bias");
            }
        }
    }
    return s;
}
// Normalized float 1D, 3D and array textures. 1D arrays use one row per
// layer. Offsets affect spatial axes only. Keep array indices unfiltered.
static string floatSampling74(E shape,const string& n,bool fragment,int unit){
    bool line=shape==GL_TEXTURE_1D,rows=shape==GL_TEXTURE_1D_ARRAY,array=shape==GL_TEXTURE_2D_ARRAY;
    string p=line?"float":rows?"float2":"float3",g=line||rows?"float":array?"float2":"float3";
    string o=line||rows?"int":array?"int2":"int3",dim=line?"int":rows?"int2":"int3";
    string tex="lab_tex_"+n,smp="lab_s_"+n,sz="lab_size_"+n,mask="lab_image_flag_"+n;
    string load="lab_load_"+n;
    string src=tex+".Load("+(line?"int2(p,l)":rows?"int4(p.x,0,p.y,l)":"int4(p,l)")+")";
    string s=dim+" "+sz+"(int l){uint w,h,d,m;"+tex+".GetDimensions("+(array?"0":"l")+",w,"+(line?"":"h,d,")+"m);";
    if(array||rows)s+="uint cfg=lab_mip["+std::to_string(unit/4)+"]["+std::to_string(unit%4)+"];d=(cfg>>18)&1023u;";
    if(array)s+="w=max(1u,(w-((cfg>>28)&3u))>>l);h=max(1u,(h-((cfg>>30)&3u))>>l);";
    s+=string("return ")+(line?"int(w)":rows?"int2(w,d)":"int3(w,h,d)")+";}\n";
    s+="float4 "+load+"("+dim+" p,int l){";
    if(!line&&!rows)s+="if((uint(lab_screen.z)&"+mask+")==0u)p.y="+sz+"(l).y-1-p.y;";
    s+="return "+src+";}\n";
    s+="float4 lab_fetch_offset_"+n+"("+dim+" p,int l,"+o+" d){return "+load+"(p+"+(rows?"int2(d,0)":array?"int3(d,0)":"d")+",l);}\n";
    s+=filterFloat76(shape,n,unit,n);
    string dim0=sz+"(0)"+(rows?".x":array?".xy":""),uv=rows?"p.x":array?"p.xy":"p";
    string lambda="lab_lambda_"+n,impl=fragment?lambda+"(lab_dx("+uv+"),lab_dy("+uv+"))":"0.0";
    s+="float "+lambda+"("+g+" dx,"+g+" dy){"+g+" d="+g+"("+dim0+");dx*=d;dy*=d;return 0.5*log2(max(1e-30,max(dot(dx,dx),dot(dy,dy))));}\n";
    for(bool off:{false,true}){
        string suffix=off?"_offset":"",delta=off?","+o+" delta":"",arg=off?"delta":"("+o+")0";
        auto fn=[&](string op,string signature,string expr){
            s+="float4 lab_"+op+"_"+n+"("+p+" p"+signature+"){return lab_mip76_"+n+"(p,"+expr+","+arg+");}\n";
        };
        fn(off?"offset":"sample",delta,impl);
        if(fragment)fn(off?"offset":"sample",delta+",float b",impl+"+b");
        fn("lod"+suffix,",float lod"+delta,"lod");
        fn("grad"+suffix,","+g+" dx,"+g+" dy"+delta,lambda+"(dx,dy)");
    }
    return s;
}
}
