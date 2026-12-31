// Resolve overloads in the target compiler with type-specific declarations.
// An out parameter is essential for modf and each argument evaluates once.
{
 static const std::unordered_map<string,string> unary={
 {"sinh","float a=abs(x);if(a<0.01)return x*(1.0+x*x/6.0);return sign(x)*(exp(a-0.69314718056)-0.5*exp(-a));"},
 {"cosh","float a=abs(x);return exp(a-0.69314718056)+0.5*exp(-a);"},
 {"tanh","float a=abs(x);if(a<0.01)return x*(1.0-x*x/3.0);float e=exp(-2.0*a);return sign(x)*(1.0-e)/(1.0+e);"},
 {"asinh","float a=abs(x);if(a<0.01)return x*(1.0-x*x/6.0);if(a>1.0e15)return sign(x)*(log(a)+0.69314718056);return sign(x)*log(a+sqrt(1.0+a*a));"},
 {"acosh","if(x>1.0e15)return log(x)+0.69314718056;return log(x+sqrt((x-1.0)*(x+1.0)));"},
 {"atanh","if(abs(x)<0.01)return x*(1.0+x*x/3.0);return 0.5*log((1.0+x)/(1.0-x));"}
 };
 std::unordered_set<string> used;
 for(size_t j=0;j+1<t.size();++j){
    string name=t[j].val;
    if(t[j+1].val!="("||(!unary.count(name)&&name!="modf"))continue;
    if(j&&(types.count(t[j-1].val)||t[j-1].val=="."))return fail(t[j].line,"conflicting overload "+name);
    auto fn="g32lab_math_"+name;t[j].val=fn;
    if(!used.insert(name).second)continue;
    if(name!="modf")prefix64+="float "+fn+"(float x){"+unary.at(name)+"}\n";
    for(int n=name=="modf"?1:2;n<=4;++n){
        string ty=n==1?"float":"vec"+std::to_string(n);
        prefix64+=ty+" "+fn+"("+ty+" x";
        if(name=="modf")prefix64+=",out "+ty+" w){w=sign(x)*floor(abs(x));return x-w;}\n";
        else{
            prefix64+="){return "+ty+"(";
            for(int i=0;i<n;++i)prefix64+=string(i?",":"")+fn+"(x["+std::to_string(i)+"])";
            prefix64+=");}\n";
        }
    }
 }
}
