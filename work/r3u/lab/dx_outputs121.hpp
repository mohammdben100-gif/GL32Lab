#pragma once
// Keep GLSL names separate from the physical exports. One uniform fragment
// color can feed all draw buffers. A user array needs consecutive slots.
struct Fragment121 {
    std::array<string,8> type,source;
    bool broadcast=false;
    bool assign(Program& p,const Shader& f){
        p.locations.clear();p.output.clear();p.outputClass.fill(0);
        if(f.out.empty())return true;
        broadcast=f.out[0].name=="gl_FragColor";
        std::array<int,8> base{};std::array<unsigned,8> sizes{};
        unsigned count=0,total=0,occupied=0;
        for(auto& output:f.out){
            U width=broadcast?8u:U(std::max(1,output.length));
            if(count==8||width>8-total)return false;
            total+=width;sizes[count]=width;
            const bool fixed=broadcast||output.name=="gl_FragData";
            auto at=p.colors.find(output.name);
            if(!fixed&&at==p.colors.end()&&output.length)at=p.colors.find(output.name+"[0]");
            base[count]=-1;
            if(fixed||at!=p.colors.end()){
                U first=fixed?0u:at->second;
                if(first>8-width)return false;
                U mask=((1u<<width)-1u)<<first;
                if(occupied&mask)return false;
                occupied|=mask;base[count]=int(first);
            }
            ++count;
        }
        // Only eight registers. Backtrack if earlier implicit choices
        // fragmented space around explicit bindings.
        auto place=[&](auto& self,U i,U used)->bool{
            if(i==count)return true;
            if(base[i]>=0)return self(self,i+1,used);
            U mask=(1u<<sizes[i])-1u;
            for(U j=0;j+sizes[i]<=8;j++,mask<<=1)if(!(used&mask)){
                base[i]=int(j);
                if(self(self,i+1,used|mask))return true;
                base[i]=-1;
            }
            return false;
        };
        if(!place(place,0,occupied))return false;
        for(U i=0;i<count;++i){
            auto& o=f.out[i];
            for(U n=0;n<sizes[i];++n){
                if(o.length&&!(o.active126&(1u<<n)))continue;
                U slot=base[i]+n;
                source[slot]=o.name;
                if(o.length)source[slot]+="["+std::to_string(n)+"]";
                type[slot]=htype(o.type);
                p.outputClass[slot]=type[slot][0];
                if(!broadcast||!n)if(!p.locations.emplace(source[slot],slot).second)return false;
            }
        }
        p.output=source[0];
        return true;
    }
    static string locals(const Shader& f){
        string decl;
        for(auto& o:f.out){
            decl+=htype(o.type)+" "+o.name;
            if(o.length)decl+="["+std::to_string(o.length)+"]";
            decl+=";";
        }
        return decl;
    }
    string parameters()const{
        string params;
        for(U i=1;i<8;++i)if(!source[i].empty()){
            auto n=std::to_string(i);
            params+=",out "+type[i]+" lab_color"+n+":SV_Target"+n;
        }
        return params;
    }
    string stores()const{
        string code;
        for(U i=1;i<8;++i)if(!source[i].empty()){
            code+="lab_color"+std::to_string(i)+"=";
            if(type[i][0]=='f')code+="lab_mask.w!=0u?saturate("+source[i]+"):";
            code+=source[i]+";";
        }
        return code;
    }
};
