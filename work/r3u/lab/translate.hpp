#pragma once
#include <cctype>
#include <sstream>
#include "gpu_math.hpp"
bool expandIntelGLSL(const std::string&,std::string&,std::string&);
namespace glsl {
using std::string;
struct Field64{
 string type,name;int offset=0,location=-1;
 int count=1,stride=0,columns=1,rows=1;bool rowMajor=false;
 bool matches(const string& label)const{return name==label||(stride&&name+"[0]"==label);}
};
struct Block64{
 string name;bool vs=false,fs=false;int bytes=0;GLuint binding=0,id=0;GLintptr start=0;unsigned stamp=0;
 std::vector<Field64> fields;std::vector<GLuint> active;
};
struct Copy64{string input;int width=0,location=-1;};
struct Meta64{
 bool usesID=false;GLint vertexSlot=-1;
 bool geometry=false;
 std::vector<Block64> blocks;
 std::vector<string> capture;
 std::unordered_map<string,Copy64> copies;
 GLenum mode=GL_INTERLEAVED_ATTRIBS;
 std::unordered_map<string,int> samplers,inputs,outputs;
 std::unordered_map<string,GLenum> integerSampler;
};
struct Result{ string code,error; bool converted=false; std::vector<string> outputs{}; Meta64 meta{}; };
struct Token{string val;int line;size_t a,b;};
#include "extent65.hpp"
static bool ident(char ch){return ch=='_'||std::isalpha((unsigned char)ch);}
static string sourceLine64(const string& s,int line){
 size_t i=0;while(line-->1){auto e=s.find('\n',i);if(e==string::npos)return {};i=e+1;}
 return s.substr(i,std::min<size_t>(512,s.find('\n',i)-i));}
static Result lower(const string& src, GLenum stage,bool inst,int maxDraw,int minorVersion){
    auto fail=[&](int line,const string& why){
        return Result{"#version 120\n#error GL32Lab_unsupported\n","GL32Lab line "+std::to_string(line)+": "+why+"\nOriginal: "+sourceLine64(src,line)+"\nGenerated: #error GL32Lab_unsupported",true};
    };
    // Keep positions intact when stripping comments. A directive inside a comment is inert.
    string in=src;
    for(size_t p=0;p+1<in.size();++p){
        if(in[p]!='/')continue;
        bool block=in[p+1]=='*';
        if(!block && in[p+1]!='/')continue;
        auto end=block?in.find("*/",p+2):in.find('\n',p+2);
        if(end==string::npos)end=in.size();else if(block)end+=2;
        while(p<end){if(in[p]!='\n')in[p]=' ';++p;}
        if(p)--p;
    }
    size_t start=in.find_first_not_of(" \t\n\r");
    if(start==string::npos||in[start]!='#')return {src,{},false};
    size_t end=in.find('\n',start);
    std::istringstream dir(in.substr(start+1,end-start-1));
    string kind,profile,extra; int version=0;
    dir>>kind>>version>>profile>>extra;
    if(kind!="version" || version<=120)return {src,{},false};
    if((!profile.empty()&&version<150)||(version!=130&&version!=140&&version!=150) || (!profile.empty()&&profile!="core"&&profile!="compatibility")||!extra.empty())
        return fail(1,"only desktop GLSL 130/140/150 subset or native GLSL <=120");
    if(stage!=GL_VERTEX_SHADER&&stage!=GL_FRAGMENT_SHADER)return fail(1,"unsupported shader stage");
    if(end==string::npos||src.find('\0')!=string::npos)return fail(1,"invalid source");
    bool vs=stage==GL_VERTEX_SHADER;
    if(in.find('#',end)!=string::npos||in.find("__VERSION__",end)!=string::npos||in.find("_profile",end)!=string::npos){
        string parsed,why;
        if(!expandIntelGLSL(src,parsed,why))return fail(1,why);
        in=std::move(parsed);
    }else std::fill(in.begin()+start,in.begin()+end,' ');
    std::vector<Token> t;
    int line=1;
    for(size_t p=0;p<in.size();){
        char ch=in[p]; if(ch=='\n')++line;
        if(std::isspace((unsigned char)ch)){++p;continue;}
        if(ch=='#')return fail(line,"extra preprocessor directives outside subset");
        if(ch=='\\')return fail(line,"line continuation outside subset");
        size_t a=p++;
        if(ident(ch)){while(p<in.size()&&(ident(in[p])||std::isdigit((unsigned char)in[p])))++p;}
        t.push_back({in.substr(a,p-a),line,a,p});
    }
    bool id=false,det=false,inv=false,even=false,roundOp=false,truncOp=false;
    for(size_t j=0;j<t.size();++j){
        if(t[j].val=="precision"){
            if(j+3>=t.size()||(t[j+1].val!="highp"&&t[j+1].val!="mediump"&&t[j+1].val!="lowp")||
               (t[j+2].val!="float"&&t[j+2].val!="int"&&t[j+2].val.find("sampler")!=0)||t[j+3].val!=";")
                return fail(t[j].line,"invalid precision statement");
            for(int k=0;k<4;++k)t[j+k].val.clear();
            j+=3;
        }else if(t[j].val=="highp"||t[j].val=="mediump"||t[j].val=="lowp")t[j].val.clear();
    }
    for(auto& token:t)if(token.val.empty())std::fill(in.begin()+token.a,in.begin()+token.b,' ');
    t.erase(std::remove_if(t.begin(),t.end(),[](const Token& x){return x.val.empty();}),t.end());
    std::unordered_map<string,string> matrices,vars;
    std::unordered_set<string> helpers;
    for(size_t j=0;j+1<t.size();j++){
        string v=t[j].val,n=t[j+1].val;if(!ident(n[0]))continue;
        if(v.size()==6&&v.substr(0,3)=="mat"&&v[4]=='x'&&v[3]>='2'&&v[3]<='4'&&v[5]>='2'&&v[5]<='4')matrices[n]=v;
        if(v=="vec2"||v=="vec3"||v=="vec4")vars[n]=v;
    }
    Meta64 meta;
    string prefix64;
#include "blocks64.inc"
#include "lower64.inc"
    std::vector<string> colors;
    std::vector<string> affineNames;
    std::unordered_map<string,size_t> outputIDs;
    bool builtinColor=false,builtinData=false;
    std::unordered_map<string,string> samplers,arrays;
    std::unordered_map<string,std::unordered_map<string,string>> blockIO;
    const std::unordered_set<string> unsupported={"layout","flat","noperspective","uint","uvec2","uvec3","uvec4","gl_VertexID","gl_PrimitiveID","gl_ClipDistance","gl_InstanceIDARB","gl_Vertex","attribute","varying","textureLod","textureGrad","textureSize","texelFetch","isnan","isinf","switch","precise"};
    const std::unordered_set<string> types={"float","vec2","vec3","vec4","mat2","mat3","mat4"};
    int braces=0,parentheses=0;
    for(size_t j=0;j<t.size();++j){
        auto& tok=t[j];auto& s=tok.val;
        if(blockIO.count(s)&&j+2<t.size()&&t[j+1].val=="."){
            auto& fields=blockIO.at(s);
            auto found=fields.find(t[j+2].val);
            if(found==fields.end())return fail(tok.line,"unknown interface field");
            s=found->second;t[j+1].val.clear();t[j+2].val.clear();j+=2;continue;
        }
        if(arrays.count(s)&&j+4<t.size()&&t[j+1].val=="."&&t[j+2].val=="length"&&t[j+3].val=="("&&t[j+4].val==")"){
            s=arrays.at(s);for(int i=1;i<=4;i++)t[j+i].val.clear();j+=4;continue;
        }
        if(s=="gl_FragColor"||s=="gl_FragData"){
            if(vs)return fail(tok.line,"fragment output in vertex shader");
            if(s=="gl_FragColor")builtinColor=true;else builtinData=true;
        }
        if(s=="gl_VertexID"){
            if(!vs)return fail(tok.line,"gl_VertexID requires vertex shader");
            if(!meta.usesID)prefix64+="attribute float g32lab_vertex_index;\n";
            meta.usesID=true;s="int(g32lab_vertex_index)";continue;
        }
        if(s=="smooth") {s.clear();continue;}
        if(s=="noperspective"){
            if(braces||parentheses||j+4>=t.size()||t[j+1].val!=(vs?"out":"in")||t[j+4].val!=";")
                return fail(tok.line,"expected a stage varying after noperspective");
            string type=t[j+2].val,name=t[j+3].val;
            if((type!="float"&&type!="vec2"&&type!="vec3"&&type!="vec4")||!ident(name[0])||
               name.find("gl_")==0||name.find("g32lab_")==0)return fail(tok.line,"invalid noperspective declaration");
            affineNames.push_back(name);
            s=type+" "+name+"; varying "+type+" g32lab_linear_"+name+";";
            for(int n=1;n<=4;++n)t[j+n].val.clear();
            j+=4;continue;
        }
        if(unsupported.count(s)||(s.find("g32lab_")==0&&s.find("g32lab_fetch_")!=0&&s.find("g32lab_sample_")!=0) || s.find("usampler")==0 || s.find("isampler")==0)
            return fail(tok.line,"unsupported token "+s);
        if(s=="{")++braces;
        if(s=="}")--braces;
        if(s=="(")++parentheses;
        if(s==")")--parentheses;
        if(braces<0||parentheses<0)return fail(tok.line,"unbalanced delimiters");
        if(s=="uniform"){
            if(j+3>=t.size())return fail(tok.line,"truncated uniform");
            const auto& u=t[j+1].val;const auto& name=t[j+2].val;
            if(t[j+3].val=="["){
                size_t e=j+4;
                int length=Extent65(t,e).evaluate(e);
                if(length<=0||e+1>=t.size()||t[e].val!="]"||t[e+1].val!=";"||u.find("sampler")==0)
                    return fail(tok.line,"uniform array with constant numeric length required");
                arrays[name]=std::to_string(length);
                t[j+4].val=arrays[name];
                for(size_t l=j+5;l<e;l++)t[l].val.clear();
            }else if(t[j+3].val!=";")return fail(tok.line,"uniform block outside Intel path");
            if(u=="sampler1D"||u=="sampler2D"||u=="sampler3D"||u=="samplerCube")samplers[name]="texture"+u.substr(7);
        }
        if(s=="in"||s=="out"){
            if(parentheses&&!braces)continue;
            if(!braces&&!parentheses&&j+2<t.size()&&t[j+2].val=="{"&&s==(vs?"out":"in")&&version==150){
                string block=t[j+1].val,signature;
                if(!ident(block[0]))return fail(tok.line,"interface name");
                std::vector<std::pair<string,string>> fields;size_t e=j+3;
                while(e<t.size()&&t[e].val!="}"){
                    if(t[e].val=="smooth")++e;
                    if(e+2>=t.size()||!types.count(t[e].val)||!ident(t[e+1].val[0])||t[e+2].val!=";")return fail(tok.line,"simple floating interface fields required");
                    fields.emplace_back(t[e].val,t[e+1].val);
                    signature+="_"+t[e].val+"_"+t[e+1].val;
                    e+=3;
                }
                if(fields.empty()||e+2>=t.size()||!ident(t[e+1].val[0])||t[e+2].val!=";")return fail(tok.line,"named interface instance required");
                string alias=t[e+1].val,decl;
                if(blockIO.count(alias))return fail(tok.line,"duplicate interface instance");
                auto& names=blockIO[alias];
                for(auto& field:fields){
                    if(names.count(field.second))return fail(tok.line,"duplicate interface field");
                    string n="g32lab_io_"+block+signature+"_"+std::to_string(names.size());
                    if(n.size()>128)return fail(tok.line,"interface signature too long for Intel");
                    names[field.second]=n;
                    decl+="varying "+field.first+" "+n+";";
                }
                s=std::move(decl);
                for(size_t i=j+1;i<=e+2;i++)t[i].val.clear();
                j=e+2;continue;
            }
            if(!vs&&s=="out"&&!braces&&!parentheses&&j+3<t.size()&&integralColors.count(t[j+2].val)){
                auto name=t[j+2].val;
                if(colors.size()>=size_t(maxDraw)||outputIDs.count(name)||!ident(name[0])||name.find("gl_")==0)return fail(tok.line,"bad integer output");
                outputIDs[name]=colors.size();colors.push_back(name);s.clear();j+=3;continue;
            }
            if(braces||parentheses||j+3>=t.size()||t[j+3].val!=";"||!types.count(t[j+1].val)||!ident(t[j+2].val[0]))
                return fail(tok.line,"expected a single global floating point interface variable");
            if(!vs&&s=="out"){
                auto output=t[j+2].val;
                if(t[j+1].val!="vec4"||colors.size()>=size_t(maxDraw)||outputIDs.count(output)||output.find("gl_")==0)
                    return fail(tok.line,"invalid or unsupported fragment output");
                outputIDs[output]=colors.size();colors.push_back(output);
                for(unsigned k=0;k<4;k++)t[j+k].val.clear();
                j+=3;continue;
            }
            s=vs&&s=="in"?"attribute":"varying";
        } else if(s=="gl_InstanceID"){
            if(!vs||!inst)return fail(tok.line,"ARB_draw_instanced required on the vertex stage");
            s="gl_InstanceIDARB";id=true;
        } else if(s=="roundEven"||s=="determinant"||s=="inverse"||s=="texture"||s=="textureProj"||s=="round"||s=="trunc"){
            if(j+1>=t.size()||t[j+1].val!="(" || (j && (types.count(t[j-1].val)||t[j-1].val==".")))
                return fail(tok.line,"cannot resolve user overload");
            if(s=="texture"||s=="textureProj"){
                if(j+3>=t.size()||!samplers.count(t[j+2].val)||t[j+3].val!=",")
                    return fail(tok.line,"direct floating sampler required");
                bool project=s=="textureProj";
                s=samplers.at(t[j+2].val);
                if(project){
                    if(s=="textureCube")return fail(tok.line,"projective cube sampling");
                    s+="Proj";
                }
            }else if(s=="roundEven"){even=true;s="g32lab_even";}
            else if(s=="round"){roundOp=true;s="g32lab_round";}
            else if(s=="trunc"){truncOp=true;s="g32lab_trunc";}
            else if(s=="inverse"){inv=true;s="g32lab_inv";}
            else {det=true;s="g32lab_det";}
        }
    }
#include "math65.inc"
    if((builtinColor&&builtinData)||((builtinColor||builtinData)&&!colors.empty()))return fail(line,"mixed fragment outputs");
    if(braces||parentheses)return fail(line,"unbalanced delimiters");
    // Intel 2057 mis-types CxR * vecC as vecC. Keep the actual uniform
    // and its reflection intact and evaluate the weighted columns on the GPU.
    for(size_t i=0;i+2<t.size();i++){
        auto it=matrices.find(t[i].val);if(it==matrices.end()||t[i+1].val!="*")continue;
        string type=it->second;string vectorType=string("vec")+type[3];
        size_t end=i+2;
        if(t[end].val==vectorType&&end+1<t.size()&&t[end+1].val=="("){
            int depth=0;
            do{if(++end>=t.size())return fail(t[i].line,"unterminated vector");depth+=int(t[end].val=="(")-int(t[end].val==")");}while(depth>0);
        }else if(!vars.count(t[end].val)||vars[t[end].val]!=vectorType)continue;
        if(end+1<t.size()&&(t[end+1].val=="."||t[end+1].val=="["))continue;
        helpers.insert(type);t[i].val="g32lab_mul_"+type+"("+t[i].val;
        t[i+1].val=",";t[end].val+=")";i=end;
    }
    string out=minorVersion?"#version 120\n":"#version 110\n";
    if(id)out+="#extension GL_ARB_draw_instanced : require\n";
    for(auto& t:helpers){
        out+=string("vec")+t[5]+" g32lab_mul_"+t+"("+t+" m, vec"+t[3]+" v){return ";
        for(int j=0;j<t[3]-'0';j++)out+=string(j?"+":"")+"m["+std::to_string(j)+"]*v["+std::to_string(j)+"]";
        out+=";}\n";
    }
    if(inv||det)out+=shader_math::definitions(false,inv,det);
    if(even)out+="float g32lab_even(float x){float a=floor(x);float b=x-a;if(b<0.5)return a;if(b>0.5)return a+1.0;return a+mod(a,2.0);}\n";
    if(even)for(int n=2;n<=4;n++){
        string v="vec"+std::to_string(n);out+=v+" g32lab_even("+v+" x){return "+v+"(";
        for(int i=0;i<n;i++)out+=string(i?",":"")+"g32lab_even(x["+std::to_string(i)+"])";
        out+=");}\n";
    }
    if(roundOp||truncOp)for(string v:{"float","vec2","vec3","vec4"}){
        if(roundOp)out+=v+" g32lab_round("+v+" x){return sign(x)*floor(abs(x)+0.5);}\n";
        if(truncOp)out+=v+" g32lab_trunc("+v+" x){return sign(x)*floor(abs(x));}\n";
    }
    if(!affineNames.empty()){
        // A smooth varying carrying value*W divided by the smooth interpolation
        // of W recovers a screen-linear value. The Intel 2057 ICD faults
        // on gl_FragCoord plus gl_FragData in this path. Derive reciprocal W
        // from the linked varying and reject other combinations we cannot run.
        if(!vs)for(size_t j=0;j<t.size();++j)if(t[j].val=="gl_FragCoord"){
            if(j+2>=t.size()||t[j+1].val!="."||t[j+2].val!="w")
                return fail(t[j].line,"unsupported gl_FragCoord with noperspective");
            t[j].val="(1.0/g32lab_clip_w)";
            t[j+1].val.clear();t[j+2].val.clear();
        }
        out+="varying float g32lab_clip_w;\n";
        string action=vs?"g32lab_clip_w=gl_Position.w;":"";
        for(auto& name:affineNames){
            if(vs)action+="g32lab_linear_"+name+"="+name+"*gl_Position.w;";
            else action+=name+"=g32lab_linear_"+name+"/g32lab_clip_w;";
        }
        bool found=false;
        for(size_t m=0;m+4<t.size();++m){
            if(t[m].val!="void"||t[m+1].val!="main"||t[m+2].val!="(")continue;
            size_t j=m+3;
            if(t[j].val=="void")++j;
            if(j+1>=t.size()||t[j].val!=")"||t[j+1].val!="{")continue;
            ++j;
            if(!vs)t[j].val+='\n'+action;
            int depth=1;
            for(++j;j<t.size();++j){
                if(t[j].val=="{")++depth;
                if(t[j].val=="}"&&!--depth){if(vs)t[j].val=action+"}";found=true;break;}
                if(vs&&t[j].val=="return"&&j+1<t.size()&&t[j+1].val==";"){
                    // Preserve the enclosing condition's evaluation. A final
                    // void return is redundant, and the 2057 compiler can
                    // drop the entire draw when fed this control-flow edge.
                    if(depth!=1||j+2>=t.size()||t[j+2].val!="}")
                        return fail(t[j].line,"nonterminal return with noperspective");
                    t[j].val="{}";t[++j].val.clear();
                }
            }
            break;
        }
        if(!found)return fail(line,"noperspective requires a complete main");
    }
    out+=prefix64;out+="#line 1\n";
    size_t pos=0;
    for(size_t j=0;j<t.size();++j){
        auto& x=t[j];out.append(in,pos,x.a-pos);
        if(!integralColors.empty()&&x.val=="main"&&j&&t[j-1].val=="void")out+="g32lab_main_int";
        else if(outputIDs.count(x.val)&&!integralColors.count(x.val)){
            if(j&&(types.count(t[j-1].val)||t[j-1].val=="."))return fail(x.line,"shadowed fragment output");
            out+="gl_FragData["+std::to_string(outputIDs.at(x.val))+"]";
        } else out+=x.val;
        pos=x.b;
    }
    out.append(in,pos,string::npos);
    if(!integralColors.empty()){
        out+="\nvoid main(){g32lab_main_int();";
        for(auto& label:colors)if(integralColors.count(label)){
            const bool sign=integralColors[label];
            out+="gl_FragData["+std::to_string(outputIDs.at(label))+"]=clamp(vec4("+label+")"+(sign?"+128.0":"")+",0.0,255.0)/255.0;";
        }
        out+="}\n";
    }
    return {out,{},true,std::move(colors),std::move(meta)};
}
}
