#pragma once
namespace gpu {
// GLSL 1.50 chapter 5. Work on the source token stream while constructors,
// swizzles and literal suffixes still describe GLSL types. A zero kind means
// unknown (including ambiguous names shadowed with a different type).
struct Expressions67 {
    struct Type {
        char kind=0;
        unsigned width=1;
        bool array=false;
        bool integer()const{return kind=='i'||kind=='u';}
        bool scalarBool()const{return kind=='b'&&width==1&&!array;}
        bool same(Type t)const{return kind==t.kind&&width==t.width&&array==t.array;}
    };
    vector<string>& a;
    std::map<string,Type> names;
    std::map<size_t,vector<string>> before,after;
    size_t pos=0;
    string error;
    explicit Expressions67(vector<string>& tokens):a(tokens){}
    static Type simple(const string& t){
        if(t=="int"||t=="uint"||t=="float"||t=="bool")return {t.front()};
        if((t.size()==4||t.size()==5)&&t.back()>='2'&&t.back()<='4'&&utype(t)&&!matrixType(t))
            return {t.size()==4?'f':t.front(),unsigned(t.back()-'0')};
        return {};
    }
    static bool identifier(const string& s){
        return !s.empty()&&(s.front()=='_'||isalpha((unsigned char)s.front()));
    }
    void declare(const string& name,Type t){
        auto found=names.emplace(name,t);
        if(!found.second&&!found.first->second.same(t))found.first->second={};
    }
    void declarations(){
        for(auto n:{"gl_VertexID","gl_InstanceID","gl_PrimitiveID","gl_PrimitiveIDIn","gl_Layer"})declare(n,{'i'});
        for(size_t j=1;j<a.size();++j){
            Type t=simple(a[j-1]);
            if(!t.kind||!identifier(a[j]))continue;
            t.array=j+1<a.size()&&a[j+1]=="[";
            declare(a[j],t);
            if(j+1<a.size()&&a[j+1]=="(")continue;
            // Additional declarators. A comma inside an initializer or
            // constructor belongs to that expression, not the declaration.
            int d=0;
            for(size_t k=j+1;k+1<a.size();++k){
                if(a[k]==";"||a[k]=="{"||a[k]=="}")break;
                if(a[k]=="("||a[k]=="[")++d;
                if((a[k]==")"||a[k]=="]")&&--d<0)break;
                if(!d&&a[k]==","){
                    if(!identifier(a[k+1])||utype(a[k+1])||a[k+1]=="in"||a[k+1]=="out"||a[k+1]=="inout"||a[k+1]=="const")break;
                    t.array=k+2<a.size()&&a[k+2]=="[";declare(a[k+1],t);
                }
            }
        }
    }
    Type atom(const string& t)const{
        if(t=="true"||t=="false")return {'b'};
        if(!t.empty()&&(isdigit((unsigned char)t.front())||t.front()=='.')){
            if(t.back()=='u'||t.back()=='U')return {'u'};
            if(t.size()>2&&t[0]=='0'&&(t[1]=='x'||t[1]=='X'))return {'i'};
            return {t.find_first_of(".eEfF")==string::npos?'i':'f'};
        }
        auto it=names.find(t);return it==names.end()?Type{}:it->second;
    }
    static int precedence(const string& t){
        if(t=="*"||t=="/"||t=="%")return 13;
        if(t=="+"||t=="-")return 12;
        if(t=="<<"||t==">>")return 11;
        if(t=="<"||t==">"||t=="<="||t==">=")return 10;
        if(t=="=="||t=="!=")return 9;
        if(t=="&")return 8;
        if(t=="^")return 7;
        if(t=="|")return 6;
        if(t=="&&")return 5;
        if(t=="^^")return 4;
        if(t=="||")return 3;
        if(t=="?")return 2;
        if(t=="="||t=="+="||t=="-="||t=="*="||t=="/="||t=="%="||
           t=="<<="||t==">>="||t=="&="||t=="|="||t=="^=")return 1;
        return 0;
    }
    bool take(const string& token){if(pos==a.size()||a[pos]!=token)return false;++pos;return true;}
    Type primary(unsigned depth){
        const auto& t=a[pos++];
        if(t=="!"||t=="~"||t=="-"||t=="+"||t=="++"||t=="--"){
            auto value=expr(14,depth+1);
            if(t=="~"&&value.kind&&!value.integer())error="integer operand required for ~";
            return value;
        }
        Type v=atom(t);
        if(t=="("){
            do{v=expr(1,depth+1);}while(take(","));
            if(!take(")"))return {};
        }else if(identifier(t)&&take("(")){
            if(!take(")")){
                do{expr(1,depth+1);}while(take(","));
                if(!take(")"))return {};
            }
            if(simple(t).kind)v=simple(t);
            if(t=="any"||t=="all")v={'b'};
        }
        while(pos<a.size()){
            if(take("[")){
                expr(1,depth+1);if(!take("]"))return {};
                if(v.array)v.array=false;
                else v.width=1;
            }else if(take(".")){
                if(pos==a.size())return {};
                const string& member=a[pos++];
                if(v.width<=1||member.size()>4||member.find_first_not_of("xyzwrgbastpq")!=string::npos)v={};
                else v.width=unsigned(member.size());
            }else if(!take("++")&&!take("--"))break;
        }
        return v;
    }
    Type expr(int minimum,unsigned depth){
        if(pos==a.size()||!error.empty())return {};
        if(depth>160){error="expression nesting limit";return {};}
        size_t start=pos;
        Type lhs=primary(depth);
        while(pos<a.size()&&error.empty()){
            int rank=precedence(a[pos]);if(rank<minimum)break;
            size_t opIndex=pos++;
            string op=a[opIndex];
            if(op=="?"){
                Type yes=expr(1,depth+1);
                if(!take(":"))return {};
                Type no=expr(1,depth+1);
                lhs=yes.same(no)?yes:Type{};continue;
            }
            Type rhs=expr(rank+(rank!=1),depth+1);
            if(!error.empty()||pos==opIndex+1)return {};
            if(rank==1)op.pop_back();
            bool known=lhs.kind&&rhs.kind&&!lhs.array&&!rhs.array;
            bool shift=op=="<<"||op==">>";
            if(shift||op=="&"||op=="|"||op=="^"||op=="%"){
                if((lhs.kind&&!lhs.integer())||(rhs.kind&&!rhs.integer()))error="integer operands required for "+op;
                else if(known&&!shift&&lhs.kind!=rhs.kind)error="signedness mismatch for "+op;
                else if(known&&rhs.width!=1&&lhs.width!=rhs.width&&(shift||rank==1||lhs.width!=1))
                    error="incompatible vector widths for "+op;
                if(!shift&&rank!=1&&known)lhs.width=std::max(lhs.width,rhs.width);
            }else if(rank==9){
                if(known&&(lhs.width!=rhs.width||(lhs.kind!=rhs.kind&&
                   (lhs.kind=='b'||rhs.kind=='b'||(lhs.integer()&&rhs.integer())))))error="incompatible equality operands";
                // HLSL == and != produce one Boolean per lane. The GLSL
                // operators reduce all lanes, unlike equal()/notEqual().
                if(known&&lhs.width>1){
                    before[start].insert(before[start].begin(),{op=="=="?"all":"any","("});
                    after[pos-1].push_back(")");
                }
                lhs={'b'};
            }else if(rank==4){
                if((lhs.kind&&!lhs.scalarBool())||(rhs.kind&&!rhs.scalarBool()))error="scalar booleans required for ^^";
                // Both operands are evaluated. Isolate each complete subtree
                // since HLSL != binds more tightly than logical AND.
                before[start].insert(before[start].begin(),{"(","("});
                after[opIndex-1].push_back(")");
                a[opIndex]="!=";
                before[opIndex+1].insert(before[opIndex+1].begin(),"(");
                after[pos-1].insert(after[pos-1].end(),{")",")"});
                lhs={'b'};
            }else if(rank==10||rank==5||rank==3)lhs={'b'};
            else if(rank>1){
                if(!known)lhs={};
                else{
                    lhs.width=std::max(lhs.width,rhs.width);
                    if(rhs.kind=='f')lhs.kind='f';
                }
            }
        }
        return lhs;
    }
    bool run(){
        bool active=false;
        for(const auto& t:a)if(t=="switch"||t=="=="||t=="!="||t=="~"||t=="^^"||
            t=="%"||t=="%="||t=="<<"||t==">>"||t=="<<="||t==">>="||
            t=="&"||t=="|"||t=="^"||t=="&="||t=="|="||t=="^="){active=true;break;}
        if(!active)return true;
        declarations();
        vector<bool> blocks;
        bool pendingSwitch=false;
        while(pos<a.size()&&error.empty()){
            const auto& t=a[pos];
            if(t=="switch")pendingSwitch=true;
            if(t=="{"){blocks.push_back(pendingSwitch);pendingSwitch=false;}
            if(t=="}"&&!blocks.empty()){
                // FXC requires the last case to terminate explicitly.
                if(blocks.back()&&pos&&a[pos-1]!="{"&&a[pos-1]!=":"&&!(pos>=2&&a[pos-2]=="break"))
                    before[pos]={"break",";"};
                blocks.pop_back();
            }
            if(t=="return"||t=="case"||t=="if"||t=="while"||t=="for"||t=="switch"||
               t=="else"||t=="do"||t=="void"||t=="const"||t=="in"||t=="out"||t=="uniform"||
               (utype(t)&&pos+1<a.size()&&identifier(a[pos+1]))){++pos;continue;}
            if(identifier(t)||isdigit((unsigned char)t.front())||t=="("||t=="~"||t=="!"||t=="-"||t=="+"||t==".")
                expr(1,0);
            else ++pos;
        }
        if(!error.empty())return false;
        if(before.empty()&&after.empty())return true;
        vector<string> lowered;lowered.reserve(a.size());
        for(size_t i=0;i<a.size();++i){
            auto pre=before.find(i),post=after.find(i);
            if(pre!=before.end())lowered.insert(lowered.end(),pre->second.begin(),pre->second.end());
            lowered.push_back(std::move(a[i]));
            if(post!=after.end())lowered.insert(lowered.end(),post->second.begin(),post->second.end());
        }
        a.swap(lowered);
        return true;
    }
};
}
