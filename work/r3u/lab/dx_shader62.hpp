#pragma once
namespace gpu {
// Coordinates in screen space occupy several physical texels in grid mode.
// Gradients used by a shader and its implicit LOD must be in logical pixels.
static string gradHelpers62(const Shader& stage){
    string s;
    if(stage.type!=GL_FRAGMENT_SHADER)return s;
    if(!ssaa)return "#define lab_dx(x) ddx(x)\n#define lab_dy(x) (-ddy(x))\n#define lab_width(x) fwidth(x)\n";
    s+="float lab_scale_x(){return 1.0/lab_screen.y;}\n";
    s+="float lab_scale_y(){return ((lab_mask.z&15u)>=4u)?2.0:1.0;}\n";
    s+="#define lab_dx(x) (ddx(x)*lab_scale_x())\n#define lab_dy(x) (-ddy(x)*lab_scale_y())\n";
    if(stage.derivatives)for(string t:{"float","float2","float3","float4"})
        s+=t+" lab_width("+t+" x){return abs(lab_dx(x))+abs(lab_dy(x));}\n";
    return s;
}
// Explicit LOD on the target driver sampled the last level for both 0 and 1.
// Texture.Load reads the correct subresource in both shader stages. Apply
// address modes in GL coordinates before flipping individual texel indices.
static string mipHelpers62(const string& n,int slot){
    string code=R"(
int lab_wrap_@(int x,int w,uint m){
    if(m==1u)return clamp(x,0,w-1);
    int period=m==2u?2*w:w;
    int r=x-int(floor(float(x)/float(period)))*period;
    return r>=w?period-1-r:r;
}
float4 lab_texel_@(int2 p,int2 size,int l,uint cfg){
    if(((cfg&3u)==3u&&uint(p.x)>=uint(size.x))||((cfg&12u)==12u&&uint(p.y)>=uint(size.y)))
        return asfloat(lab_state173_@.edge);
    int x=lab_wrap_@(p.x,size.x,cfg&3u);
    int y=lab_wrap_@(p.y,size.y,(cfg>>2)&3u);
    if((uint(lab_screen.z)&lab_image_flag_@)==0u)y=size.y-1-y;
    return lab_tex_@.Load(int3(x,y,l));
}
float4 lab_filter_@(float2 p,int l,uint cfg,bool blendTaps,int2 delta){
    int2 size=lab_size_@(l);float2 uv=p*float2(size)+float2(delta);
    if(!blendTaps)return lab_texel_@(int2(floor(uv)),size,l,cfg);
    float2 pos=uv-0.5;int2 a=int2(floor(pos));float2 b=frac(pos);
    return lerp(lerp(lab_texel_@(a,size,l,cfg),lab_texel_@(a+int2(1,0),size,l,cfg),b.x),
                lerp(lab_texel_@(a+int2(0,1),size,l,cfg),lab_texel_@(a+int2(1,1),size,l,cfg),b.x),b.y);
}
float4 lab_lod_offset_@(float2 p,float lod,int2 delta){
    lod=lab_limit173_@(lod);
    uint cfg=lab_mip[!][?];bool taps=(cfg&(lod<=0.0?16u:32u))!=0u;
    float level=(cfg&64u)!=0u?clamp(lod,0.0,float((cfg>>8)&255u)):0.0;
    // Keep one Load/filter body in SM4 bytecode even when many distinct
    // projected calls occur in the same shader. Preserve interpolation order.
    if((cfg&128u)==0u)level=max(0.0,ceil(level-0.5));
    int first=int(floor(level)),last=int(ceil(level));
    float4 value=0;
    [loop]for(int k=first;k<=last;++k){
        float4 v=lab_filter_@(p,k,cfg,taps,delta);
        value=k==first?v:lerp(value,v,frac(level));
    }
    return value;
}
float4 lab_lod_@(float2 p,float lod){return lab_lod_offset_@(p,lod,int2(0,0));}
)";
    code.replace(code.find("[!][?]"),6,"["+std::to_string(slot/4)+"]["+std::to_string(slot%4)+"]");
    for(size_t at=0;(at=code.find('@',at))!=string::npos;at+=n.size())code.replace(at,1,n);
    return code;
}
static string tex2Helpers62(const Shader& stage,const string& n,int slot){
    string code;
    string t="lab_tex_"+n,s="lab_s_"+n,flag="lab_image_flag_"+n;
    const string sample="lab_sample_"+n;
    bool fragment=stage.type==GL_FRAGMENT_SHADER;
    // Calls can contain whitespace before '('. Explicit LOD and padded
    // implicit sampling share the same logical-coordinate filter.
    string cfg="lab_mip["+std::to_string(slot/4)+"]["+std::to_string(slot%4)+"]";
    string edge="if(("+cfg+"&0xf0000000u)!=0u)return lab_lod_"+n+"(p,";
    bool offsets=false;
    for(string op:{"lab_offset_","lab_grad_offset_","lab_proj_offset_","lab_projgrad_offset_"})
        if(stage.body.find(op+n)!=string::npos||stage.helpers.find(op+n)!=string::npos)offsets=true;
    bool gradients=offsets;
    for(string op:{"lab_grad_","lab_projgrad_"})if(stage.body.find(op+n)!=string::npos||stage.helpers.find(op+n)!=string::npos)gradients=true;
    code+=mipHelpers62(n,slot);
    code+="float lab_lambda_"+n+"(float2 dx,float2 dy){float2 sz=float2(lab_size_"+n+"(0));dx*=sz;dy*=sz;return 0.5*log2(max(1e-30,max(dot(dx,dx),dot(dy,dy))));}\n";
    string implicit="lab_lambda_"+n+"(lab_dx(p),lab_dy(p))";
    if(fragment){
        code+="float4 "+sample+"(float2 p){"+edge+implicit+");float2 uv=lab_uv("+flag+",p);";
        code+=ssaa?"return "+t+".SampleGrad("+s+",uv,lab_dx(uv),lab_dy(uv));}\n":
                   "return "+t+".Sample("+s+",uv);}\n";
        code+="float4 "+sample+"(float2 p,float bias){"+edge+implicit+"+bias);float2 uv=lab_uv("+flag+",p);float k=exp2(bias);";
        code+="return "+t+".SampleGrad("+s+",uv,k*lab_dx(uv),k*lab_dy(uv));}\n";
    }else{
        code+="float4 "+sample+"(float2 p){"+edge+"0.0);return "+t+".SampleLevel("+s+",lab_uv("+flag+",p),0.0);}\n";
    }
    if(gradients){
        code+="float4 lab_grad_"+n+"(float2 p,float2 x,float2 y){return lab_lod_"+n+"(p,lab_lambda_"+n+"(x,y));}\n";
    }else{
        code+="float4 lab_grad_"+n+"(float2 p,float2 x,float2 y){if((uint(lab_screen.z)&"+flag+")==0u){x.y=-x.y;y.y=-y.y;}";
        code+="return "+t+".SampleGrad("+s+",lab_uv("+flag+",p),x,y);}\n";
    }
    if(offsets){
        code+="float4 lab_grad_offset_"+n+"(float2 p,float2 x,float2 y,int2 o){return lab_lod_offset_"+n+"(p,lab_lambda_"+n+"(x,y),o);}\n";
        if(fragment){
            code+="float4 lab_offset_"+n+"(float2 p,int2 o,float b){return lab_lod_offset_"+n+"(p,b+lab_lambda_"+n+"(lab_dx(p),lab_dy(p)),o);}\n";
            code+="float4 lab_offset_"+n+"(float2 p,int2 o){return lab_offset_"+n+"(p,o,0.0);}\n";
        }else code+="float4 lab_offset_"+n+"(float2 p,int2 o){return lab_lod_offset_"+n+"(p,0.0,o);}\n";
    }
    for(string type:{"float3","float4"}){
        string coord=type=="float3"?"p.xy/p.z":"p.xy/p.w";
        code+="float4 lab_proj_"+n+"("+type+" p){return "+sample+"("+coord+");}\n";
        if(fragment)code+="float4 lab_proj_"+n+"("+type+" p,float b){return "+sample+"("+coord+",b);}\n";
        code+="float4 lab_projlod_"+n+"("+type+" p,float l){return lab_lod_"+n+"("+coord+",l);}\n";
        code+="float4 lab_projlod_offset_"+n+"("+type+" p,float l,int2 delta){return lab_lod_offset_"+n+"("+coord+",l,delta);}\n";
        code+="float4 lab_projgrad_"+n+"("+type+" p,float2 x,float2 y){return lab_grad_"+n+"("+coord+",x,y);}\n";
        if(offsets){
            code+="float4 lab_proj_offset_"+n+"("+type+" p,int2 o){return lab_offset_"+n+"("+coord+",o);}\n";
            code+="float4 lab_projgrad_offset_"+n+"("+type+" p,float2 x,float2 y,int2 o){return lab_grad_offset_"+n+"("+coord+",x,y,o);}\n";
            if(fragment)code+="float4 lab_proj_offset_"+n+"("+type+" p,int2 o,float b){return lab_offset_"+n+"("+coord+",o,b);}\n";
        }
    }
    return code;
}
static string center62(const vector<Input>& outputs,bool withCoord,bool derivatives,bool exactWidth){
    string ps="uint lab_n=lab_mask.z&15u;uint2 lab_grid=uint2(lab_n==8?4:(lab_n>=2?2:1),lab_n>=4?2:1);"
        "float2 lab_sampleXY=lab_pixel.p.xy;float2 lab_step=float2(lab_screen.y,lab_n>=4?0.5:1.0);";
    // Preserve a physical quad until a derivative-dependent program has run.
    // For ordinary smooth varyings, project a linear numerator and reciprocal
    // clip W to the pixel center, then divide once per varying.
    if(!derivatives){
        ps+="if(lab_n!=0u){float2 lab_delta=(floor(lab_sampleXY*lab_step)+0.5)*float2(lab_grid)-lab_sampleXY;"
            "float lab_r=lab_pixel.p.w;float lab_center=lab_r+ddx(lab_r)*lab_delta.x+ddy(lab_r)*lab_delta.y;";
        for(size_t j=0;j<outputs.size();++j){
            if(outputs[j].flat)continue;
            string q="lab_pixel.v"+(j?std::to_string(j):"");
            if(outputs[j].linear)ps+=q+"+=ddx("+q+")*lab_delta.x+ddy("+q+")*lab_delta.y;";
            else {
                string type=exactWidth?htype(outputs[j].type):"float4";
                ps+="{"+type+" num="+q+"*lab_r;"+q+"=(num+ddx(num)*lab_delta.x+ddy(num)*lab_delta.y)/lab_center;}";
            }
        }
        if(withCoord)ps+="lab_pixel.p.z+=ddx(lab_pixel.p.z)*lab_delta.x+ddy(lab_pixel.p.z)*lab_delta.y;lab_pixel.p.w=lab_center;";
        ps+="lab_pixel.p.xy+=lab_delta;}";
    }
    return ps+"lab_pixel.p.xy*=lab_step;";
}
}
