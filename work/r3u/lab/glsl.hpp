#pragma once
namespace gpu {
static bool matrixType(const string& t){
    return (t.size()==4||t.size()==6)&&t.compare(0,3,"mat")==0&&t[3]>='2'&&t[3]<='4'&&
        (t.size()==4||(t[4]=='x'&&t[5]>='2'&&t[5]<='4'));
}
static string htype(const string& t){
    if(matrixType(t))return string("float")+t.back()+"x"+t[3];
    for(string p:{"vec","ivec","uvec","bvec"}){
        if(t.size()==p.size()+1&&t.find(p)==0&&t.back()>='2'&&t.back()<='4')
            return string(p=="vec"?"float":p=="uvec"?"uint":p=="bvec"?"bool":"int")+t.back();
    }
    return t;
}
static int components(const string& t){
    if(matrixType(t))return (t[3]-'0')*(t.back()-'0');
    return !t.empty()&&t.back()>='2'&&t.back()<='4'&&t!="sampler2D"?t.back()-'0':1;
}
static E utype(const string& t){
    static const std::map<string,E> types={
        {"sampler1DArray",GL_SAMPLER_1D_ARRAY},
        {"sampler1DShadow",GL_SAMPLER_1D_SHADOW},{"sampler2DShadow",GL_SAMPLER_2D_SHADOW},
        {"sampler2DRectShadow",GL_SAMPLER_2D_RECT_SHADOW},{"samplerCubeShadow",GL_SAMPLER_CUBE_SHADOW},
        {"sampler1DArrayShadow",GL_SAMPLER_1D_ARRAY_SHADOW},{"sampler2DArrayShadow",GL_SAMPLER_2D_ARRAY_SHADOW},
        {"isamplerCube",GL_INT_SAMPLER_CUBE},{"usamplerCube",GL_UNSIGNED_INT_SAMPLER_CUBE},
        {"sampler2DRect",GL_SAMPLER_2D_RECT},{"isampler2DRect",GL_INT_SAMPLER_2D_RECT},{"usampler2DRect",GL_UNSIGNED_INT_SAMPLER_2D_RECT},
        {"isampler1D",GL_INT_SAMPLER_1D},{"usampler1D",GL_UNSIGNED_INT_SAMPLER_1D},
        {"isampler1DArray",GL_INT_SAMPLER_1D_ARRAY},{"usampler1DArray",GL_UNSIGNED_INT_SAMPLER_1D_ARRAY},
        {"isampler2DArray",GL_INT_SAMPLER_2D_ARRAY},{"usampler2DArray",GL_UNSIGNED_INT_SAMPLER_2D_ARRAY},
        {"isampler3D",GL_INT_SAMPLER_3D},{"usampler3D",GL_UNSIGNED_INT_SAMPLER_3D},
        {"float",GL_FLOAT},{"vec2",GL_FLOAT_VEC2},{"vec3",GL_FLOAT_VEC3},{"vec4",GL_FLOAT_VEC4},
        {"int",GL_INT},{"ivec2",GL_INT_VEC2},{"ivec3",GL_INT_VEC3},{"ivec4",GL_INT_VEC4},
        {"uint",GL_UNSIGNED_INT},{"uvec2",GL_UNSIGNED_INT_VEC2},{"uvec3",GL_UNSIGNED_INT_VEC3},{"uvec4",GL_UNSIGNED_INT_VEC4},
        {"bool",GL_BOOL},{"bvec2",GL_BOOL_VEC2},{"bvec3",GL_BOOL_VEC3},{"bvec4",GL_BOOL_VEC4},
        {"mat2",GL_FLOAT_MAT2},{"mat3",GL_FLOAT_MAT3},{"mat4",GL_FLOAT_MAT4},
        {"mat2x3",GL_FLOAT_MAT2x3},{"mat2x4",GL_FLOAT_MAT2x4},{"mat3x2",GL_FLOAT_MAT3x2},
        {"mat3x4",GL_FLOAT_MAT3x4},{"mat4x2",GL_FLOAT_MAT4x2},{"mat4x3",GL_FLOAT_MAT4x3},
        {"samplerCube",GL_SAMPLER_CUBE},{"sampler2DArray",GL_SAMPLER_2D_ARRAY},{"sampler1D",GL_SAMPLER_1D},{"sampler3D",GL_SAMPLER_3D},
        {"isampler2DMS",GL_INT_SAMPLER_2D_MULTISAMPLE},{"isampler2DMSArray",GL_INT_SAMPLER_2D_MULTISAMPLE_ARRAY},
        {"isampler2D",GL_INT_SAMPLER_2D},{"usampler2D",GL_UNSIGNED_INT_SAMPLER_2D},
        {"usampler2DMS",GL_UNSIGNED_INT_SAMPLER_2D_MULTISAMPLE},{"usampler2DMSArray",GL_UNSIGNED_INT_SAMPLER_2D_MULTISAMPLE_ARRAY},
        {"sampler2DMS",GL_SAMPLER_2D_MULTISAMPLE},{"sampler2DMSArray",GL_SAMPLER_2D_MULTISAMPLE_ARRAY},{"isamplerBuffer",GL_INT_SAMPLER_BUFFER},{"samplerBuffer",GL_SAMPLER_BUFFER},{"usamplerBuffer",GL_UNSIGNED_INT_SAMPLER_BUFFER},{"sampler2D",GL_SAMPLER_2D}};
    auto it=types.find(t);return it!=types.end()?it->second:0;
}
static bool bufferSampler65(const string& t){return t=="isamplerBuffer"||t=="samplerBuffer"||t=="usamplerBuffer";}
static bool textureSampler(const string& t){return !bufferSampler65(t)&&(t.find("sampler")==0||t.find("sampler")==1)&&utype(t);}
static string sampledType(const string& t){return t[0]=='i'?"int4":t[0]=='u'?"uint4":"float4";}
static bool ordinarySampler(const string& t){return textureSampler(t)&&t.find("MS")==string::npos;}
static bool integerSampler67(const string& t){return t=="isampler2D"||t=="usampler2D";}
static bool twoDSampler67(const string& t){return t=="sampler2D"||integerSampler67(t);}
static bool preprocess(const string& s,string& dst,string& log,bool& compat,bool coreTest=false,int* sourceVersion=nullptr){
    std::istringstream stream(s);string line,src;int ver=0;bool block=false;
    while(std::getline(stream,line)){
        string clean;
        for(size_t i=0;i<line.size();i++){
            if(block){if(line.compare(i,2,"*/")==0){i++;block=false;}continue;}
            if(line.compare(i,2,"//")==0)break;
            if(line.compare(i,2,"/*")==0){clean+=' ';block=true;i++;continue;}
            clean+=line[i];
        }
        auto j=clean.find_first_not_of(" \t\r");if(j==string::npos){src+="\n";continue;}
        if(!ver){
            if(clean[j]!='#'){log="Expected #version 150";return false;}
            std::istringstream words(clean.substr(j+1));string word,profile;
            words>>word>>ver>>profile;
            if(word!="version"||(ver!=150&&ver!=140&&ver!=130&&ver!=120&&ver!=110)||(!profile.empty()&&(ver!=150||(profile!="core"&&profile!="compatibility")))){
                log="Supported versions: 110, 120, 130, 140, 150 core or compatibility";return false;
            }
            string extra;if(words>>extra){log="unexpected version tokens";return false;}
            if(sourceVersion)*sourceVersion=ver;
            compat=ver<140||profile=="compatibility";
            if(coreTest&&profile=="compatibility"){log="Compatibility shader in Core test";return false;}
            if(ver==150)src+=compat?"#define GL_compatibility_profile 1\n":"#define GL_core_profile 1\n";
            src+="#define __VERSION__ "+std::to_string(ver)+"\n";continue;
        }
        if(clean[j]=='#'){
            std::istringstream words(clean.substr(j+1));string directive;words>>directive;
            static const std::unordered_set<string> directives={"define","undef","if","ifdef","ifndef","elif","else","endif","error","line"};
            if(!directives.count(directive)){log="Unsupported preprocessor directive "+directive;return false;}
        }
        src+=clean+"\n";
    }
    if(block||!ver){log="Unterminated comment or missing version";return false;}
    Ptr<Blob> result,err;
    HRESULT hr=D3DPreprocess(src.data(),src.size(),"shader",nullptr,nullptr,&result,&err);
    if(FAILED(hr)||!result){log=err?string((char*)err->GetBufferPointer()):"GLSL preprocessing failed";return false;}
    if(result->GetBufferSize()>2097152){log="Expanded shader exceeds limit";return false;}
    std::istringstream lines(string((char*)result->GetBufferPointer(),result->GetBufferSize()));
    while(std::getline(lines,line)){
        if(line.find_first_not_of(" \t")!=string::npos&&line[line.find_first_not_of(" \t")]=='#')continue;
        dst+=line+"\n";
    }
    dst.erase(std::remove(dst.begin(),dst.end(),'\0'),dst.end());return true;
}
static string builtin(string s){
    static const std::map<string,string> remap={{"inverse","g32lab_inv"},{"mix","lab_mix"},{"lessThan","lab_lt"},{"lessThanEqual","lab_le"},{"greaterThan","lab_gt"},{"greaterThanEqual","lab_ge"},
      {"notEqual","lab_ne"},{"equal","lab_eq"},{"not","lab_not"},{"matrixCompMult","lab_component"},{"outerProduct","lab_outer"},{"fract","frac"},{"roundEven","lab_even"},
      {"inversesqrt","rsqrt"},{"dFdx","lab_dx"},{"fwidth","lab_width"},{"dFdy","lab_dy"},{"mod","lab_mod"},{"gl_FragCoord","lab_coord"},
      {"gl_FrontFacing","lab_front"},{"gl_FragDepth","lab_depth"},{"gl_Position","lab_pos"},
      {"gl_InstanceID","int(lab_inst)"},{"gl_VertexID","int(lab_id)"}};
    auto it=remap.find(s);return it==remap.end()?htype(s):it->second;
}
// Rewrite matrix products after grouping parenthesized expressions. Avoid changing ordinary vector products.
static bool products(vector<string>& a){
    std::unordered_set<string> matrices,vectors;
    for(size_t i=0;i+1<a.size();i++){
        if(a[i+1]=="(")continue;
        if(matrixType(a[i]))matrices.insert(a[i+1]);
        else if(a[i].compare(0,3,"vec")==0)vectors.insert(a[i+1]);
    }
    if(matrices.empty())return true;
    auto id=[](const string& s){return !s.empty()&&(isalpha((unsigned char)s[0])||s[0]=='_');};
    auto kind=[&](size_t lo,size_t hi){
        bool mat=false,vec=false;
        for(size_t j=lo;j<hi;j++){
            mat|=matrices.count(a[j])||matrixType(a[j]);vec|=vectors.count(a[j])||a[j].compare(0,3,"vec")==0;
        }
        return vec?1:mat?2:0;
    };
    int edits=0;
    for(size_t i=1;i+1<a.size();i++)if(a[i]=="*"){
        size_t l=i-1,r=i+1;
        if(a[l]=="]"){
            int depth=1;
            while(l&&depth){--l;depth+=int(a[l]=="]")-int(a[l]=="[");}
            if(depth||!l)return false;
            --l;
        }
        if(a[l]==")"){
            int depth=1;
            while(l&&depth){--l;depth+=int(a[l]==")")-int(a[l]=="(");}
            if(depth)return false;
            if(l&&id(a[l-1])&&a[l-1]!="return")--l;
        }
        while(l>=2&&a[l-1]==".")l-=2;
        if(id(a[r])&&r+1<a.size()&&a[r+1]=="(")++r;
        if(a[r]=="("){
            int depth=1;while(++r<a.size()&&depth){depth+=int(a[r]=="(")-int(a[r]==")");}
            if(depth)return false;--r;
        }
        while(r+2<a.size()&&a[r+1]==".")r+=2;
        int x=kind(l,i),y=kind(i+1,r+1);
        if(!((x==2&&y)||(y==2&&x)))continue;
        if(++edits>256)return false;
        a[i]=",";a.insert(a.begin()+r+1,")");a.insert(a.begin()+l,{"mul","("});i=l;
    }
    return true;
}
static string decorate(const vector<Input>& vars,string prefix,string field){
    string src;
    for(size_t j=0;j<vars.size();j++){
        auto& x=vars[j];int w=components(x.type);
        string expr=x.expression77.empty()?x.name:x.expression77;
        if(x.type[0]=='i'||x.type[0]=='u')expr="asfloat("+expr+")";
        if(w<4){expr="float4("+expr;for(int k=w;k<4;k++)expr+=",0";expr+=")";}
        src+=prefix+field+(j?std::to_string(j):"")+"="+expr+";";
    }
    if(vars.empty())src+=prefix+field+"=0;";return src;
}
}
