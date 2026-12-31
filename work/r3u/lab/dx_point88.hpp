// Included inside gpu. Keep the GL primitive stream intact when expanding
// each point to four vertices would overflow the SM4 invocation budget.
// Stream payloads use integer lanes so no cast rounds integer varyings.
static bool pointShader88(Program& p,const Shader& g,const string& gs,string& quad){
    auto& pass=p.points88;
    string pack="LabPoint88 out88;",unpack="LabG lab_g;";
    U words=0;
    auto field=[&](string name,U width,char kind='f'){
        for(U i=0;i<width;i++,words++){
            string lane=".q"+std::to_string(words/4)+"."+string(1,"xyzw"[words%4]);
            string src=name+(width>1?"."+string(1,"xyzw"[i]):"");
            pack+="out88"+lane+"="+(kind=='u'?src:"asuint("+src+")")+";";
            string value=words<64?"pts[0]"+lane:"hi89_"+std::to_string(words/4)+"."+string(1,"xyzw"[words%4]);
            unpack+=src+"="+(kind=='u'?value:(kind=='i'?"asint(":"asfloat(")+value+")")+";";
        }
    };
    field("lab_g.p",4);
    if(g.pointOut79){unpack+="float lab_size79;";field("lab_size79",1);}
    for(U i=0;i<g.out.size();++i)
        field("lab_g.v"+(i?std::to_string(i):""),components(g.out[i].type),g.out[i].type[0]);
    if(g.clip68){field("lab_g.lab_lo",4);field("lab_g.lab_hi",4);}
    if(g.layer)field("lab_g.layer",1,'u');
    if(g.primitiveID)field("lab_g.primitive",1,'u');
    if(gsCarryW67(g))unpack+="lab_g.lab_w=lab_g.p.w;";
    if(words>gsOut67){p.log="point replay exceeds SM4 output width";return false;}
    string io="struct LabPoint88{",upper,loads;
    D3D11_SO_DECLARATION_ENTRY so[32]{};
    D3D11_INPUT_ELEMENT_DESC ia[16]{};
    constexpr DXGI_FORMAT formats[]={DXGI_FORMAT_R32_UINT,DXGI_FORMAT_R32G32_UINT,
        DXGI_FORMAT_R32G32B32_UINT,DXGI_FORMAT_R32G32B32A32_UINT};
    UINT fields=(words+3)/4;
    for(UINT i=0;i<fields;i++){
        U n=std::min(4u,words-i*4);
        string id=std::to_string(i);
        (i<16?io:upper)+="uint"+(n==1?string():std::to_string(n))+" q"+id+":PNT"+id+";";
        so[i]={0,"PNT",i,0,BYTE(n),0};
        if(i<16)ia[i]={"PNT",i,formats[n-1],0,i*16,D3D11_INPUT_PER_VERTEX_DATA,0};
        else loads+="uint4 hi89_"+id+"=lab_high89.Load(id89*"+std::to_string(fields-16)+"+"+std::to_string(i-16)+");";
    }
    string producer=io+upper+"};\n"+gs;
    io+="};\n";
    auto repl=[&](string from,string to){
        size_t i=0;
        while((i=producer.find(from,i))!=string::npos){
            producer.replace(i,from.size(),to);i+=to.size();
        }
    };
    repl("PointStream<LabG>","PointStream<LabPoint88>");
    repl("lab_stream.Append(lab_g);",pack+"lab_stream.Append(out88);");
    auto stream=compile(producer,"gs_4_0",p.log);
    if(!stream)return false;
    pass.stride=4*std::min(64u,words);
    UINT low=std::min(16u,fields);
    auto h=c->dev->CreateGeometryShaderWithStreamOutput(stream->GetBufferPointer(),stream->GetBufferSize(),
        so,low,&pass.stride,1,0,nullptr,&pass.emit);
    if(!valid(h)){p.log="point stream creation "+std::to_string(h);return false;}
    if(fields>16){
        // FL10 stream-output and vertex-input widths are 64 components.
        // The second stream is fetched by point ordinal in the raster GS.
        pass.upperStride=16*(fields-16);
        h=c->dev->CreateGeometryShaderWithStreamOutput(stream->GetBufferPointer(),stream->GetBufferSize(),
             so+16,fields-16,&pass.upperStride,1,0,nullptr,&pass.upper);
        if(!valid(h)){p.log="upper point stream creation "+std::to_string(h);return false;}
    }
    auto vs=compile(io+"LabPoint88 main(LabPoint88 pt){return pt;}","vs_4_0",p.log);
    if(!vs)return false;
    if(!valid(c->dev->CreateVertexShader(vs->GetBufferPointer(),vs->GetBufferSize(),nullptr,&pass.pass))||
       !valid(c->dev->CreateInputLayout(ia,low,vs->GetBufferPointer(),vs->GetBufferSize(),&pass.layout))){
        p.log="point replay input layout";return false;
    }
    const auto at=gs.find("[maxvertexcount(");
    if(at==string::npos){p.log="missing point producer";return false;}
    if(pass.upper)io+="Buffer<uint4> lab_high89:register(t127);";
    quad=io+gs.substr(0,at)+"[maxvertexcount(1)] void main(point LabPoint88 pts[1],uint id89:SV_PrimitiveID,inout PointStream<LabG> lab_stream){"+
        loads+unpack+"lab_stream.Append(lab_g);}";
    return true;
}
