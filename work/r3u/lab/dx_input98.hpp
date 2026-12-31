#pragma once
// Fast path: matching IA types go straight to the linked shader. For other
// layouts specialize only its input adapter, never the uploaded vertex data.
struct Source98 {
    E type;
    U width;
    bool normalize,bgra,split;
};
static DXGI_FORMAT fetch98(E t,U n,bool unorm){
    static constexpr DXGI_FORMAT table[][4]={
        {DXGI_FORMAT_R8_UINT,DXGI_FORMAT_R8G8_UINT,DXGI_FORMAT_UNKNOWN,DXGI_FORMAT_R8G8B8A8_UINT},
        {DXGI_FORMAT_R8_SINT,DXGI_FORMAT_R8G8_SINT,DXGI_FORMAT_UNKNOWN,DXGI_FORMAT_R8G8B8A8_SINT},
        {DXGI_FORMAT_R8_UNORM,DXGI_FORMAT_R8G8_UNORM,DXGI_FORMAT_UNKNOWN,DXGI_FORMAT_R8G8B8A8_UNORM},
        {DXGI_FORMAT_R16_UINT,DXGI_FORMAT_R16G16_UINT,DXGI_FORMAT_UNKNOWN,DXGI_FORMAT_R16G16B16A16_UINT},
        {DXGI_FORMAT_R16_SINT,DXGI_FORMAT_R16G16_SINT,DXGI_FORMAT_UNKNOWN,DXGI_FORMAT_R16G16B16A16_SINT},
        {DXGI_FORMAT_R16_UNORM,DXGI_FORMAT_R16G16_UNORM,DXGI_FORMAT_UNKNOWN,DXGI_FORMAT_R16G16B16A16_UNORM},
        {DXGI_FORMAT_R16_FLOAT,DXGI_FORMAT_R16G16_FLOAT,DXGI_FORMAT_UNKNOWN,DXGI_FORMAT_R16G16B16A16_FLOAT},
        {DXGI_FORMAT_R32_UINT,DXGI_FORMAT_R32G32_UINT,DXGI_FORMAT_R32G32B32_UINT,DXGI_FORMAT_R32G32B32A32_UINT},
        {DXGI_FORMAT_R32_SINT,DXGI_FORMAT_R32G32_SINT,DXGI_FORMAT_R32G32B32_SINT,DXGI_FORMAT_R32G32B32A32_SINT},
        {DXGI_FORMAT_R32_FLOAT,DXGI_FORMAT_R32G32_FLOAT,DXGI_FORMAT_R32G32B32_FLOAT,DXGI_FORMAT_R32G32B32A32_FLOAT}
    };
    int row=t==GL_UNSIGNED_BYTE?(unorm?2:0):t==GL_BYTE?1:t==GL_UNSIGNED_SHORT?(unorm?5:3):
            t==GL_SHORT?4:t==GL_HALF_FLOAT?6:t==GL_UNSIGNED_INT?7:t==GL_INT?8:9;
    return table[row][n-1];
}
static bool buildInputs98(Program& p,const Source98* src,Program::Binding98& result){
    D3D11_INPUT_ELEMENT_DESC elems[16]{};
    U slot=0;bool adapt=false;
    for(auto& a:p.attrs){
        auto& s=src[a.slot];
        if(s.split||s.bgra||s.width!=U(components(a.type))||
           (a.type[0]!='u'&&a.type[0]!='i'&&s.type!=GL_FLOAT&&s.type!=GL_HALF_FLOAT&&
            !(s.normalize&&(s.type==GL_UNSIGNED_BYTE||s.type==GL_UNSIGNED_SHORT))))adapt=true;
    }
    string decl,assign;
    auto vec=[](const string& base,U n){return n==1?base:base+std::to_string(n);};
    for(auto& a:p.attrs){
        U i=U(a.slot);auto& s=src[i];U n=s.width,bytes=inputBytes98(s.type);
        bool unorm=s.normalize&&(s.type==GL_UNSIGNED_BYTE||s.type==GL_UNSIGNED_SHORT);
        bool real=s.type==GL_FLOAT||s.type==GL_HALF_FLOAT||unorm;
        bool sign=s.type==GL_BYTE||s.type==GL_SHORT||s.type==GL_INT;
        string base=real?"float":sign?"int":"uint";
        string expr;
        // 8/16 bit RGB and misaligned interleaved vectors have no matching
        // DXGI vector. Use independent scalars, avoiding a 4th read at EOF.
        for(U k=0;k<(s.split?n:1u);++k){
            if(slot>=16){fail();return false;}
            U width=s.split?1:n;
            elems[slot]={"ATTR",adapt?slot:i,fetch98(s.type,width,unorm),i,k*bytes,D3D11_INPUT_PER_VERTEX_DATA,0};
            if(adapt){
                string name="a"+std::to_string(slot);
                decl+=vec(base,width)+" "+name+":ATTR"+std::to_string(slot)+";";
                if(k)expr+=",";
                expr+="x."+name;
            }
            ++slot;
        }
        if(!adapt)continue;
        if(s.split)expr=vec(base,n)+"("+expr+")";
        if(s.bgra)expr+=".bgra";
        if(!real&&a.type[0]!='u'&&a.type[0]!='i'){
            expr=vec("float",n)+"("+expr+")";
            if(s.normalize){
                // GL 3.2 equation 2.2 differs from DXGI SNORM at e.g. 0.
                if(sign)expr="(2.0*"+expr+"+1.0)";
                expr="("+expr+"/"+(bytes==1?"255.0":bytes==2?"65535.0":"4294967295.0")+")";
            }
        }
        U want=components(a.type);
        if(n>want)expr="("+expr+")."+string("xyzw",want);
        if(n<want){
            for(U j=n;j<want;j++)expr+=j==3?",1":",0";
            expr=htype(a.type)+"("+expr+")";
        }
        assign+="v.a"+std::to_string(i)+"="+expr+";";
    }
    Ptr<Blob> bc=p.signature;
    if(adapt){
        string code=p.vertexSource98,ret=p.wideVertex?"LabPacket":"LabV";
        auto at=code.rfind(ret+" main(LabIn ");
        if(at==string::npos){fail();return false;}
        code.replace(at+ret.size()+1,4,"lab_vertex98");
        code+="struct LabPacked98{"+decl+"};"+ret+
            " main(LabPacked98 x,uint id:SV_VertexID,uint instance:SV_InstanceID){LabIn v;"+
            assign+"return lab_vertex98(v,id,instance);}";
        string log;
        bc=compile(code,"vs_4_0",log);
        if(!bc){p.log=log;fail();return false;}
        if(!valid(c->dev->CreateVertexShader(bc->GetBufferPointer(),bc->GetBufferSize(),nullptr,&result.vs)))return false;
    }else result.vs=p.vs;
    if(slot){
        if(!valid(c->dev->CreateInputLayout(elems,slot,bc->GetBufferPointer(),bc->GetBufferSize(),&result.layout)))return false;
        ++c->stat.layouts;
    }
    return true;
}
static bool bindInputs98(Program& p){
    // The Intel IA rounds the accessible record count down by full stride.
    // Preflight all slots before binding: interleaved attributes can alias.
    for(auto& a:p.attrs){
        auto& v=c->vao->a[a.slot];
        if(!v.enabled||!v.stride||v.stride>2048)continue;
        auto it=c->buffers.find(v.buffer);
        if(it==c->buffers.end()||it->second.mapped)continue;
        auto& b=it->second;
        if(b.bytes<=v.off)continue;
        U rem=(b.bytes-v.off)%v.stride;
        U width=(v.size==GL_BGRA?4:v.size)*inputBytes98(v.type);
        U pad=rem>=width?v.stride-rem:0;
        if(!bufferRole134(b,v.buffer,D3D11_BIND_VERTEX_BUFFER,pad))return false;
    }
    Source98 src[16]{};U active=0;
    string signature;signature.reserve(p.attrs.size()*2);
    for(auto& a:p.attrs){
        U i=U(a.slot);auto& v=c->vao->a[i];
        E expected=a.type[0]=='u'?GL_UNSIGNED_INT:a.type[0]=='i'?GL_INT:GL_FLOAT;
        auto& s=src[i];s={expected,U(components(a.type)),false,false,false};
        Buf* mem=nullptr;
        if(v.enabled){
            auto b=c->buffers.find(v.buffer);
            if(b==c->buffers.end()||b->second.mapped||!(b->second.flags&D3D11_BIND_VERTEX_BUFFER)||
               v.off>=b->second.bytes||v.stride>2048){fail();return false;}
            bool sign=v.type==GL_BYTE||v.type==GL_SHORT||v.type==GL_INT;
            if(v.integer?(expected!=(sign?GL_INT:GL_UNSIGNED_INT)):(expected!=GL_FLOAT)){fail();return false;}
            bool bgra=v.size==GL_BGRA;U n=bgra?4:v.size,bytes=inputBytes98(v.type);
            U align=std::min(4u,bytes*n);
            bool split=bytes<4&&n>1&&(n==3||v.off%align||v.stride%align);
            s={v.type,n,v.normalized,bgra,split};
            mem=b->second.mem.Get();active|=1u<<i;
        }
        c->io->IASetVertexBuffers(i,1,&mem,&v.stride,&v.off);
        signature.push_back(char(s.type-GL_BYTE));
        signature.push_back(char(s.width|(s.normalize?8:0)|(s.bgra?16:0)|(s.split?32:0)));
    }
    auto it=p.layouts.find(signature);
    if(it==p.layouts.end()){
        Program::Binding98 built;
        if(!buildInputs98(p,src,built))return false;
        if(p.layouts.size()>=128)p.layouts.clear();
        it=p.layouts.emplace(std::move(signature),std::move(built)).first;
    }
    // Layouts are shared with the program; the current binding is per context.
    c->inputs98=it->second;
    c->io->IASetInputLayout(c->inputs98.layout.Get());
    if(c->globals.mask[0]!=active){c->globals.mask[0]=active;c->params=true;}
    return true;
}
