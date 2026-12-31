#pragma once
namespace gpu {
// Compute the GL layout first, independently of HLSL cbuffer packing.
// For a structure array use one array of 16-byte registers. Generate typed
// field reads in the shader so a dynamic subscript never needs a CPU repack.
struct Layout67 {
    std::map<string,vector<Input>> types;
    static int round(int n,int a){return (n+a-1)&~(a-1);}
    static int stride(const Input& x){
        return matrixType(x.type)?16*((x.row?x.type.back():x.type[3])-'0'):x.length?16:components(x.type)*4;
    }
    bool place(vector<Input>& fields,int& end,bool row,unsigned depth=0){
        if(depth>32)return false;
        for(auto& x:fields){
            if(depth)x.row=row;
            bool nested=types.count(x.type)!=0;
            if(!nested&&(!utype(x.type)||textureSampler(x.type)||bufferSampler65(x.type)))return false;
            int width=components(x.type);
            int align=nested||x.length||matrixType(x.type)||width>=3?16:width*4;
            x.slot=round(end,align);
            if(nested){
                x.children=types.at(x.type);
                int size=0;
                if(!place(x.children,size,x.row,depth+1))return false;
                x.span=round(size,16);
            }else{
                if(!matrixType(x.type))x.row=false;
                x.span=stride(x);
            }
            if(x.span<4||std::max(1,x.length)>(65536-x.slot)/x.span)return false;
            end=x.slot+std::max(1,x.length)*x.span;
        }
        return true;
    }
    static void reflect(Block5& block,const vector<Input>& list,const string& prefix,int base){
        for(auto& x:list){
            string name=prefix+x.name;
            if(x.children.empty()){
                block.fields.push_back(x);
                auto& leaf=block.fields.back();leaf.name=name;leaf.slot+=base;
            }else for(int j=0;j<std::max(1,x.length);++j){
                string member=name+(x.length?"["+std::to_string(j)+"]":"")+".";
                reflect(block,x.children,member,base+x.slot+j*x.span);
            }
        }
    }
    static string load(const string& src,const Input& x,int offset){
        auto component=[&](int off){
            return src+"[lab_base+"+std::to_string(off/16)+"]."+string(1,"xyzw"[(off/4)%4]);
        };
        if(matrixType(x.type)){
            int r=x.type.back()-'0',c=x.type[3]-'0';
            string expr=htype(x.type)+"(";
            for(int y=0;y<r;++y)for(int i=0;i<c;++i){
                if(i||y)expr+=",";
                expr+="asfloat("+component(offset+(x.row?y*16+i*4:i*16+y*4))+")";
            }
            return expr+")";
        }
        string value=component(offset);
        if(components(x.type)>1)value+=string("xyzw"+1+(offset%16)/4,components(x.type)-1);
        if(x.type[0]=='u')return value;
        if(x.type[0]=='b')return "("+value+"!=0u)";
        return string(x.type[0]=='i'?"asint(":"asfloat(")+value+")";
    }
    static void decode(string& code,const vector<Input>& list,const string& src,const string& dest,int base){
        for(auto& x:list)for(int j=0;j<std::max(1,x.length);++j){
            string field=dest+"."+x.name+(x.length?"["+std::to_string(j)+"]":"");
            int offset=base+x.slot+j*x.span;
            if(!x.children.empty())decode(code,x.children,src,field,offset);
            else code+=field+"="+load(src,x,offset)+";";
        }
    }
    static string getter(const Block5& b,const Input& x){return "lab_load_"+b.name+"_"+x.name;}
    static string declarations(const Block5& b,string& getters){
        string body;
        for(auto& x:b.roots){
            auto name=b.hlsl(x.name);
            if(!x.accessed87.empty()){
                for(const auto& item:x.accessed87)
                    body+=htype(x.type)+" "+item.second+":packoffset(c"+std::to_string(x.slot/16+item.first)+");";
                continue;
            }
            if(!x.children.empty()){
                string buf="lab_raw_"+b.name+"_"+x.name;
                body+="uint4 "+buf+"["+std::to_string(x.span/16*std::max(1,x.length))+"]:packoffset(c"+std::to_string(x.slot/16)+");";
                getters+=x.type+" "+getter(b,x)+"(int lab_index){int lab_base=lab_index*"+std::to_string(x.span/16)+";"+x.type+" lab_obj;";
                decode(getters,x.children,buf,"lab_obj",0);
                getters+="return lab_obj;}\n";
            }else{
                string swizzle=matrixType(x.type)||x.length?"":string(".")+"xyzw"[(x.slot%16)/4];
                body+=string(matrixType(x.type)?(x.row?"row_major ":"column_major "):"")+htype(x.type)+" "+name+(x.length?"["+std::to_string(x.length)+"]":"")+":packoffset(c"+std::to_string(x.slot/16)+swizzle+");";
            }
        }
        return body;
    }
};
}
