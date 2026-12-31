// Resolve opaque arguments before GLSL expression validation. SM4 binds
// each sampler texture pair by name. A specialization removes only opaque
// parameters, leaving ordinary arguments and their evaluation in the call.
namespace helper95 {
using Tokens=vector<string>;
using Bindings=std::map<string,string>;
struct Range {size_t lo,hi;};
struct Parameter {Range range;string name,type;bool opaque;int count;};
struct Function {
    size_t first,body,last;
    string name;
    vector<Parameter> params;
    bool opaque=false;
    Tokens lowered;
    std::unordered_set<string> emitted;
};
struct Lowering {
    const Tokens& a;
    string& error;
    vector<size_t> mate;
    std::map<size_t,Function> functions;
    std::map<string,vector<size_t>> overloads;
    Bindings uniforms;
    std::map<string,int> extent,constants;
    std::map<string,Tokens> elements;
    std::unordered_set<string> used,types;
    std::map<Tokens,string> names;
    size_t total=0;
    bool fail(const char* why){error=why;return false;}
    static bool opaque(const string& type){return textureSampler(type)||bufferSampler65(type);}
    bool isType(const string& s)const{return utype(s)||types.count(s)||s=="void"||s=="bool";}
    vector<Range> args(size_t open)const{
        vector<Range> result;
        auto last=mate[open];
        size_t begin=open+1;
        if(begin==last)return result;
        for(size_t j=begin;j<last;++j){
            if(mate[j]>j){j=mate[j];continue;}
            if(a[j]==","){result.push_back({begin,j});begin=j+1;}
        }
        result.push_back({begin,last});
        return result;
    }
    bool scan(){
        bool needed=false;
        for(size_t j=1;j<a.size();++j)
            if(opaque(a[j])&&(a[j-1]=="("||a[j-1]==","||a[j-1]=="in"||a[j-1]=="out"||a[j-1]=="inout"||a[j-1]=="const")){
                needed=true;break;
            }
        if(!needed)return true;
        mate.assign(a.size(),0);
        vector<size_t> stack;
        for(size_t j=0;j<a.size();++j){
            const auto& tok=a[j];used.insert(tok);
            if(tok=="struct"&&j+1<a.size())types.insert(a[j+1]);
            if(tok=="("||tok=="{"||tok=="[")stack.push_back(j);
            if(tok==")"||tok=="}"||tok=="]"){
                if(stack.empty())return fail("unmatched closing delimiter");
                auto begin=stack.back();stack.pop_back();
                if(a[begin]!=(tok==")"?"(":tok=="]"?"[":"{"))return fail("mismatched delimiters");
                mate[begin]=j;mate[j]=begin;
            }
        }
        if(!stack.empty())return fail("unmatched opening delimiter");
        for(size_t i=0;i+2<a.size();++i){
            if(i+4<a.size()&&a[i]=="const"&&(a[i+1]=="int"||a[i+1]=="uint")&&a[i+3]=="="){
                Index85 expr{a,extent,constants,i+4};
                int n=expr.eval();
                if(expr.valid&&expr.eat(";"))constants[a[i+2]]=n;
            }
            if(a[i]=="uniform"&&opaque(a[i+1])){
                size_t j=i+2;
                while(j<a.size()&&Expressions67::identifier(a[j])){
                    const auto& name=a[j++];
                    uniforms[name]=a[i+1];
                    if(j<a.size()&&a[j]=="["){
                        Index85 expr{a,extent,constants,j+1};int n=expr.eval();
                        if(!expr.valid||!expr.eat("]")||n<1||n>4096)return fail("invalid sampler uniform length");
                        extent[name]=n;j=expr.pos;
                    }
                    if(j==a.size()||a[j]!=",")break;
                    ++j;
                }
            }
            if(mate[i]>i){i=mate[i];continue;}
            if(!isType(a[i])||!Expressions67::identifier(a[i+1])||a[i+2]!="(")continue;
            size_t body=mate[i+2]+1;
            if(body>=a.size()||(a[body]!="{"&&a[body]!=";"))continue;
            auto& fn=functions[i];fn.first=i;fn.name=a[i+1];fn.body=body;fn.last=a[body]=="{"?mate[body]:body;
            for(auto range:args(i+2)){
                size_t t=range.lo;
                bool output=false;
                for(;t<range.hi;++t){
                    if(a[t]=="out"||a[t]=="inout")output=true;
                    else if(a[t]!="in"&&a[t]!="const")break;
                }
                if(t>=range.hi)return fail("missing helper parameter type");
                if(a[t]=="void"&&range.hi==range.lo+1)continue;
                string name=t+1<range.hi?a[t+1]:string();
                bool resource=opaque(a[t]);int count=0;
                if(resource){
                    if(output)return fail("sampler parameter must be an input");
                    if(t+2<range.hi){
                        if(a[t+2]!="[")return fail("invalid sampler declarator");
                        Index85 expr{a,extent,constants,t+3};count=expr.eval();
                        if(!expr.valid||!expr.eat("]")||expr.pos!=range.hi||count<1||count>4096)
                            return fail("invalid sampler parameter length");
                    }
                    if(body!=fn.last&&!Expressions67::identifier(name))return fail("unnamed sampler parameter");
                    fn.opaque=true;
                }
                fn.params.push_back({range,name,a[t],resource,count});
            }
            if(fn.last!=body)overloads[fn.name].push_back(i);
            i=fn.last;
        }
        return true;
    }
    using Scopes=vector<Bindings>;
    string binding(const Scopes& scope,const string& id)const{
        for(auto it=scope.rbegin();it!=scope.rend();++it){
            auto b=it->find(id);if(b!=it->end())return b->second;
        }
        return uniforms.count(id)?id:string();
    }
    string argument(const Scopes& scope,Range r){
        while(r.lo<r.hi&&a[r.lo]=="("&&mate[r.lo]+1==r.hi){++r.lo;--r.hi;}
        if(r.lo>=r.hi)return {};
        auto base=binding(scope,a[r.lo]);
        if(base.empty()||r.hi==r.lo+1)return base;
        if(!extent.count(base)||a[r.lo+1]!="["||mate[r.lo+1]+1!=r.hi)return {};
        auto sizes=extent;
        for(auto& block:scope)for(auto& alias:block)
            if(extent.count(alias.second))sizes[alias.first]=extent.at(alias.second);
        Index85 expr{a,sizes,constants,r.lo+2};
        int index=expr.eval();
        if(!expr.valid||!expr.eat("]")||expr.pos!=r.hi||index<0||index>=extent.at(base)){
            fail("invalid sampler element passed to helper");return {};
        }
        string key=base+"["+std::to_string(index)+"]";
        elements.emplace(key,Tokens{base,"[",std::to_string(index),"]"});
        uniforms[key]=uniforms.at(base);
        return key;
    }
    bool call(size_t at,Scopes& scope,Tokens& dst,size_t nest){
        auto actual=args(at+1);
        Tokens key{a[at]};
        for(auto r:actual)key.push_back(argument(scope,r));
        if(!error.empty())return false;
        vector<Function*> matches;bool plain=false;
        for(auto id:overloads.at(a[at])){
            Function& f=functions.at(id);
            if(f.params.size()!=actual.size())continue;
            bool good=true;
            for(size_t k=0;k<f.params.size();++k){
                auto& p=f.params[k];auto& b=key[k+1];
                if(p.opaque!=!b.empty()||(p.opaque&&(uniforms.at(b)!=p.type||
                     (extent.count(b)?extent.at(b):0)!=p.count))){good=false;break;}
            }
            if(good){
                if(f.opaque)matches.push_back(&f);
                else plain=true;
            }
        }
        if(matches.empty()&&!plain)return fail("helper argument count or sampler type mismatch");
        string name=a[at];
        if(!matches.empty()){
            auto& specialized=names[key];
            if(specialized.empty()){
                size_t n=names.size();
                do{specialized="gxHelper95_"+std::to_string(n++);}while(!used.insert(specialized).second);
            }
            name=specialized;
            for(auto f:matches)if(f->emitted.insert(name).second){
                if(!emit(*f,key,name,nest+1))return false;
            }
        }
        dst.insert(dst.end(),{name,"("});
        bool comma=false;
        for(size_t i=0;i<actual.size();++i){
            if(!key[i+1].empty())continue;
            if(comma)dst.push_back(",");
            if(!rewrite(actual[i],scope,dst,nest+1))return false;
            comma=true;
        }
        dst.push_back(")");return true;
    }
    bool rewrite(Range r,Scopes& scopes,Tokens& dst,size_t nest){
        if(nest>96)return fail("sampler helper nesting limit");
        for(size_t i=r.lo;i<r.hi;++i){
            const string& tok=a[i];
            if(tok=="{")scopes.emplace_back();
            if(tok=="}"){
                if(scopes.size()<=1)return fail("invalid scope in sampler helper");
                scopes.pop_back();
            }
            if(i+1<r.hi&&a[i+1]=="("&&overloads.count(tok)&&i&&a[i-1]!="."){
                if(!call(i,scopes,dst,nest))return false;
                i=mate[i+1];continue;
            }
            if(i&&isType(a[i-1])&&Expressions67::identifier(tok))scopes.back()[tok]="";
            string bound=i&&a[i-1]!="."?binding(scopes,tok):string();
            auto element=elements.find(bound);
            if(element!=elements.end())dst.insert(dst.end(),element->second.begin(),element->second.end());
            else dst.push_back(bound.empty()?tok:bound);
        }
        return true;
    }
    bool emit(Function& f,const Tokens& key,const string& name,size_t nest){
        Tokens temp;
        Scopes scope(1);
        if(f.opaque){
            temp.insert(temp.end(),{a[f.first],name,"("});
            bool comma=false;
            for(size_t i=0;i<f.params.size();++i){
                auto& p=f.params[i];
                scope.back()[p.name]=key[i+1];
                if(p.opaque)continue;
                if(comma)temp.push_back(",");
                temp.insert(temp.end(),a.begin()+p.range.lo,a.begin()+p.range.hi);comma=true;
            }
            temp.push_back(")");
        }else{
            for(auto& p:f.params)if(!p.name.empty())scope.back()[p.name]="";
            temp.insert(temp.end(),a.begin()+f.first,a.begin()+f.body);
        }
        if(!rewrite({f.body,f.last+1},scope,temp,nest))return false;
        total+=temp.size();
        if(total>65536)return fail("sampler specialization exceeds shader size budget");
        f.lowered.insert(f.lowered.end(),temp.begin(),temp.end());
        return true;
    }
    bool run(Tokens& result){
        if(!scan())return false;
        if(functions.empty())return true;
        for(auto& item:functions){
            auto& f=item.second;
            if(!f.opaque&&f.last!=f.body&&!emit(f,{},f.name,0))return false;
        }
        Tokens code;size_t next=0;
        for(auto& item:functions){
            auto& f=item.second;
            code.insert(code.end(),a.begin()+next,a.begin()+f.first);
            if(f.last==f.body&&!f.opaque)code.insert(code.end(),a.begin()+f.first,a.begin()+f.last+1);
            else code.insert(code.end(),f.lowered.begin(),f.lowered.end());
            next=f.last+1;
        }
        code.insert(code.end(),a.begin()+next,a.end());
        result.swap(code);return true;
    }
    Lowering(const Tokens& tokens,string& log):a(tokens),error(log){}
};
}
static bool specialize95(vector<string>& a,string& error){
    return helper95::Lowering(a,error).run(a);
}
