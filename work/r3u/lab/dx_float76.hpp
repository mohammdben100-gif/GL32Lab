#pragma once
namespace gpu {
// R32G32B32A32_FLOAT SampleLevel/SampleGrad can select the wrong mip on
// Gen4. Use typed loads and interpolate the selected levels in GL space.
// Layer coordinates remain discrete even under linear spatial filtering.
// The name of a generated view can differ from the GLSL uniform. Address
// and LOD state always belong to the uniform bound in the current stage.
static string filterFloat76(E shape,const string& n,int unit,const string& uniformName){
    bool line=shape==GL_TEXTURE_1D,rows=shape==GL_TEXTURE_1D_ARRAY,vol=shape==GL_TEXTURE_3D;
    int axes=line||rows?1:vol?3:2;
    string p=line?"float":rows?"float2":"float3",o=axes==1?"int":axes==2?"int2":"int3";
    string fn="lab_mip76_"+n,wrap="lab_wrap76_"+n,sz="lab_size_"+n,load="lab_load_"+n;
    string cfg="lab_mip["+std::to_string(unit/4)+"]["+std::to_string(unit%4)+"]";
    string code="int "+wrap+"(int x,int w,uint op){if(op==1u)return clamp(x,0,w-1);int span=op==2u?2*w:w;int r=x%span;if(r<0)r+=span;return r<w?r:span-1-r;}\n";
    code+="float4 "+fn+"("+p+" p,float lod,"+o+" delta){uint cfg="+cfg+";"
          "lod=lab_limit173_"+uniformName+"(lod);"
          "bool blend=(cfg&(lod<=0.0?65536u:131072u))!=0u;"
          "float level=(cfg&64u)==0u?0.0:clamp(lod,0.0,float((cfg>>8)&255u));"
          "if((cfg&128u)==0u)level=max(0.0,ceil(level-0.5));"
          "int first=int(floor(level)),last=int(ceil(level));float4 result=0;"
          "[loop]for(int k=first;k<=last;k++){";
    if(line)code+="int3 dim=int3("+sz+"(k),1,1);float3 uv=float3(p,0,0);";
    else if(rows)code+="int2 sizes="+sz+"(k);int3 dim=int3(sizes.x,1,sizes.y);float3 uv=float3(p.x,0,0);";
    else code+="int3 dim="+sz+"(k);float3 uv=p;";
    if(rows||shape==GL_TEXTURE_2D_ARRAY)
        code+="int layer=clamp(int(floor("+string(rows?"p.y":"p.z")+"+0.5)),0,dim.z-1);";
    string off=axes==1?"int3(delta,0,0)":axes==2?"int3(delta,0)":"delta";
    code+="float3 at=uv*float3(dim)-(blend?0.5:0.0);int3 base=int3(floor(at))+"+off+";float3 f=frac(at);"
          "float4 v=0;int taps=blend?"+std::to_string(1<<axes)+":1;"
          "[loop]for(int i=0;i<taps;i++){int3 side=int3(i&1,(i>>1)&1,(i>>2)&1);int3 q=base+side;float weight=1.0;bool outside=false;";
    for(int axis=0;axis<axes;axis++){
        string a(1,"xyz"[axis]);
        code+="if(((cfg>>"+std::to_string(2*axis)+")&3u)==3u&&uint(q."+a+")>=uint(dim."+a+"))outside=true;"
              "q."+a+"="+wrap+"(q."+a+",dim."+a+",(cfg>>"+std::to_string(2*axis)+")&3u);"
              "if(blend)weight*=side."+a+"!=0?f."+a+":1.0-f."+a+";";
    }
    string c=line?"q.x":rows?"int2(q.x,layer)":vol?"q":"int3(q.xy,layer)";
    code+="v+=(outside?asfloat(lab_state173_"+uniformName+".edge):"+load+"("+c+",k))*weight;}result=k==first?v:lerp(result,v,frac(level));}return result;}\n";
    return code;
}
}
