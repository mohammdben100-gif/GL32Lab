#pragma once
// After expression typing but before assigning fragment color locations.
// A declaration alone does not consume a target. Preserve full array
// extents for GLSL length and binding, but never export unused registers.
static bool fragmentUse126(Shader& sh,vector<string>& tok,size_t body){
    if(sh.out.empty())return true;
    std::map<string,int> lengths,constants;
    bool arrays=false;
    for(auto& o:sh.out){
        o.active126=0;
        if(o.length){lengths[o.name]=o.length;arrays=true;}
    }
    // Keep integer constant bindings local to their lexical block.
    struct Binding{string name;int previous;bool defined;size_t level;};
    vector<Binding> restore;
    size_t level=0;
    for(size_t j=body;j+1<tok.size();++j){
        auto& word=tok[j];
        if(arrays){
            if(word=="{"){++level;continue;}
            if(word=="}"){
                while(!restore.empty()&&restore.back().level==level){
                    auto& b=restore.back();
                    if(b.defined)constants[b.name]=b.previous;
                    else constants.erase(b.name);
                    restore.pop_back();
                }
                if(level)--level;
                continue;
            }
            if((word=="int"||word=="uint")&&j+3<tok.size()&&tok[j+1]!="("){
                auto& name=tok[j+1];auto prev=constants.find(name);
                restore.push_back({name,prev==constants.end()?0:prev->second,prev!=constants.end(),level});
                constants.erase(name);
                if(j>body&&tok[j-1]=="const"&&tok[j+2]=="="){
                    Index85 expr{tok,lengths,constants,j+3};
                    int value=expr.eval();
                    if(expr.valid&&expr.eat(";"))constants[name]=value;
                }
            }
        }
        if(j&&tok[j-1]==".")continue;
        for(auto& o:sh.out)if(o.name==word){
            if(!o.length){o.active126=1;break;}
            if(j+4<tok.size()&&tok[j+1]=="."&&tok[j+2]=="length"&&tok[j+3]=="("&&tok[j+4]==")"){
                word=std::to_string(o.length);
                for(int k=1;k<=4;++k)tok[j+k].clear();
                break;
            }
            if(tok[j+1]=="["){
                Index85 expr{tok,lengths,constants,j+2};
                int slot=expr.eval();
                if(expr.valid&&expr.eat("]")){
                    if(slot<0||slot>=o.length||slot>=8)return false;
                    o.active126|=1u<<slot;
                    break;
                }
            }
            // Dynamic indexing or array-valued expression.
            o.active126=255;
            break;
        }
    }
    sh.out.erase(std::remove_if(sh.out.begin(),sh.out.end(),[](auto& x){return !x.active126;}),sh.out.end());
    return true;
}
