#pragma once
namespace gpu {
static void APIENTRY dLineWidth(F width){
    if(!(width>0)||(width>1&&c->forward125())){fail(GL_INVALID_VALUE);return;}
    c->lineWidth=width;c->dirty=true;
}
static void APIENTRY dPointSize(F size){
    if(!(size>0)){fail(GL_INVALID_VALUE);return;}c->pointSize=size;c->dirty=true;
}
static void APIENTRY dPointParameterf(E name,F x){
    if(name==GL_POINT_SPRITE_COORD_ORIGIN){
        if(x!=GL_UPPER_LEFT&&x!=GL_LOWER_LEFT){fail(GL_INVALID_ENUM);return;}c->origin=E(x);
    }else if(name==GL_POINT_FADE_THRESHOLD_SIZE){
        if(!(x>=0)){fail(GL_INVALID_VALUE);return;}c->fade=x;
    }else{fail(GL_INVALID_ENUM);return;}
    c->dirty=true;
}
static void APIENTRY dPointParameterfv(E name,const F* x){dPointParameterf(name,*x);}
static void APIENTRY dPointParameteri(E name,I x){dPointParameterf(name,F(x));}
static void APIENTRY dPointParameteriv(E name,const I* x){dPointParameterf(name,F(*x));}
static void APIENTRY dLogicOp(E op){
    if(op<GL_CLEAR||op>GL_SET){fail(GL_INVALID_ENUM);return;}c->logicOp=op;c->dirty=true;
}
// One non-overlapping primitive per logical operation. Snapshot the original
// destination on the GPU before reading it from the fragment shader.
static bool logicSnapshot(E mode,I count,I instances){
    auto& f=c->fb[c->draw];auto io=c->io.Get();
    if(c->p->logicSource.empty()||mode!=GL_TRIANGLES||count!=3||instances!=1||c->p->gs||f.scaled||f.tex||!f.view||c->discard||!f.writable){fail();return false;}
    static const char* ops[]={"0u","A&B","A&~B","A","~A&B","B","A^B","A|B","~(A|B)","~(A^B)","~B","A|~B","~A","~A|B","~(A&B)","255u"};
    auto& ps=c->p->logicVariants[c->logicOp];
    if(!ps){
        auto text=c->p->logicSource+"return float4(("+ops[c->logicOp-GL_CLEAR]+") & uint4(255,255,255,255))/255.0;}";
        auto exitAt=text.rfind(" uint4 A=");
        if(exitAt!=string::npos)text=stageReturns(text,text.substr(exitAt,text.size()-exitAt-1));
        auto code=compile(text,"ps_4_0",c->p->log);if(!code){fail();return false;}
        if(!valid(c->dev->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&ps)))return false;
    }
    io->PSSetShader(ps.Get(),nullptr,0);
    if(!c->snapshot||!c->snapshotView){
        D3D11_TEXTURE2D_DESC desc={f.width,f.height,1,1,DXGI_FORMAT_R8G8B8A8_UNORM,{1,0},D3D11_USAGE_DEFAULT,D3D11_BIND_SHADER_RESOURCE,0,0};
        if(!valid(c->dev->CreateTexture2D(&desc,nullptr,&c->snapshot))||
           !valid(c->dev->CreateShaderResourceView(c->snapshot.Get(),nullptr,&c->snapshotView)))return false;
    }
    ID3D11ShaderResourceView* empty=nullptr;io->PSSetShaderResources(20,1,&empty);
    io->OMSetRenderTargets(0,nullptr,nullptr);
    Ptr<ID3D11Resource> input;f.view->GetResource(&input);
    io->CopyResource(c->snapshot.Get(),input.Get());++c->stat.copies;
    io->PSSetShaderResources(20,1,c->snapshotView.GetAddressOf());
    io->OMSetRenderTargets(1,f.view.GetAddressOf(),f.depth.Get());return true;
}
// D3D takes flat data from the first vertex. GL can select the last.
// Thin lines need a copy of only the flat fields, per input segment.
static bool lineShader109(Program& p){
    if(p.lastLine109)return true;
    string gs=p.flatIO109+"[maxvertexcount(2)]void main(line LabV input[2],inout LineStream<LabV> stream){LabV v=input[0];";
    for(U i=0;i<32;++i)if(p.flatMask109&(1u<<i)){
        string name=".v"+(i?std::to_string(i):"");
        gs+="v"+name+"=input[1]"+name+";";
    }
    gs+="stream.Append(v);stream.Append(input[1]);}";
    string log;auto code=compile(gs,"gs_4_0",log);
    if(!code){p.log=log;fail();return false;}
    return valid(c->dev->CreateGeometryShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&p.lastLine109));
}
static bool expandPrimitive(bool points,bool fixed=false){
    auto p=fixed?nullptr:c->p;
    if((!fixed&&(!p||p->gs||c->feedback))||!c->w||!c->h){fail();return false;}
    auto& shader=fixed?(points?c->fixed.point:c->fixed.line):(points?p->point:p->line);
    if(!shader){
        size_t slots=fixed?3:std::max(size_t(1),p->varyings);
        string src=fixed?"struct LabV{float4 p:SV_Position;float4 v:COLOR0;float4 v1:COLOR1;float4 v2:COLOR2;};\n":p->flat?p->flatIO109:ioStruct(false,slots);
        bool uv=points&&p&&p->pointCoord;
        bool sized=points&&p&&p->pointSize79;
        if(sized)src.insert(src.rfind('}'),"float lab_size79:LABSIZE;");
        src+="cbuffer Params:register(b2){float4 scale;};struct Expanded{float4 p:SV_Position;";
        string init;
        for(size_t j=0;j<slots;j++){
            string field=string("v")+(j?std::to_string(j):"");
            bool flat=p&&j<32&&(p->flatMask109&(1u<<j));
            if(flat)src+="nointerpolation ";
            src+="float4 "+field+":"+(fixed?"COLOR":"TEXCOORD")+std::to_string(j)+";";
            string from=flat&&!points?"int(scale.w)":"endpoint";
            init+="output."+field+"=input["+from+"]."+field+";";
        }
        if(!fixed){src+="float lab_w:LABW;";init+="output.lab_w=input[endpoint].lab_w;";}
        if(uv)src+="float2 uv:LABUV;";
        src+="};[maxvertexcount(4)] void main(";
        src+=points?"point LabV input[1]":"line LabV input[2]";
        src+=",inout TriangleStream<Expanded> stream){";
        if(!points)src+="float2 dir=normalize((input[1].p.xy/input[1].p.w-input[0].p.xy/input[0].p.w)/scale.xy);float2 side=float2(-dir.y,dir.x);";
        src+="[unroll]for(int i=0;i<4;i++){Expanded output;int endpoint=";
        src+=points?"0;":"i/2;";
        src+=init+"output.p=input[endpoint].p;float2 corner=float2(i&1,i/2)*2-1;";
        if(sized)src+="float size79=scale.w!=0?clamp(input[0].lab_size79,1.0,64.0):1.0;output.p.xy+=corner*scale.xy*size79*output.p.w;";
        else src+=points?"output.p.xy+=corner*scale.xy*output.p.w;":"output.p.xy+=corner.x*side*scale.xy*output.p.w;";
        if(uv)src+="output.uv=corner*float2(0.5,scale.z)+0.5;";
        src+="stream.Append(output);}}";
        string log;auto code=compile(src,"gs_4_0",log);if(!code){if(p)p->log=log;fail();return false;}
        if(!valid(c->dev->CreateGeometryShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&shader)))return false;
    }
    F size=std::clamp(points?c->pointSize:c->lineWidth,1.f,64.f);
    bool dynamicSize=points&&p&&p->pointSize79&&c->programPoint79;
    if(dynamicSize)size=1;
    F params[]={size/c->w,size/c->h,c->origin==GL_UPPER_LEFT?-.5f:.5f,(dynamicSize||(!points&&p&&p->flat&&c->provoking==GL_LAST_VERTEX_CONVENTION))?1.f:0.f};
    if(!c->primitiveParams)c->primitiveParams=makeBuffer(16,D3D11_BIND_CONSTANT_BUFFER);
    if(!c->primitiveParams)return false;
    if(memcmp(c->lastPrimitive,params,16)){
        c->io->UpdateSubresource(c->primitiveParams.Get(),0,nullptr,params,0,0);memcpy(c->lastPrimitive,params,16);++c->stat.uploads;
    }
    c->io->GSSetConstantBuffers(2,1,c->primitiveParams.GetAddressOf());
    c->io->GSSetShader(shader.Get(),nullptr,0);c->dirty=true;
    ++c->stat.geometry;return true;
}
}
