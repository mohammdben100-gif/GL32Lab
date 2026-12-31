#pragma once
// GLSL 1.50 opaque arrays require integral constant subscripts. Resolve them
// before overload validation. Only statically used elements need physical slots.
struct Index85 {
    const vector<string>& tok;
    const std::map<string,int>& extent;
    const std::map<string,int>& symbols;
    size_t pos;
    bool valid=true;
    bool eat(const char* t){if(pos<tok.size()&&tok[pos]==t){++pos;return true;}return false;}
    static int rank(const string& op){
        return op=="|"?1:op=="^"?2:op=="&"?3:op=="<<"||op==">>"?4:
               op=="+"||op=="-"?5:op=="*"||op=="/"||op=="%"?6:0;
    }
    static bool apply(const string& op,int& v,int r,bool uns){
        if(op=="+")v=int(U(v)+U(r));else if(op=="-")v=int(U(v)-U(r));
        else if(op=="*")v=int(U(v)*U(r));
        else if(op=="/"||op=="%"){
            if(!r)return false;
            if(uns)v=int(op=="/"?U(v)/U(r):U(v)%U(r));
            else v=int(op=="/"?int64_t(v)/r:int64_t(v)%r);
        }else if(op=="|")v|=r;else if(op=="^")v^=r;else if(op=="&")v&=r;
        else if(U(r)>=32)return false;
        else if(op=="<<")v=int(U(v)<<r);
        else if(op==">>")v=uns?int(U(v)>>r):v>>r;
        else return false;
        return true;
    }
    int eval(int min=1,int nest=0){
        if(!valid||pos>=tok.size()||nest>96){valid=false;return 0;}
        int v=0;string term=tok[pos++];
        if(term=="("||((term=="int"||term=="uint")&&eat("("))){
            v=eval(1,nest+1);if(!eat(")"))valid=false;
        }else if(term=="-"||term=="+"||term=="~"){
            v=eval(7,nest+1);if(term=="-")v=int(0u-U(v));if(term=="~")v=~v;
        }else if(auto i=extent.find(term);i!=extent.end()){
            if(!eat(".")||!eat("length")||!eat("(")||!eat(")"))valid=false;
            v=i->second;
        }else if(auto it=symbols.find(term);it!=symbols.end())v=it->second;
        else{
            if(!term.empty()&&(term.back()=='u'||term.back()=='U'))term.pop_back();
            char* end=nullptr;auto n=strtoull(term.c_str(),&end,0);
            if(!end||term.empty()||*end||n>0xffffffffull)valid=false;
            v=int(U(n));
        }
        while(valid&&pos<tok.size()){
            auto op=tok[pos];int prec=rank(op);if(prec<min)break;
            ++pos;int r=eval(prec+1,nest+1);
            if(!valid||!apply(op,v,r,false)){valid=false;return 0;}
        }
        return v;
    }
};
static bool samplerArrays85(vector<string>& tokens,Shader& sh,string& error){
    auto reject=[&](const string& msg){error=msg;return false;};
    struct Decl {size_t start,end;string type;vector<string> names;};
    vector<Decl> decl;
    std::map<string,int> sizes,constants;
    std::map<string,std::map<int,string>> used;
    bool candidate=false;
    for(size_t j=0;j+3<tokens.size();++j)
        if(tokens[j]=="uniform"&&(textureSampler(tokens[j+1])||bufferSampler65(tokens[j+1]))&&
           (tokens[j+3]=="["||tokens[j+3]==",")){candidate=true;break;}
    if(!candidate)return true;
    std::unordered_set<string> identifiers(tokens.begin(),tokens.end());
    for(size_t j=0;j+3<tokens.size();++j){
        if(tokens[j]=="const"&&(tokens[j+1]=="int"||tokens[j+1]=="uint")&&tokens[j+3]=="="){
            Index85 x{tokens,sizes,constants,j+4};int n=x.eval();
            if(x.valid&&x.eat(";"))constants[tokens[j+2]]=n;
        }
        if(tokens[j]!="uniform"||(!textureSampler(tokens[j+1])&&!bufferSampler65(tokens[j+1])))continue;
        Decl d{j,0,tokens[j+1],{}};size_t k=j+2;
        for(;;){
            if(k+1>=tokens.size()||!Expressions67::identifier(tokens[k]))return reject("invalid sampler declaration");
            string name=tokens[k++];int count=0;
            if(tokens[k]=="["){
                Index85 x{tokens,sizes,constants,k+1};count=x.eval();
                if(!x.valid||!x.eat("]")||count<1||count>4096)return reject("invalid sampler extent");
                k=x.pos;sizes[name]=count;
            }
            if(!sh.declared85.emplace(name,std::make_pair(d.type,count)).second)return reject("duplicate sampler uniform");
            d.names.push_back(name);
            if(k>=tokens.size())return reject("missing sampler terminator");
            if(tokens[k]==";")break;
            if(tokens[k++]!=",")return reject("invalid sampler declarator");
        }
        d.end=k+1;decl.push_back(std::move(d));j=k;
    }
    if(sizes.empty())return true;
    // Record references separately, so declaration order and reflection remain stable.
    struct Use {size_t end;string value;};
    std::map<size_t,Use> uses;
    for(size_t j=0,d=0;j<tokens.size();){
        if(d<decl.size()&&j==decl[d].start){j=decl[d++].end;continue;}
        const auto& name=tokens[j];auto i=sizes.find(name);
        if(i==sizes.end()||(j&&tokens[j-1]==".")){++j;continue;}
        Index85 x{tokens,sizes,constants,j+1};
        if(x.eat(".")){
            if(!x.eat("length")||!x.eat("(")||!x.eat(")"))return reject("invalid sampler array member");
            uses.emplace(j,Use{x.pos,std::to_string(i->second)});j=x.pos;continue;
        }
        if(!x.eat("["))return reject("sampler array requires a subscript");
        int index=x.eval();
        if(!x.valid||!x.eat("]")||index<0||index>=i->second)return reject("sampler index must be an in-range integral constant expression");
        auto& ref=used[name][index];
        if(ref.empty()){
            ref="gx85_"+std::to_string(index)+"_"+name;
            while(!identifiers.insert(ref).second)ref+="x";
            sh.elements85.emplace(ref,Shader::Sampler85{name,index,i->second});
        }
        uses.emplace(j,Use{x.pos,ref});j=x.pos;
    }
    vector<string> lowered;lowered.reserve(tokens.size());
    for(size_t j=0,d=0;j<tokens.size();){
        if(d<decl.size()&&j==decl[d].start){
            const auto& e=decl[d++];
            for(auto& key:e.names){
                if(!sizes.count(key))lowered.insert(lowered.end(),{"uniform",e.type,key,";"});
                else for(auto& ref:used[key])lowered.insert(lowered.end(),{"uniform",e.type,ref.second,";"});
            }
            j=e.end;
        }else if(auto i=uses.find(j);i!=uses.end()){lowered.push_back(i->second.value);j=i->second.end;}
        else lowered.push_back(std::move(tokens[j++]));
    }
    tokens.swap(lowered);return true;
}
