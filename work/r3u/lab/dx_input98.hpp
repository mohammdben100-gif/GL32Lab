#pragma once
#include "dx_fetch168.hpp"
// Fast path: matching IA types go straight to the linked shader. For other
// layouts specialize only its input adapter, never the uploaded vertex data.
struct Source98 {
    E type;
    U width;
    bool normalize,bgra,split,pull=false,constant=false;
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
static bool buildInputs98(Program& p,const Source98* src,Program::Binding98& result,
                          const string* initial=nullptr,Ptr<Blob>* compiled=nullptr){
    D3D11_INPUT_ELEMENT_DESC elems[16]{};
    U slot=0;bool adapt=false;
    for(auto& a:p.attrs){
        auto& s=src[a.slot];
        if(s.constant||s.pull||s.type==GL_DOUBLE||s.split||s.bgra||s.width!=U(components(a.type))||
           (a.type[0]!='u'&&a.type[0]!='i'&&s.type!=GL_FLOAT&&s.type!=GL_HALF_FLOAT&&
            !(s.normalize&&(s.type==GL_UNSIGNED_BYTE||s.type==GL_UNSIGNED_SHORT))))adapt=true;
    }
    string decl,assign,pulled;bool binary64=false;
    auto vec=[](const string& base,U n){return n==1?base:base+std::to_string(n);};
    for(auto& a:p.attrs){
        U i=U(a.slot);auto& s=src[i];U n=s.width,bytes=inputBytes98(s.type);
        // The translated vertex entry reads disabled slots from lab_a.
        // They need neither an IA stream nor a fetch view.
        if(s.constant){assign+="v.a"+std::to_string(i)+"=0;";continue;}
        bool unorm=s.normalize&&(s.type==GL_UNSIGNED_BYTE||s.type==GL_UNSIGNED_SHORT);
        bool real=s.type==GL_FLOAT||s.type==GL_HALF_FLOAT||s.type==GL_DOUBLE||unorm;
        bool sign=s.type==GL_BYTE||s.type==GL_SHORT||s.type==GL_INT;
        string base=real?"float":sign?"int":"uint";
        string expr;
        // 8/16 bit RGB and misaligned interleaved vectors have no matching
        // DXGI vector. Use independent scalars, avoiding a 4th read at EOF.
        if(s.type==GL_DOUBLE&&!binary64){pulled+=double168;binary64=true;}
        if(s.type==GL_DOUBLE&&!s.pull){
            // Each IA element holds one or two double values, little-endian.
            // Decode from the original words without a resource readback.
            for(U k=0;k<n;k+=2){
                if(slot>=16){fail();return false;}
                U width=std::min(2u,n-k)*2;
                elems[slot]={"ATTR",slot,fetch98(GL_UNSIGNED_INT,width,false),i,k*8,D3D11_INPUT_PER_VERTEX_DATA,0};
                string name="a"+std::to_string(slot);
                decl+=vec("uint",width)+" "+name+":ATTR"+std::to_string(slot)+";";
                if(k)expr+=",";
                expr+="lab_double168(x."+name+".x,x."+name+".y)";
                if(width==4)expr+=",lab_double168(x."+name+".z,x."+name+".w)";
                ++slot;
            }
            if(n>1)expr=vec("float",n)+"("+expr+")";
        }else if(s.pull){
            string j=std::to_string(i),name="lab_src165_"+j;
            bool words=bytes>=4&&s.split;
            pulled+="Buffer<"+(words?"uint4":vec(base,s.split?1:n))+"> "+name+":register(t"+std::to_string(96+i)+");";
            assign+="uint2 f"+j+"=lab_fetch165["+std::to_string(i/2)+"]."+(i%2?"zw":"xy")+";"
                "uint off"+j+"=f"+j+".x+(id+lab_draw163.x)*f"+j+".y;";
            for(U k=0;k<(s.split?n:1u);k++){
                if(k)expr+=",";
                if(words){
                    string at="off"+j;
                    if(s.type==GL_DOUBLE)
                        expr+="lab_double168("+word168(name,at,2*k)+","+word168(name,at,2*k+1)+")";
                    else expr+=(real?"asfloat(":sign?"asint(":"uint(")+word168(name,at,k)+")";
                }else expr+=name+"[off"+j+"+"+std::to_string(k)+"u]";
            }
            result.pull165|=1u<<i;
        }else for(U k=0;k<(s.split?n:1u);++k){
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
        string code=initial?*initial:p.vertexSource98,ret=p.wideVertex?"LabPacket":"LabV";
        auto at=code.rfind(ret+" main(LabIn ");
        if(at==string::npos){fail();return false;}
        code.replace(at+ret.size()+1,4,"lab_vertex98");
        if(p.wideVertex&&result.pull165)code+=stateLayout117;
        code+=pulled;
        if(slot)code+="struct LabPacked98{"+decl+"};";
        code+=ret+" main("+(slot?"LabPacked98 x,":"")+
            "uint id:SV_VertexID,uint instance:SV_InstanceID){LabIn v;"+
            assign+"return lab_vertex98(v,id,instance);}";
        string log;
        bc=compile(code,"vs_4_0",log);
        if(!bc){p.log=log;if(!initial)fail();return false;}
        if(compiled){*compiled=bc;return true;}
        if(!valid(c->dev->CreateVertexShader(bc->GetBufferPointer(),bc->GetBufferSize(),nullptr,&result.vs)))return false;
    }else result.vs=p.vs;
    if(slot){
        if(!valid(c->dev->CreateInputLayout(elems,slot,bc->GetBufferPointer(),bc->GetBufferSize(),&result.layout)))return false;
        ++c->stat.layouts;
    }
    return true;
}
// Validate the actual shader body through the same input adapter as a
// subsequent draw. This keeps all GL attributes plus both system IDs.
static Ptr<Blob> dense167(Program& p,const string& vs){
    Source98 src[16]{};
    U count=0;
    for(auto& a:p.attrs){
        E type=a.type[0]=='u'?GL_UNSIGNED_INT:a.type[0]=='i'?GL_INT:GL_FLOAT;
        U width=U(components(a.type));bool fetch=count++<p.attrs.size()-14;
        src[a.slot]={type,width,false,false,fetch&&width==3,fetch};
    }
    Ptr<Blob> code;
    Program::Binding98 unused;
    buildInputs98(p,src,unused,&vs,&code);
    return code;
}
static bool bindInputs98(Program& p){
    // One GL attribute may need up to four IA elements. Move the largest
    // split attributes to typed vertex shader fetches only on overflow.
    U costs[16]{},total=0,pull=0;
    for(auto& a:p.attrs){
        U i=U(a.slot);auto& v=c->vao->a[i];
        U n=v.size==GL_BGRA?4:v.size,bytes=inputBytes98(v.type),align=std::min(4u,n*bytes);
        if(!v.enabled)continue;
        if(v.stride>2048&&!(c->gatheredMask168&(1u<<i))){pull|=1u<<i;continue;}
        costs[i]=v.type==GL_DOUBLE?(n+1)/2:bytes<4&&n>1&&(n==3||v.off%align||v.stride%align)?n:1u;
        total+=costs[i];
    }
    // The SM4 compiler counts the two system-value inputs in its
    // 16-register vertex signature, even on an adapted entry point.
    constexpr U capacity165=14;
    for(U width=4;width>0&&total>capacity165;width--)for(auto& a:p.attrs){
        U i=U(a.slot);auto& v=c->vao->a[i];
        if(costs[i]!=width||(v.off|v.stride)%inputBytes98(v.type))continue;
        total-=width;pull|=1u<<i;
        if(total<=capacity165)break;
    }
    // The Intel IA rounds the accessible record count down by full stride.
    // Merge interleaved streams before promoting a store. A promotion
    // copies the buffer and rebuilds all SRVs that refer to its allocation.
    struct Requirement172 { Buffer* store; U id,roles,tail; };
    Requirement172 needed[16];U stores=0;
    for(auto& a:p.attrs){
        auto& v=c->vao->a[a.slot];
        if(!v.enabled||!v.stride)continue;
        if((c->gatheredMask168&~pull)&(1u<<a.slot))continue;
        auto it=c->buffers.find(v.buffer);
        if(it==c->buffers.end()||it->second.mapped)continue;
        auto& b=it->second;
        if(b.bytes<=v.off)continue;
        U width=v.size==GL_BGRA?4:v.size;
        bool fetch=(pull&(1u<<a.slot))!=0;
        U role=fetch?D3D11_BIND_SHADER_RESOURCE:D3D11_BIND_VERTEX_BUFFER;
        U pad=0;
        if(fetch){
            if(words168(v.type,width,v.off,v.stride))pad=(-b.bytes)&15u;
        }else{
            U rem=(b.bytes-U(v.off))%v.stride;
            if(rem>=width*inputBytes98(v.type))pad=v.stride-rem;
        }
        if(b.mem&&(b.flags&role)&&b.tail98>=pad)continue;
        U j=0;
        while(j<stores&&needed[j].store!=&b)++j;
        if(j==stores)needed[stores++]={&b,v.buffer,role,pad};
        else{needed[j].roles|=role;needed[j].tail=std::max(needed[j].tail,pad);}
    }
    for(U j=0;j<stores;++j){
        const auto& need=needed[j];
        if(!bufferRole134(*need.store,need.id,need.roles,need.tail))return false;
    }
    Source98 src[16]{};U active=0;
    ID3D11ShaderResourceView* views[16]{};
    string signature;signature.reserve(p.attrs.size()*2);
    for(auto& a:p.attrs){
        U i=U(a.slot);auto& v=c->vao->a[i];
        E expected=a.type[0]=='u'?GL_UNSIGNED_INT:a.type[0]=='i'?GL_INT:GL_FLOAT;
        auto& s=src[i];s={expected,U(components(a.type)),false,false,false,false,!v.enabled};
        Buf* mem=nullptr;
        if(v.enabled){
            auto b=c->buffers.find(v.buffer);
            bool fetch=(pull&(1u<<i))!=0;
            if(b==c->buffers.end()||b->second.mapped||v.off>=b->second.bytes||
               !(b->second.flags&(fetch?D3D11_BIND_SHADER_RESOURCE:D3D11_BIND_VERTEX_BUFFER))){fail();return false;}
            bool sign=v.type==GL_BYTE||v.type==GL_SHORT||v.type==GL_INT;
            if(v.integer?(expected!=(sign?GL_INT:GL_UNSIGNED_INT)):(expected!=GL_FLOAT)){fail();return false;}
            bool bgra=v.size==GL_BGRA;U n=bgra?4:v.size,bytes=inputBytes98(v.type);
            U align=std::min(4u,bytes*n);
            bool split=bytes<4&&n>1&&(n==3||v.off%align||v.stride%align);
            s={v.type,n,v.normalized,bgra,split,fetch};
            if(fetch){
                bool words=words168(v.type,n,v.off,v.stride);
                if((v.off|v.stride)%(words?4:bytes)||b->second.bytes<bytes){fail();return false;}
                D3D11_SHADER_RESOURCE_VIEW_DESC desc{};
                // A vector view issues a single typed load for an aligned
                // attribute. Packed RGB and sub-vector offsets use scalars.
                s.split=words||n==3||v.off%(bytes*n)||v.stride%(bytes*n);
                U width=s.split?1:n,unit=words?4:bytes*width;
                desc.Format=words?DXGI_FORMAT_R32G32B32A32_UINT:fetch98(v.type,width,v.normalized&&(v.type==GL_UNSIGNED_BYTE||v.type==GL_UNSIGNED_SHORT));
                desc.ViewDimension=D3D11_SRV_DIMENSION_BUFFER;
                desc.Buffer.NumElements=words?(b->second.bytes+15)/16:b->second.bytes/unit;
                auto& view=b->second.attributes165[desc.Format];
                if(!view&&!valid(c->dev->CreateShaderResourceView(b->second.mem.Get(),&desc,&view)))return false;
                views[i]=view.Get();
                U pair[]={U(v.off)/unit,v.stride/unit};
                auto dst=c->globals.fetch165[i];
                if(memcmp(pair,dst,sizeof pair)){memcpy(dst,pair,sizeof pair);c->params=true;}
            }else mem=b->second.mem.Get();
            active|=1u<<i;
        }
        U stride=mem?v.stride:0,offset=mem?U(v.off):0;
        if(mem&&(c->gatheredMask168&(1u<<i))){
            mem=c->gathered168[i].Get();stride=s.width*inputBytes98(v.type);offset=0;
        }
        c->io->IASetVertexBuffers(i,1,&mem,&stride,&offset);
        signature.push_back(char(s.type-GL_BYTE));
        signature.push_back(char(s.width|(s.normalize?8:0)|(s.bgra?16:0)|(s.split?32:0)|(s.pull?64:0)|(s.constant?128:0)));
    }
    if(pull||c->inputs98.pull165)c->io->VSSetShaderResources(96,16,views);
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
