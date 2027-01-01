#pragma once
namespace gpu {
// Integer filtering stays in integer resource space; only the incoming
// coordinates and the LOD calculation are floating-point.
static string typedLookup76(E shape,string n,string ret,int unit,bool fragment){
    bool line=shape==GL_TEXTURE_1D,rows=shape==GL_TEXTURE_1D_ARRAY,vol=shape==GL_TEXTURE_3D,flat=shape==GL_TEXTURE_2D;
    string p=line?"float":rows||flat?"float2":"float3",dim=line?"int":rows||flat?"int2":"int3";
    string g=line||rows?"float":vol?"float3":"float2",o=line||rows?"int":vol?"int3":"int2";
    string cfg="lab_mip["+std::to_string(unit/4)+"]["+std::to_string(unit%4)+"]";
    string point="lab_point_"+n,wrap="lab_wrap_"+n,sz="lab_size_"+n,load="lab_load_"+n,lambda="lab_lambda_"+n;
    string dd=rows?".x":shape==GL_TEXTURE_2D_ARRAY?".xy":"",uv="p"+dd;
    string code="int "+wrap+"(float u,int w,int o,uint mode){int t=int(floor(u*float(w)))+o;"
        "if(mode==3u)return uint(t)<uint(w)?t:-1;if(mode==1u)return clamp(t,0,w-1);int period=mode==2u?w*2:w;int j=t%period;if(j<0)j+=period;return j<w?j:period-1-j;}\n";
    code+="float "+lambda+"("+g+" x,"+g+" y){"+g+" d="+g+"("+sz+"(0)"+dd+");x*=d;y*=d;return 0.5*log2(max(1e-30,max(dot(x,x),dot(y,y))));}\n";
    code+=ret+" "+point+"("+p+" p,"+o+" o,float lod){uint bits="+cfg+";int level=0;"
          "lod=lab_limit173_"+n+"(lod);"
          "if((bits&64u)!=0u)level=int(clamp(ceil(lod-0.5),0.0,float((bits>>8)&255u)));"+dim+" s="+sz+"(level);";
    auto axis=[&](string v,int bit){
        return wrap+"(p"+v+",s"+v+","+(rows?"o":"o"+v)+",(bits>>"+std::to_string(bit)+")&3u)";
    };
    string at;
    if(line)at=axis("",0);
    else if(rows)at="int2("+axis(".x",0)+",clamp(int(floor(p.y+0.5)),0,s.y-1))";
    else if(flat)at="int2("+axis(".x",0)+","+axis(".y",2)+")";
    else at="int3("+axis(".x",0)+","+axis(".y",2)+","+(vol?axis(".z",4):"clamp(int(floor(p.z+0.5)),0,s.z-1)")+")";
    code+=dim+" q="+at+";if(any(q<0))return "+(ret=="int4"?"asint(":"asuint(")+"lab_state173_"+n+".edge);return "+load+"(q,level);}\n";
    string implicit=fragment?lambda+"(lab_dx("+uv+"),lab_dy("+uv+"))":"0.0";
    for(bool offset:{false,true}){
        string suffix=offset?"_offset":"",delta=offset?","+o+" delta":"",arg=offset?"delta":"("+o+")0";
        auto fn=[&](string op,string signature,string expression){
            code+=ret+" lab_"+(op.empty()?string("offset"):op+suffix)+"_"+n+"("+p+" p"+signature+"){return "+point+"(p,"+arg+","+expression+");}\n";
        };
        fn(offset?"":"sample",delta,implicit);
        if(fragment)fn(offset?"":"sample",delta+",float bias",implicit+"+bias");
        fn("lod",",float lod"+delta,"lod");
        fn("grad",","+g+" dx,"+g+" dy"+delta,lambda+"(dx,dy)");
    }
    return code;
}
}
