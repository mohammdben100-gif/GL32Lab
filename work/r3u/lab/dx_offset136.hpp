#pragma once
// Validate offsets after overload resolution. Keep the GLSL expression for
// lowering; do not replace variable names or evaluate runtime values.
struct Offset136 {
    const vector<string>& a;
    struct Value {int count=0;int v[4]={};bool uns=false;};
    struct Saved {string name;Value previous;};
    std::map<string,Value> names;
    std::map<string,int> scalar,extent;
    vector<Saved> undo;
    vector<size_t> blocks;
    size_t cursor=0;
    bool function=false;
    static int width(const string& s){
        if(s=="int"||s=="uint")return 1;
        return s.size()==5&&(s[0]=='i'||s[0]=='u')&&s.compare(1,3,"vec")==0&&s[4]>='2'&&s[4]<='4'?s[4]-'0':0;
    }
    void bind(const string& name,const Value& val){
        if(val.count)names[name]=val;else names.erase(name);
        if(val.count==1)scalar[name]=val.v[0];else scalar.erase(name);
    }
    void pop(){
        if(blocks.empty())return;
        while(undo.size()>blocks.back()){
            auto& item=undo.back();bind(item.name,item.previous);undo.pop_back();
        }
        blocks.pop_back();
    }
    Value primary(size_t& pos,unsigned depth)const{
        if(pos>=a.size()||depth>64)return {};
        const auto& t=a[pos++];
        if(t=="("){
            auto v=parse(pos,depth+1);
            if(pos>=a.size()||a[pos++]!=")")return {};
            return v;
        }
        if(t=="-"||t=="+"||t=="~"){
            auto v=parse(pos,depth+1,7);
            for(int i=0;i<v.count;++i){
                if(t=="-")v.v[i]=int(0u-U(v.v[i]));
                if(t=="~")v.v[i]=~v.v[i];
            }
            return v;
        }
        if(int n=width(t)){
            if(pos>=a.size()||a[pos++]!="(")return {};
            Value result;result.uns=t[0]=='u';
            for(;;){
                auto arg=parse(pos,depth+1);
                if(!arg.count||pos>=a.size())return {};
                for(int k=0;k<arg.count&&result.count<n;++k)result.v[result.count++]=arg.v[k];
                if(a[pos]==")"){++pos;break;}
                if(a[pos++]!=","||result.count==n)return {};
            }
            if(result.count==1)while(result.count<n)result.v[result.count++]=result.v[0];
            return result.count==n?result:Value{};
        }
        auto found=names.find(t);
        if(found!=names.end())return found->second;
        if(t.empty()||t[0]<'0'||t[0]>'9')return {};
        Index85 literal{a,extent,scalar,pos-1};int v=literal.eval(7);
        if(!literal.valid||literal.pos!=pos)return {};
        return {1,{v},t.back()=='u'||t.back()=='U'};
    }
    Value parse(size_t& pos,unsigned depth=0,int minRank=1)const{
        auto lhs=primary(pos,depth);
        while(lhs.count&&pos<a.size()){
            if(a[pos]=="."){
                if(lhs.count<2||++pos>=a.size())return {};
                auto& s=a[pos++];
                if(s.empty()||s.size()>4)return {};
                const char* group=nullptr;
                for(auto x:{"xyzw","rgba","stpq"})if(strchr(x,s.front()))group=x;
                if(!group)return {};
                Value sw;sw.uns=lhs.uns;
                for(char k:s){
                    auto p=strchr(group,k);
                    if(!p||p-group>=lhs.count)return {};
                    sw.v[sw.count++]=lhs.v[p-group];
                }
                lhs=sw;continue;
            }
            if(a[pos]=="["){
                ++pos;auto index=parse(pos,depth+1);
                if(lhs.count==1||index.count!=1||U(index.v[0])>=U(lhs.count)||pos>=a.size()||a[pos++]!="]")return {};
                lhs.v[0]=lhs.v[index.v[0]];lhs.count=1;continue;
            }
            auto& op=a[pos];int rank=Index85::rank(op);
            if(rank<minRank)break;
            ++pos;auto rhs=parse(pos,depth+1,rank+1);
            bool shift=op=="<<"||op==">>";
            if(!rhs.count||(!shift&&lhs.uns!=rhs.uns))return {};
            if(rhs.count>1&&lhs.count!=rhs.count){
                if(lhs.count!=1||shift)return {};
                while(lhs.count<rhs.count)lhs.v[lhs.count++]=lhs.v[0];
            }
            for(int j=0;j<lhs.count;++j)
                if(!Index85::apply(op,lhs.v[j],rhs.v[rhs.count==1?0:j],lhs.uns))return {};
        }
        return lhs;
    }
    void through(size_t call){
        // Token positions advance monotonically through helpers and main.
        for(;cursor<call;++cursor){
            size_t j=cursor;auto& t=a[j];
            if(t=="("&&blocks.empty()&&j>=2&&Expressions67::identifier(a[j-1])&&
               (a[j-2]=="void"||utype(a[j-2]))){
                blocks.push_back(undo.size());function=true;continue;
            }
            if(t=="{"){
                if(!function)blocks.push_back(undo.size());
                function=false;continue;
            }
            if(t=="}"||(function&&t==";")){pop();function=false;continue;}
            if(j+2>=a.size()||!Expressions67::identifier(a[j+1])||a[j+2]=="(")continue;
            int n=width(t);
            if(!n&&!utype(t))continue;
            auto& name=a[j+1];
            auto old=names.find(name);
            Value value;
            if(n&&j&&a[j-1]=="const"&&a[j+2]=="="){
                size_t p=j+3;value=parse(p);
                if(value.count!=n||value.uns!=(t[0]=='u')||p>=a.size()||(a[p]!=";"&&a[p]!=","))value={};
            }
            if(!value.count&&old==names.end())continue;
            if(!blocks.empty())undo.push_back({name,old==names.end()?Value{}:old->second});
            bind(name,value);
        }
    }
    bool valid(size_t call,size_t start,size_t end,int n){
        through(call);
        auto result=parse(start);
        if(start!=end||result.uns||result.count!=n)return false;
        for(int k=0;k<n;++k)if(result.v[k]<-8||result.v[k]>7)return false;
        return true;
    }
};
