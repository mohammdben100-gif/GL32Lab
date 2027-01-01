#pragma once
// Included in gpu after glsl.hpp. A GLSL matCxR is a floatRxC in HLSL.
// D3D subscripting selects a row. Select the GLSL column explicitly, also
// for lvalues. FL10 compilers can reject indirect writes to a matrix.
static bool columns156(vector<string>& a,string& helpers){
    bool needed=false;
    for(auto& t:a)if(matrixType(t)){needed=true;break;}
    if(!needed)return true;
    struct Binding{string type;bool array=false;};
    using Scope=std::unordered_map<string,Binding>;
    vector<Scope> scopes(1);
    std::unordered_set<string> emitted;
    auto bracket=[&](size_t i){
        int depth=1;
        while(++i<a.size()){
            if(a[i]=="[")++depth;
            if(a[i]=="]"&&!--depth)break;
        }
        return i;
    };
    auto lane=[](int r,int c){return "_m"+std::to_string(r)+std::to_string(c);};
    int paren=0;bool formal=false;
    for(size_t i=0;i+1<a.size();i++){
        const auto& token=a[i];
        if(token=="("){
            if(scopes.size()==1&&!paren&&i>=2&&(utype(a[i-2])||a[i-2]=="void")){
                formal=true;scopes.emplace_back();
            }
            ++paren;continue;
        }
        if(token==")"){--paren;continue;}
        if(token=="{"){
            if(formal)formal=false;
            else scopes.emplace_back();
            continue;
        }
        if(token=="}"||(token==";"&&formal&&!paren)){
            if(scopes.size()<=1)return false;
            formal=false;scopes.pop_back();continue;
        }
        if((matrixType(token)||utype(token)||token=="bool")&&a[i+1]!="("&&i+2<a.size()&&a[i+2]!="("){
            // A non-matrix declaration can shadow an outer matrix.
            scopes.back()[a[i+1]]={matrixType(token)?token:"",a[i+2]=="["};
            ++i;continue;
        }
        if(a[i+1]!="["||(i&&a[i-1]=="."))continue;
        Binding b;
        for(auto s=scopes.rbegin();s!=scopes.rend();++s){
            auto it=s->find(token);
            if(it!=s->end()){b=it->second;break;}
        }
        if(b.type.empty())continue;
        size_t left=i+1;
        if(b.array){
            left=bracket(left)+1;
            if(left>=a.size()||a[left]!="[")continue;
        }
        size_t right=bracket(left);
        if(right>=a.size()||right==left+1)return false;
        int cols=b.type[3]-'0',rows=b.type.back()-'0';
        auto column=[&](int x){
            string name;
            for(int y=0;y<rows;y++)name+=lane(y,x);
            return name;
        };
        size_t last=right;
        bool scalar=last+1<a.size()&&a[last+1]=="[";
        if(scalar){
            last=bracket(last+1);
            if(last>=a.size()||last==right+2)return false;
        }
        auto literal=[&](size_t l,size_t h){
            if(h!=l+2||a[l+1].size()!=1||a[l+1][0]<'0'||a[l+1][0]>'9')return -1;
            return a[l+1][0]-'0';
        };
        const int x=literal(left,right),y=scalar?literal(right+1,last):-1;
        if(x>=cols||y>=rows)return false;
        if(x>=0&&(!scalar||y>=0)){
            a[left]=".";a[left+1]=scalar?lane(y,x):column(x);
            a.erase(a.begin()+left+2,a.begin()+last+1);
            i=left+1;continue;
        }
        const string op=last+1<a.size()?a[last+1]:"";
        bool write=op=="="||op=="+="||op=="-="||op=="*="||op=="/=";
        string suffix=std::to_string(cols)+std::to_string(rows);
        string name="lab_column156_"+suffix;
        if(write)name+=string(scalar?"_cell_":"_set_")+std::to_string(int(op[0]));
        string mat=htype(b.type),vec="float"+std::to_string(rows);
        // A helper evaluates the subscript and the RHS once. Every emitted
        // branch addresses a fixed lane. No CPU matrix conversion is needed.
        if(emitted.insert(name).second){
            if(!write){
                helpers+=vec+" "+name+"("+mat+" v,int x){";
                for(int col=0;col<cols;col++){
                    if(col+1<cols)helpers+="if(x=="+std::to_string(col)+")";
                    helpers+="return v."+column(col)+";";
                }
            }else{
                helpers+="void "+name+"(inout "+mat+" v,int x,"+(scalar?"int y,float":vec)+" value){";
                for(int col=0;col<cols;col++){
                    helpers+="if(x=="+std::to_string(col)+"){";
                    if(scalar){
                        for(int row=0;row<rows;row++)
                            helpers+="if(y=="+std::to_string(row)+")v."+lane(row,col)+op+"value;";
                    }else helpers+="v."+column(col)+op+"value;";
                    helpers+="}";
                }
            }
            helpers+="}\n";
        }
        if(write){
            // Standalone assignment. Reject a nested assignment instead of
            // accidentally treating an expression as a statement.
            size_t end=last+2;int d=0;
            for(;end<a.size();++end){
                if(a[end]=="("||a[end]=="[")++d;
                if(a[end]==")"||a[end]=="]")--d;
                if(d<0||(!d&&a[end]==","))return false;
                if(!d&&a[end]==";")break;
            }
            if(end>=a.size())return false;
            a[left]=",";
            if(scalar){a[right]=",";a.erase(a.begin()+right+1);--last;--end;}
            a[last]=",";
            a.erase(a.begin()+last+1);
            a.insert(a.begin()+end-1,")");
        }else{
            a[left]=",";a[right]=")";
        }
        a.insert(a.begin()+i,{name,"("});
        ++i;++paren;
        if(a.size()>65536)return false;
    }
    return true;
}
