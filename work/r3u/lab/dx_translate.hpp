#pragma once
#include "glsl.hpp"
#include "dx_project74.hpp"
#include "dx_image70.hpp"
#include "dx_shape71.hpp"
#include "dx_shadow72.hpp"
#include "dx_layout67.hpp"
#include "dx_expression67.hpp"
#include "dx_overload72.hpp"
#include "dx_sampler67.hpp"
#include "dx_shader62.hpp"
#include "dx_aggregate77.hpp"
#include "gpu_math.hpp"
namespace gpu {
#include "dx_columns156.hpp"
#include "dx_cube161.hpp"
#include "dx_arrays85.hpp"
static int gsVertices(E shape){
    return shape==GL_POINTS?1:shape==GL_LINES?2:shape==GL_LINES_ADJACENCY?4:
           shape==GL_TRIANGLES_ADJACENCY?6:3;
}
// A GLSL main can exit inside a loop. Run the same output conversions at
// each exit, including the paths using sample masks or multiple targets.
static string stageReturns(string code,const string& epilogue){
    const string marker="lab_main_exit";
    size_t at=0;
    while((at=code.find(marker,at))!=string::npos){
        code.replace(at,marker.size(),"{"+epilogue+"}");
        at+=epilogue.size()+2;
    }
    return code;
}
#include "dx_helper95.hpp"
#include "dx_frag126.hpp"
#include "dx_offset136.hpp"
static bool parse(Shader& out){
    auto src=out.src;auto type=out.type;bool del=out.deleted;out=Shader{};out.deleted=del;out.type=type;out.src=std::move(src);
    auto bad=[&](string s,int line=__builtin_LINE()){
        if(traceOn65)site125("glsl-reject",__FILE__,"parse",line,int(type),0);
        out.log="GL32Lab D3D11 subset: "+s;return false;
    };
    vector<string> words;
    // D3DPreprocess separates adjacent ^ tokens. Preserve the GLSL lexeme
    // through macro expansion without accepting whitespace-separated ^ ^.
    string protectedSource,xorToken;
    bool logicalXor=out.src.find("^^")!=string::npos;
    if(logicalXor){
        xorToken="lab_logical_xor67";
        for(size_t suffix=1;out.src.find(xorToken)!=string::npos;++suffix)
            xorToken="lab_logical_xor67_"+std::to_string(suffix);
        for(size_t i=0;i<out.src.size();++i){
            if(out.src.compare(i,2,"^^")==0){protectedSource+=" "+xorToken+" ";++i;}
            else protectedSource+=out.src[i];
        }
    }
    int version100=0;bool compat=false;string s;if(!preprocess(logicalXor?protectedSource:out.src,s,out.log,compat,c->testProfile==1,&version100))return false;
    auto ident=[](char v){return v=='_'||isalpha((unsigned char)v);};
    for(size_t i=0;i<s.size();){
        size_t b=i;char ch=s[i++];
        if(isspace((unsigned char)ch))continue;
        if(ch=='/'&&i<s.size()&&s[i]=='/'){while(i<s.size()&&s[i]!='\n')++i;continue;}
        if(ch=='/'&&i<s.size()&&s[i]=='*'){auto z=s.find("*/",i+1);if(z==string::npos)return bad("comment");i=z+2;continue;}
        if(ident(ch)){while(i<s.size()&&(ident(s[i])||isdigit((unsigned char)s[i])))++i;}
        else if(ch=='0'&&i<s.size()&&(s[i]=='x'||s[i]=='X')){
            size_t start=++i;while(i<s.size()&&isxdigit((unsigned char)s[i]))++i;
            if(i==start||i-start>8)return bad("invalid hexadecimal literal");
            if(i<s.size()&&(s[i]=='u'||s[i]=='U'))++i;
        }else if(i<s.size()&&((ch=='<'&&s[i]=='<')||(ch=='>'&&s[i]=='>'))){
            ++i;if(i<s.size()&&s[i]=='=')++i;
        }else if(i<s.size()&&ch=='^'&&s[i]=='^')++i;
        else if(i<s.size()&&(ch=='&'||ch=='|'||ch=='^'||ch=='%')&&s[i]=='=')++i;
        else if(isdigit((unsigned char)ch)||(ch=='.'&&i<s.size()&&isdigit((unsigned char)s[i]))){
            while(i<s.size()&&(isdigit((unsigned char)s[i])||s[i]=='.'))i++;
            if(i<s.size()&&(s[i]=='e'||s[i]=='E')){i++;if(i<s.size()&&(s[i]=='+'||s[i]=='-'))i++;while(i<s.size()&&isdigit((unsigned char)s[i]))i++;}
            if(i<s.size()&&(s[i]=='u'||s[i]=='U'||s[i]=='f'||s[i]=='F'))i++;
        }else if(i<s.size()&&(s.substr(b,2)=="++"||s.substr(b,2)=="--"||s.substr(b,2)=="&&"||s.substr(b,2)=="||"||s.substr(b,2)=="+="||s.substr(b,2)=="-="||s.substr(b,2)=="*="||s.substr(b,2)=="/="||s.substr(b,2)=="=="||s.substr(b,2)=="!="||s.substr(b,2)=="<="||s.substr(b,2)==">="))i++;
        words.push_back(s.substr(b,i-b));
        if(logicalXor&&words.back()==xorToken)words.back()="^^";
    }
    // GLSL desktop precision qualifiers do not lower arithmetic precision.
    auto precision=[](const string& n){return n=="highp"||n=="mediump"||n=="lowp";};
    vector<string> cleaned;cleaned.reserve(words.size());
    for(size_t j=0;j<words.size();++j){
        auto& n=words[j];
        if(n=="gl_MaxDrawBuffers")n="8";
        if(n=="precision"){
            if(j+3>=words.size()||!precision(words[j+1])||words[j+3]!=";"||
               (words[j+2]!="float"&&words[j+2]!="int"&&!textureSampler(words[j+2])))return bad("invalid precision declaration");
            j+=3;continue;
        }
        if(precision(n)){
            if(j+1==words.size()||!utype(words[j+1]))return bad("invalid precision qualifier");continue;
        }
        if(n=="dFdx"||n=="dFdy"||n=="fwidth"){
            if(type!=GL_FRAGMENT_SHADER)return bad("derivative outside fragment stage");
            out.derivatives=true;
        }
        if(n=="texture"||n=="texture2D"||n=="textureProj"||n=="texture2DProj"||n=="textureOffset"||n=="textureProjOffset")out.derivatives=true;
        cleaned.push_back(std::move(n));
    }
    auto& a=cleaned;size_t k=0;
    auto eat=[&](const string& v){if(k<a.size()&&a[k]==v){++k;return true;}return false;};
    auto next=[&](){return k<a.size()?a[k++]:string();};
    for(auto& tok:a)if(tok=="mat2x2"||tok=="mat3x3"||tok=="mat4x4")tok.resize(4);
    if(a.size()>65536)return bad("expression or size");
    string arrayError85;
    // Bind whole array formals before selecting physical texture slots.
    if(!specialize95(a,arrayError85))return bad(arrayError85);
    if(!samplerArrays85(a,out,arrayError85))return bad(arrayError85);
    Expressions67 expressions(a);
    if(!samplerCalls72(a,type,expressions.error))return bad(expressions.error);
    if(!expressions.run())return bad(expressions.error);
    if(!products(a))return bad("expression or size");
    auto arraySize=[&](){
        if(!eat("["))return 0;
        auto n=next();int v=0;
        if(n.empty()||n.size()>5||!eat("]"))return -1;
        for(char t:n){if(t<'0'||t>'9')return -1;v=v*10+(t-'0');}
        return v>0&&v<=4096?v:-1;
    };
    int braces=0,parens=0;
    for(auto& w:a){
        if(w.find("lab_")==0||w.find("SV_")==0||w=="register"||w=="cbuffer")return bad("reserved name");
        braces+=int(w=="{")-int(w=="}");parens+=int(w=="(")-int(w==")");
        if(braces<0||parens<0||braces>128||parens>128)return bad("bad nesting");
    }
    if(braces||parens)return bad("unbalanced delimiters");
    if(!columns156(a,out.helpers))return bad("matrix subscript or assignment");
    // Isolate GLSL-only builtins before lowering declarations and helper functions.
    for(size_t j=0;j+1<a.size();j++)if(a[j+1]=="("&&(a[j]=="atan"||matrixType(a[j]))){
        int depth=1,n=1;size_t end=j+2;
        for(;end<a.size()&&depth;end++){auto& t=a[end];depth+=int(t=="(")-int(t==")");if(depth==1&&t==",")++n;}
        if(depth)return bad("constructor");
        if(a[j]=="atan"){if(n==2)a[j]="atan2";continue;}
        string t=a[j];
        if(n==1){
            // A single matrix copies the overlapping rectangle and extends
            // it with identity entries. GLSL consumes vector lanes by column,
            // HLSL constructs a matrix by row. Evaluate the source only once.
            const int cols=t[3]-'0',rows=t.back()-'0';
            auto plain=end==j+4?expressions.atom(a[j+2]):Expressions67::Type{};
            bool fromVector=false;
            if(cols==2&&rows==2){
                // FXC treats float4 and float2x2 as equally good overload
                // matches. Separate names before the HLSL overload pass.
                auto arg=plain;
                if(end!=j+4){
                    expressions.pos=j+2;expressions.error.clear();
                    arg=expressions.expr(1,0);
                    if(expressions.pos!=end-1||!expressions.error.empty())arg={};
                }
                fromVector=arg.kind&&arg.width==4&&!arg.array;
            }
            if(plain.kind&&(plain.array||(plain.width>1&&unsigned(rows*cols)!=plain.width)))
                return bad("matrix constructor component count");
            const bool scalar=plain.kind&&plain.width==1;
            string name=(scalar?"lab_diag_":fromVector?"lab_vector_":"lab_convert_")+t;
            if(out.helpers.find(name+"(")==string::npos){
                auto emit=[&](int nc,int nr){
                    const bool matrix=nc>1;
                    string src=matrix?"float"+std::to_string(nr)+"x"+std::to_string(nc):nc==1?"float4":"float";
                    out.helpers+=htype(t)+" "+name+"("+src+" v){return "+htype(t)+"(";
                    for(int y=0;y<rows;y++)for(int x=0;x<cols;x++){
                        if(x||y)out.helpers+=",";
                        if(matrix&&x<nc&&y<nr)out.helpers+="v["+std::to_string(y)+"]["+std::to_string(x)+"]";
                        else if(nc==1)out.helpers+="v["+std::to_string(x*rows+y)+"]";
                        else if(x==y)out.helpers+=matrix?"1.0":"v";
                        else out.helpers+="0.0";
                    }
                    out.helpers+=");} ";
                };
                if(fromVector)emit(1,4);else emit(0,0);
                if(!scalar&&!fromVector){
                    for(int nc=2;nc<=4;++nc)for(int nr=2;nr<=4;++nr)emit(nc,nr);
                }
            }
            a[j]=name;
        }else{
            a[j]="transpose(float"+string(1,t[3])+"x"+string(1,t.back());
            a[end-1]="))";
        }
    }
    Offset136 offsets{a};
    auto offsetOK=[&](size_t call,int width=2){
        int d=0,commas=0;size_t last=0,j=call+1;
        for(;j<a.size();++j){
            d+=int(a[j]=="(")-int(a[j]==")");
            if(!d)break;
            if(d==1&&a[j]==","){
                if(++commas==3&&(a[call]=="textureOffset"||a[call]=="textureProjOffset"))break;
                last=j+1;
            }
        }
        if(j>=a.size()||!last||last>=j)return false;
        return offsets.valid(call,last,j,width);
    };
    auto rewriteCall=[&](size_t at,bool helper){
        if(at+3>=a.size()||a[at+1]!="(")return true;
        const string op=a[at],name=a[at+2];
        bool project=op=="textureProjLod"||op=="textureProjOffset"||op=="textureProjGradOffset";
        bool offset=op=="texelFetchOffset"||op=="textureLodOffset"||op=="textureProjLodOffset";
        if(!project&&!offset&&!helper&&op!="texture"&&op!="textureSize"&&op!="textureLod"&&op!="textureGrad"&&op!="texelFetch"&&op!="textureOffset"&&op!="textureGradOffset"&&op!="textureProj"&&op!="textureProjGrad")return true;
        auto image=std::find_if(out.uniforms.begin(),out.uniforms.end(),[&](auto& u){return u.name==name;});
        if(image==out.uniforms.end()||!textureSampler(image->type))return !offset;
        string fn;
        if(E shape=twoDSampler67(image->type)?GL_TEXTURE_2D:image->type=="samplerCube"?GL_TEXTURE_CUBE_MAP:extraTarget70(image->type)){
            if(shape==GL_TEXTURE_CUBE_MAP&&op!="texture"&&op!="textureGrad"&&op!="textureLod"&&op!="textureSize")return false;
            if(shape==GL_TEXTURE_RECTANGLE&&op.find("Lod")!=string::npos)return false;
            bool shadow=shadow72(image->type);
            if(shadow&&(op.find("texelFetch")==0||(op.find("Lod")!=string::npos&&(shape==GL_TEXTURE_CUBE_MAP||shape==GL_TEXTURE_2D_ARRAY))||
              (op.find("Proj")!=string::npos&&(shape==GL_TEXTURE_1D_ARRAY||shape==GL_TEXTURE_2D_ARRAY))))return false;
            if(op.find("Offset")!=string::npos){
                int width=shape==GL_TEXTURE_3D?3:(shape==GL_TEXTURE_2D||shape==GL_TEXTURE_2D_ARRAY||shape==GL_TEXTURE_RECTANGLE)?2:1;
                if(!offsetOK(at,width))return false;
            }
            if(op=="texture")fn="sample";
            else if(op=="texelFetch")fn="load";
            else if(op=="textureSize")fn="size";
            else if(op=="textureLod")fn="lod";
            else if(op=="textureGrad")fn="grad";
            else if(op=="texelFetchOffset")fn="fetch_offset";
            else if(op=="textureOffset")fn="offset";
            else if(op=="textureLodOffset")fn="lod_offset";
            else if(op=="textureGradOffset")fn="grad_offset";
            else if(shape==GL_TEXTURE_1D_ARRAY||shape==GL_TEXTURE_2D_ARRAY)return false;
            else if(op=="textureProj")fn="proj";
            else if(op=="textureProjGrad")fn="projgrad";
            else if(op=="textureProjLod")fn="projlod";
            else if(op=="textureProjLodOffset")fn="projlod_offset";
            else if(op=="textureProjOffset")fn="proj_offset";
            else if(op=="textureProjGradOffset")fn="projgrad_offset";
            else if(helper&&!offset&&!project)return true;
            else return false;
        }else if(!offset&&!helper)return true;
        else if(offset){
            if((image->type!="sampler2D"&&!(op=="texelFetchOffset"&&integerSampler67(image->type)))||!offsetOK(at))return false;
            fn=op=="texelFetchOffset"?"fetch_offset":op=="textureLodOffset"?"lod_offset":"projlod_offset";
        }else if(op=="textureSize")fn="size";
        else if(op=="texelFetch")fn="load";
        else if(twoDSampler67(image->type)){
            if(op=="texture")fn="sample";
            if(op=="textureProj")fn="proj";
            if(op=="textureGrad")fn="grad";
            if(op=="textureProjGrad")fn="projgrad";
            if(op=="textureLod")fn="lod";
            if(op=="textureProjLod")fn="projlod";
        }
        if(fn.empty())return true;
        if(fn=="size"&&(!ordinarySampler(image->type)||extraTarget70(image->type)==GL_TEXTURE_RECTANGLE)){if(a[at+3]!=")")return false;}
        else{if(a[at+3]!=",")return false;a[at+3].clear();}
        a[at]="lab_"+fn+"_"+name;a[at+2].clear();return true;
    };
    // System values are arguments to HLSL entry points. A helper can read
    // them through invocation-local shader state without allocating uniforms.
    auto input101=[&](string& token){
        struct Read {const char *name,*kind,*expr;E stage;};
        static constexpr Read reads[]={
            {"gl_VertexID","int","int(lab_id+lab_draw163.x)",GL_VERTEX_SHADER},
            {"gl_InstanceID","int","int(lab_inst)",GL_VERTEX_SHADER},
            {"gl_PrimitiveIDIn","int","int(lab_primitive)",GL_GEOMETRY_SHADER},
            {"gl_PrimitiveID","int","int(lab_primitive)",GL_FRAGMENT_SHADER},
            {"gl_FrontFacing","bool","lab_front",GL_FRAGMENT_SHADER},
            {"gl_PointCoord","float2","gl_PointCoord",GL_FRAGMENT_SHADER}
        };
        for(auto& r:reads)if(token==r.name){
            if(type!=r.stage)return false;
            if(token=="gl_FrontFacing")out.front=true;
            if(token=="gl_PointCoord")out.pointHelper101=true;
            if(token=="gl_PrimitiveID")out.primitiveID=true;
            string id="lab_read101_"+token,fn=id+"()";
            if(out.helperState101.find(fn)==string::npos){
                out.helperState101+="static "+string(r.kind)+" "+id+"_v;"+r.kind+" "+fn+"{return "+id+"_v;}";
                out.helperInit101+=id+"_v="+r.expr+";";
            }
            token=fn;return true;
        }
        return true;
    };
    bool tri=false,hasCoord100=false;
    auto coordinate100=[&](bool upper,bool integer){
        if(type!=GL_FRAGMENT_SHADER||version100<150||!eat(";"))return false;
        if(!hasCoord100&&out.coord)return false;
        if(hasCoord100&&(upper!=out.upper100||integer!=out.integer100))return false;
        hasCoord100=true;out.upper100=upper;out.integer100=integer;return true;
    };
    string defaultPacking="shared";bool defaultRow=false;Layout67 schema;
    struct MemberAlias {string instance,field,local;bool array;};
    vector<MemberAlias> aliases;
    while(k<a.size()&&!(k+1<a.size()&&a[k]=="void"&&a[k+1]=="main")){
        if(a[k]=="const"||(k+2<a.size()&&(utype(a[k])||a[k]=="void")&&a[k+2]=="(")){
            // HLSL global variables have external storage by default. A GLSL
            // constant must be initialized in the shader, never by the host.
            const bool globalConstant=a[k]=="const";
            if(globalConstant)out.helpers+="static ";
            int depth=0;bool begun=false;
            while(k<a.size()){
                if(!rewriteCall(k,true))return bad("invalid sampler or offset in helper");
                string w=next();depth+=int(w=="{")-int(w=="}");
                if((depth||globalConstant)&&k<a.size()&&a[k]=="("&&(w.find("vec")==0||w.find("ivec")==0||w.find("uvec")==0)&&utype(w)){
                    int level=0;bool single=true;
                    for(size_t x=k;x<a.size();++x){
                        level+=int(a[x]=="(")-int(a[x]==")");if(!level)break;
                        if(level==1&&a[x]==","){single=false;break;}
                    }
                    if(single)w="("+htype(w)+")";
                }
                if(w=="gl_FragCoord"){
                    if(type!=GL_FRAGMENT_SHADER)return bad("gl_FragCoord stage");
                    out.coord=true;w="lab_fragCoord100()";
                }else if(w=="gl_DepthRange")w="lab_depthRange97()";
                else if(w=="gl_FragDepth"){
                    if(type!=GL_FRAGMENT_SHADER)return bad("gl_FragDepth stage");
                    out.depth=true;w="lab_depth";
                }
                else if(!input101(w))return bad("built-in input stage");
                out.helpers+=builtin(w)+" ";
                begun|=depth>0;if(!depth&&((begun&&w=="}")||w==";"))break;
            }
            continue;
        }
        if(eat("struct")){
            string name=next();
            if(name.empty()||!ident(name[0])||!eat("{"))return bad("struct type");
            if(schema.types.count(name)||utype(name))return bad("struct type redefined");
            vector<Input> members;
            out.typeDeclarations+="struct "+name+"{";
            while(k<a.size()&&a[k]!="}"){
                string t=next(),field=next();int length=arraySize();
                if((!utype(t)&&!schema.types.count(t))||textureSampler(t)||bufferSampler65(t)||field.empty()||!ident(field[0])||
                   length<0||!eat(";")||std::any_of(members.begin(),members.end(),[&](auto& m){return m.name==field;}))
                    return bad("invalid structure member");
                members.push_back({t,field,-1,length});
                out.typeDeclarations+=htype(t)+" "+field+(length?"["+std::to_string(length)+"]":"")+";";
            }
            if(members.empty()||!eat("}")||!eat(";"))return bad("struct declaration");
            schema.types.emplace(name,std::move(members));out.typeDeclarations+="};\n";continue;
        }
        if(k+2<a.size()&&a[k+2]=="gl_FragCoord"){
            if(!eat("in")||!eat("vec4")||!eat("gl_FragCoord")||!coordinate100(false,false))
                return bad("invalid gl_FragCoord declaration");
            continue;
        }
        bool bare=k+2<a.size()&&a[k]=="uniform"&&a[k+2]=="{";
        if(bare||eat("layout")){
            if(!bare&&!eat("("))return bad("layout");
            if(!bare&&k<a.size()&&(a[k]=="origin_upper_left"||a[k]=="pixel_center_integer")){
                bool upper=false,integer=false;
                do {
                    if(eat("origin_upper_left"))upper=true;
                    else if(eat("pixel_center_integer"))integer=true;
                    else return bad("gl_FragCoord layout qualifier");
                }while(eat(","));
                if(!eat(")")||!eat("in")||!eat("vec4")||!eat("gl_FragCoord")||!coordinate100(upper,integer))
                    return bad("invalid gl_FragCoord layout");
                continue;
            }
            if(type==GL_GEOMETRY_SHADER&&k+1<a.size()&&(a[k]=="triangles"||a[k]=="lines"||a[k]=="points"||a[k]=="lines_adjacency"||a[k]=="triangles_adjacency")&&a[k+1]==")"){
                string shape=next();out.primitive=shape=="points"?GL_POINTS:shape=="lines"?GL_LINES:
                    shape=="lines_adjacency"?GL_LINES_ADJACENCY:shape=="triangles_adjacency"?GL_TRIANGLES_ADJACENCY:GL_TRIANGLES;
                if(tri||!eat(")")||!eat("in")||!eat(";"))return bad("geometry input layout");
                tri=true;continue;
            }
            if(type==GL_GEOMETRY_SHADER&&k<a.size()&&(a[k]=="triangle_strip"||a[k]=="line_strip"||a[k]=="points")){
                string shape=next();out.emitted=shape=="points"?GL_POINTS:shape=="line_strip"?GL_LINE_STRIP:GL_TRIANGLE_STRIP;
                if(out.limit||!eat(",")||!eat("max_vertices")||!eat("="))return bad("max_vertices");
                auto num=next();if(num.empty()||num.size()>3||num.find_first_not_of("0123456789")!=string::npos)return bad("vertex count");
                out.limit=atoi(num.c_str());
                if(out.limit<1||out.limit>256||!eat(")")||!eat("out")||!eat(";"))return bad("geometry output 1..256");
                continue;
            }
            string packing=defaultPacking;bool row=defaultRow;
            if(!bare){
                do{
                    auto token=next();
                    if(token=="row_major"||token=="column_major")row=token=="row_major";
                    else if(token=="packed"||token=="shared"||token=="std140")packing=token;
                    else return bad("uniform layout");
                }while(eat(","));
                if(!eat(")"))return bad("uniform layout");
            }
            if(!eat("uniform"))return bad("uniform layout");
            if(eat(";")){defaultPacking=packing;defaultRow=row;continue;}
            if(out.blocks.size()>=12)return bad("uniform block limit per stage");
            // Deterministic offsets are also legal for shared / packed blocks.
            Block5 block;block.packing=packing;block.name=next();
            if(block.name.empty()||!ident(block.name[0])||std::any_of(out.blocks.begin(),out.blocks.end(),[&](auto& b){return b.name==block.name;}))return bad("block name");
            if(!eat("{"))return bad("block syntax");
            while(k<a.size()&&a[k]!="}"){
                bool fieldRow=row,explicitOrder=false;
                if(eat("layout")){
                    if(!eat("("))return bad("member layout");
                    string order=next();
                    if((order!="row_major"&&order!="column_major")||!eat(")"))return bad("member layout");
                    fieldRow=order=="row_major";explicitOrder=true;
                }
                string ft=next();
                if(explicitOrder&&!matrixType(ft)&&!schema.types.count(ft))return bad("member matrix layout");
                do{
                    string name=next();int length=arraySize();
                    if(length<0||name.empty()||!ident(name[0])||std::any_of(block.roots.begin(),block.roots.end(),[&](auto& field){return field.name==name;}))return bad("uniform field name");
                    block.roots.push_back({ft,name,-1,length});block.roots.back().row=fieldRow;
                }while(eat(","));
                if(!eat(";"))return bad("std140 member");
            }
            if(!eat("}")||block.roots.empty()||!schema.place(block.roots,block.size140,row))return bad("std140 type or size");
            Layout67::reflect(block,block.roots,"",0);
            if(!eat(";")){
                block.instance=next();
                if(block.instance.empty()||!ident(block.instance[0])||!eat(";"))return bad("block instance");
            }
            out.blocks.push_back(std::move(block));
            continue;
        }
        if(k+2<a.size()&&(a[k]=="in"||a[k]=="out")&&a[k+2]=="{"){
            bool input=next()=="in",array=input&&type==GL_GEOMETRY_SHADER;
            string block=next();++k;
            auto& blocks=input?out.inputBlocks:out.outputBlocks;
            if((input&&type==GL_VERTEX_SHADER)||(!input&&type==GL_FRAGMENT_SHADER)||block.empty()||!ident(block[0])||blocks.count(block))
                return bad("stage interface block");
            vector<Input> fields;
            while(k<a.size()&&a[k]!="}"){
                bool flat=eat("flat"),linear=!flat&&eat("noperspective");if(!flat&&!linear)eat("smooth");
                auto t=next(),n=next();
                if(n.empty()||!ident(n[0])||!eat(";")||std::any_of(fields.begin(),fields.end(),[&](auto& m){return m.name==n;}))
                    return bad("interface fields must be unique");
                fields.push_back({t,n,-1,0,flat,linear});
            }
            if(fields.empty()||!eat("}"))return bad("empty interface");
            string instance;
            if(!eat(";")){
                instance=next();
                if(instance.empty()||!ident(instance[0])||(array&&(!eat("[")||!eat("]")))||!eat(";"))return bad("interface instance");
            }else if(array)return bad("geometry block array required");
            for(auto& field:fields){
                string local="lab_stage_"+std::to_string(block.size())+"_"+block+"_"+field.name;
                aliases.push_back({instance,field.name,local,array});
                blocks[block]+=(field.flat?"flat ":field.linear?"noperspective ":"")+field.type+" "+field.name+";";
                field.name=local;(input?out.in:out.out).push_back(field);out.flat|=field.flat;
            }
            continue;
        }
        bool flat=eat("flat"),linear=!flat&&eat("noperspective");if(!flat&&!linear)eat("smooth");
        string storage=next(),t=next(),n=next();if(n.empty()||!ident(n[0]))return bad("identifier");
        if(n=="gl_ClipDistance"){
            int count=arraySize();
            if(out.declClip68||flat||linear||storage!=(type==GL_FRAGMENT_SHADER?"in":"out")||
               t!="float"||count<1||count>8||!eat(";"))return bad("invalid gl_ClipDistance declaration");
            out.declClip68=count;
            continue;
        }
        if(compat&&storage=="attribute"&&type==GL_VERTEX_SHADER)storage="in";
        if(compat&&storage=="varying"&&type!=GL_GEOMETRY_SHADER)storage=type==GL_VERTEX_SHADER?"out":"in";
        for(;;){
        if(storage=="in"&&type==GL_GEOMETRY_SHADER&&(!eat("[")||!eat("]")))return bad("array input required");
        bool produced=storage=="out"&&type!=GL_FRAGMENT_SHADER;
        int len=storage=="uniform"||storage=="out"?arraySize():0;
        if(len<0||(len&&(textureSampler(t)||bufferSampler65(t))))return bad("invalid numeric uniform array");
        bool another=eat(",");
        if(!another&&!eat(";"))return bad("declaration terminator required");
        if(linear&&(storage=="uniform"||(storage=="in"&&type==GL_VERTEX_SHADER)||(storage=="out"&&type==GL_FRAGMENT_SHADER)))return bad("invalid noperspective qualifier");
        if(storage=="in")out.in.push_back({t,n,-1,0,flat,linear});
        else if(produced&&(len||matrixType(t)||schema.types.count(t))){
            if(!expandOutput77(out,schema.types,t,n,len,flat,linear))return bad("unsupported aggregate output or stage limit");
        }else if(storage=="out"){
            if(type==GL_FRAGMENT_SHADER&&(n.find("gl_")==0||flat||std::any_of(out.out.begin(),out.out.end(),[&](auto& o){return o.name==n;})))return bad("invalid fragment output declaration");
            out.out.push_back({t,n,-1,len,flat,linear});
        }
        else if(storage=="uniform"&&utype(t))out.uniforms.push_back({t,n,-1,len});
        else return bad("unsupported declaration "+t+" "+n);
        out.flat|=flat;
        if(!another)break;
        n=next();if(n.empty()||!ident(n[0]))return bad("identifier after comma");
        }
    }
    if(!eat("void")||!eat("main")||!eat("("))return bad("main required");eat("void");
    if(!eat(")")||!eat("{")||k>=a.size()||a.back()!="}")return bad("main body");
    if(type==GL_GEOMETRY_SHADER&&(!tri||!out.limit))return bad("geometry layout");
    if(type==GL_FRAGMENT_SHADER){
        bool color=std::find(a.begin(),a.end(),"gl_FragColor")!=a.end();
        bool data=std::find(a.begin(),a.end(),"gl_FragData")!=a.end();
        if(color||data){
            if(!compat||!out.out.empty()||(color&&data))return bad("exclusive compatibility fragment outputs");
            out.out.push_back({"vec4",color?"gl_FragColor":"gl_FragData",-1,data?8:0});
        }
    }
    const U maxStageOut=type==GL_FRAGMENT_SHADER?8u:type==GL_GEOMETRY_SHADER?gsOut67:maxOutputs66;
    const U maxStageIn=type==GL_FRAGMENT_SHADER?gsOut67:type==GL_GEOMETRY_SHADER?gsIn67:16u;
    if(type==GL_FRAGMENT_SHADER)for(auto& o:out.out){
        const string t=htype(o.type);
        if(!utype(o.type)||matrixType(o.type)||(t[0]!='f'&&t[0]!='i'&&t[0]!='u')||textureSampler(o.type)||bufferSampler65(o.type))
            return bad("numeric scalar or vector fragment output required");
    }
    if(type==GL_FRAGMENT_SHADER&&!fragmentUse126(out,a,k))return bad("fragment output subscript");
    if(out.out.size()>maxStageOut||out.in.size()>maxStageIn)return bad("too many stage variables");
    auto varying=[](const Input& v){return (v.flat&&utype(v.type)&&(v.type[0]=='u'||v.type[0]=='i')&&v.type!="usamplerBuffer")||v.type=="float"||v.type=="vec2"||v.type=="vec3"||v.type=="vec4";};
    if(type!=GL_VERTEX_SHADER)for(auto& v:out.in)if(!varying(v))return bad("floating point varying required");
    if(type!=GL_FRAGMENT_SHADER)for(auto& v:out.out)if(!varying(v))return bad("floating point output required");
    
    // FXC can spend seconds expanding large cbuffer arrays even when only two
    // elements are referenced. Keep the std140 offsets and the logical array.
    // Any indirect use requires the whole array, including accesses in helpers.
    if(out.helpers.empty())for(auto& b:out.blocks)for(auto& field:b.roots){
        if(!field.length||!field.children.empty()||matrixType(field.type))continue;
        for(size_t j=k;j<a.size();++j){
            if(a[j]!=field.name)continue;
            if(!b.instance.empty()&&(j<2||a[j-2]!=b.instance||a[j-1]!="."))continue;
            if(b.instance.empty()&&j&&a[j-1]==".")continue;
            if(j+3>=a.size()||a[j+1]!="["||a[j+3]!="]"||a[j+2].empty()||a[j+2].size()>5||
               a[j+2].find_first_not_of("0123456789")!=string::npos||(a[j+2].size()>1&&a[j+2][0]=='0')){
                field.accessed87.clear();break;
            }
            int idx=atoi(a[j+2].c_str());if(idx>=field.length)return bad("uniform block index out of range");
            field.accessed87[idx]="lab_const87_"+std::to_string(&b-out.blocks.data())+"_"+std::to_string(field.slot/16+idx);
        }
        if(field.accessed87.size()*2>=size_t(field.length))field.accessed87.clear();
    }
    // Lower dynamic indexing to an accessor over the packed per-program constant buffer.
    // Block arrays remain native HLSL cbuffer arrays with std140 strides.
    for(size_t j=k;j<a.size();++j){
        for(auto& field:aliases){
            if(field.instance.empty()){
                if(a[j]==field.field&&(!j||a[j-1]!="."))a[j]=field.local;
                continue;
            }
            if(a[j]!=field.instance)continue;
            size_t dot=j+1;
            if(field.array){
                if(dot>=a.size()||a[dot]!="[")continue;
                int depth=0;
                do{depth+=int(a[dot]=="[")-int(a[dot]=="]");++dot;}while(depth&&dot<a.size());
            }
            if(dot+1<a.size()&&a[dot]=="."&&a[dot+1]==field.field){
                a[j]=field.local;a[dot]=a[dot+1]="";break;
            }
        }
        for(auto& block:out.blocks){
            bool named=!block.instance.empty();
            if(named&&(a[j]!=block.instance||j+2>=a.size()||a[j+1]!="."))continue;
            if(!named&&j&&a[j-1]==".")continue;
            size_t n=named?j+2:j;
            auto field=std::find_if(block.roots.begin(),block.roots.end(),[&](auto& f){return a[n]==f.name;});
            if(field==block.roots.end()){if(named)return bad("unknown uniform block member");continue;}
            if(!field->children.empty()){
                a[j]=Layout67::getter(block,*field);
                if(field->length){
                    if(n+1>=a.size()||a[n+1]!="[")return bad("struct array subscript required");
                    size_t z=n+2;int level=1;
                    for(;z<a.size();++z){level+=int(a[z]=="[")-int(a[z]=="]");if(!level)break;}
                    if(z==a.size())return bad("unterminated subscript");
                    a[n+1]="(";a[z]=")";
                }else a[j]+="(0)";
            }else if(!field->accessed87.empty()){
                if(n+3>=a.size()||a[n+1]!="["||a[n+3]!="]")return bad("uniform block index required");
                auto found=field->accessed87.find(atoi(a[n+2].c_str()));
                if(found==field->accessed87.end())return bad("unresolved block array access");
                a[j]=found->second;a[n+1]=a[n+2]=a[n+3]="";
            }else a[j]=block.hlsl(field->name);
            if(named)a[j+1]=a[j+2]="";
            break;
        }
        for(auto& u:out.uniforms)if(u.length&&a[j]==u.name){
            if(j+4<a.size()&&a[j+1]=="."&&a[j+2]=="length"&&a[j+3]=="("&&a[j+4]==")"){
                a[j]=std::to_string(u.length);for(int l=1;l<=4;l++)a[j+l]="";break;
            }
            if(j+1>=a.size()||a[j+1]!="[")return bad("uniform array subscript required");
            int depth=1;size_t l=j+2;
            for(;l<a.size();l++){depth+=int(a[l]=="[")-int(a[l]=="]");if(!depth)break;}
            if(l==a.size())return bad("unterminated subscript");
            a[j]="lab_get_"+u.name;a[j+1]="(";a[l]=")";
        }
    }
    while(k+1<a.size()){
        if(!rewriteCall(k,false))return bad("invalid texture operation or constant offset outside [-8,7]");
        auto v=next();
        if(compat&&(v=="texture1D"||v=="texture2D"||v=="texture3D"))v="texture";
        if(compat&&v=="texture2DProj")v="textureProj";
        if(v=="#"||v=="layout"||v=="SV_Position"||v=="lab_")
            return bad("unsupported token "+v);
        if(v=="return"&&type!=GL_GEOMETRY_SHADER){
            if(!eat(";"))return bad("main returns void");
            v="lab_main_exit";
        }
        else if(v=="gl_Layer"&&type==GL_GEOMETRY_SHADER){out.layer=true;v="lab_layer";}
        else if(v=="gl_PrimitiveID"&&type!=GL_VERTEX_SHADER){out.primitiveID=true;v=type==GL_FRAGMENT_SHADER?"int(lab_primitive)":"lab_primitiveOut";}
        else if(v=="gl_DepthRange")v="lab_depthRange97()";
        else if(v=="gl_FragCoord"){
            if(type!=GL_FRAGMENT_SHADER)return bad("gl_FragCoord stage");
            out.coord=true;v="lab_fragCoord100()";
        }
        else if(v=="gl_FrontFacing"){out.front=true;v="lab_front";}
        else if(v=="gl_FragDepth"){if(type!=GL_FRAGMENT_SHADER)return bad("gl_FragDepth stage");out.depth=true;v="lab_depth";}
        else if(v=="textureGrad"||v=="textureProj"||v=="textureProjLod"||v=="textureProjGrad"||
               ((v=="texture"||v=="textureLod")&&k+1<a.size()&&std::any_of(out.uniforms.begin(),out.uniforms.end(),[&](auto& x){return x.name==a[k+1]&&twoDSampler67(x.type);}))){
            if(!eat("("))return bad("texture argument list");
            string name=next();
            if(!eat(",")||std::none_of(out.uniforms.begin(),out.uniforms.end(),[&](auto& u){return u.name==name&&twoDSampler67(u.type);}))return bad("sampler2D required");
            v=string(v=="textureLod"?"lab_lod_":v=="texture"?"lab_sample_":v=="textureGrad"?"lab_grad_":v=="textureProj"?"lab_proj_":v=="textureProjGrad"?"lab_projgrad_":"lab_projlod_")+name+"(";
        }
        else if(v=="texture"||v=="textureLod"){
            if(!eat("("))return bad("texture arguments");auto name=next();
            if(!eat(",")||std::none_of(out.uniforms.begin(),out.uniforms.end(),[&](auto& x){return x.name==name&&ordinarySampler(x.type);}))return bad("floating point texture sampler required");
            v="lab_tex_"+name+(v=="texture"?".Sample(":".SampleLevel(")+"lab_s_"+name+",lab_uv(lab_image_flag_"+name+",";
            int nest=0;size_t j=k;
            for(;j<a.size();j++){if(!nest&&(a[j]==","||a[j]==")"))break;nest+=int(a[j]=="(")-int(a[j]==")");}
            if(j==a.size())return bad("texture coordinates");a.insert(a.begin()+j,")");
        }
        else if(v=="gl_MaxClipDistances")v="8";
        else if(v=="gl_ClipDistance"){
            if(eat(".")){
                if(!out.declClip68||!eat("length")||!eat("(")||!eat(")"))return bad("clip array length");
                v=std::to_string(out.declClip68);
            }else{
                if(k+2>=a.size()||a[k]!="[")return bad("clip distance subscript required");
                bool fixed=a[k+2]=="]"&&!a[k+1].empty()&&a[k+1].find_first_not_of("0123456789")==string::npos;
                int count=out.declClip68;
                if(fixed){
                    if(a[k+1].size()>8)return bad("clip distance subscript out of bounds");
                    int index=atoi(a[k+1].c_str());
                    if(index>=(count?count:8))return bad("clip distance subscript out of bounds");
                    if(!count)count=index+1;
                }else if(!count)return bad("dynamic clip distance requires an explicit size");
                if(type==GL_FRAGMENT_SHADER)out.readsClip68=true;
                else out.clip68=std::max(out.clip68,count);
                v="lab_clip";
            }
        }
        else if(v=="gl_PointSize"&&(type==GL_VERTEX_SHADER||type==GL_GEOMETRY_SHADER)){out.pointOut79=true;v="lab_size79";}
        else if(v=="gl_Position"){v="lab_pos";}
        else if(v=="gl_InstanceID")v="int(lab_inst)";
        else if(v=="gl_VertexID")v="int(lab_id+lab_draw163.x)";
        else if(v=="gl_PrimitiveIDIn"&&type==GL_GEOMETRY_SHADER)v="int(lab_primitive)";
        else if(v=="gl_in"&&type==GL_GEOMETRY_SHADER){
            if(eat(".")){
                if(!eat("length")||!eat("(")||!eat(")"))return bad("geometry array length");
                v=std::to_string(gsVertices(out.primitive));
            }else{
                if(!eat("["))return bad("gl_in index");
                int depth=1;size_t j=k;
                while(j<a.size()&&depth){depth+=int(a[j]=="[")-int(a[j]=="]");++j;}
                if(j+1>=a.size()||a[j]!=".")return bad("geometry vertex field");
                if(a[j+1]=="gl_Position"){out.readsPosition=true;v="lab_input[";a[j+1]="p";}
                else if(a[j+1]=="gl_PointSize"){out.pointIn79=true;v="lab_input[";a[j+1]="lab_size79";}
                else if(a[j+1]=="gl_ClipDistance"&&j+4<a.size()&&a[j+2]=="["){
                    size_t last=j+3;int nesting=1;
                    for(;last<a.size();last++){nesting+=int(a[last]=="[")-int(a[last]=="]");if(!nesting)break;}
                    if(last==a.size())return bad("geometry clip distance subscript");
                    out.readsClip68=true;v="lab_readClip(lab_input[";a[j]=",";a[j+1]=a[j+2]="";a[last]=")";
                }else return bad("geometry vertex field");
            }
        }else if(v=="EmitVertex"||v=="EndPrimitive"){
            if(type!=GL_GEOMETRY_SHADER||!eat("(")||!eat(")")||!eat(";"))return bad("geometry statement");
            if(v=="EndPrimitive")v="lab_stream.RestartStrip();";
            else {
            v="{LabG lab_g;lab_g.p=lab_pos;lab_g.p.z=lab_clipZ97(lab_g.p);lab_gs_export lab_stream.Append(lab_g);}";
            }
        }else if(v=="texelFetch"||v=="textureSize"){
            if(!eat("("))return bad("texelFetch/textureSize arguments");string sampler=next();
            auto it=std::find_if(out.uniforms.begin(),out.uniforms.end(),[&](auto& u){return u.name==sampler;});
            if(it==out.uniforms.end())return bad("unknown sampler");
            if(v=="textureSize"){
                if(ordinarySampler(it->type)){if(!eat(","))return bad("mip level required");v="lab_size_"+sampler+"(";}
                else if(textureSampler(it->type)&&it->type.find("MS")!=string::npos){if(!eat(")"))return bad("multisample size");v="lab_size_"+sampler+"()";}
                else if(bufferSampler65(it->type)){if(!eat(")"))return bad("buffer size");v="lab_buffer_size_"+sampler+"()";}
                else return bad("textureSize type");
            }else{
                if(!eat(","))return bad("texelFetch coordinates required");
                if(bufferSampler65(it->type))v="lab_buf_"+sampler+".Load(";
                else if(textureSampler(it->type)&&it->type!="samplerCube")v="lab_load_"+sampler+"(";
                else return bad("texelFetch sampler type");
            }
        }else if((v=="vec2"||v=="vec3"||v=="vec4"||v=="ivec2"||v=="ivec3"||v=="ivec4"||v=="uvec2"||v=="uvec3"||v=="uvec4")&&k<a.size()&&a[k]=="("){
            int depth=0;bool single=true;
            for(auto j=k;j<a.size();j++){depth+=int(a[j]=="(")-int(a[j]==")");if(!depth)break;if(depth==1&&a[j]==","){single=false;break;}}
            v=single?"("+htype(v)+")":htype(v);
        }else v=builtin(v);
        out.body+=v+" ";
    }
    // max_vertices limits dynamic emissions, including zero. The D3D GS declaration bounds each invocation.
    return out.compiled=true;
}
static Ptr<Blob> compile(const string& text,const char* profile,string& log){
    UINT flags=D3DCOMPILE_ENABLE_STRICTNESS;
    if(c->derivative==GL_NICEST&&profile[0]=='p')flags|=D3DCOMPILE_IEEE_STRICTNESS;
    string key=string(profile)+std::to_string(flags)+text;
    auto old=c->compiled.find(key);if(old!=c->compiled.end())return old->second;
    Ptr<Blob> code,errors;
    ++c->stat.compiled;
    // GLSL names can coincide with HLSL effect keywords. Alias whole
    // identifiers only at the backend so GL reflection retains the names.
    static const D3D_SHADER_MACRO names[]={{"pass","lab_gl_pass"},{"technique","lab_gl_technique"},
        {"technique10","lab_gl_technique10"},{"technique11","lab_gl_technique11"},{"fxgroup","lab_gl_fxgroup"},{nullptr,nullptr}};
    auto hr=D3DCompile(text.data(),text.size(),"GL32Lab",names,nullptr,"main",profile,flags,0,&code,&errors);
    if(FAILED(hr)){log=errors?string((const char*)errors->GetBufferPointer()):"HLSL compilation failed";log+="\n"+text;return {};}
    // Retain hot shader binaries on a miss instead of flushing the entire context.
    if(c->compiled.size()>=96&&!c->shaderOrder.empty()){
        c->compiled.erase(c->shaderOrder.front());c->shaderOrder.pop_front();
    }
    c->shaderOrder.push_back(key);
    c->compiled.emplace(std::move(key),code);return code;
}
static string ioStruct(bool flat=false,size_t count=1){
    string str="struct LabV{float4 p:SV_Position;";
    for(size_t j=0;j<std::max(count,size_t(1));j++)str+=string(flat?"nointerpolation ":"")+"float4 v"+(j?std::to_string(j):"")+":TEXCOORD"+std::to_string(j)+";";
    return str+"float lab_w:LABW;};\n";
}
static string interface5(const vector<Input>& vars,const string& name){
    string code="struct "+name+"{float4 p:SV_Position;";
    for(size_t j=0;j<std::max(size_t(1),vars.size());j++){
        if(j<vars.size()&&vars[j].flat)code+="nointerpolation ";
        else if(j<vars.size()&&vars[j].linear)code+="noperspective ";
        code+="float4 v"+(j?std::to_string(j):"")+":TEXCOORD"+std::to_string(j)+";";
    }
    return code+"float lab_w:LABW;};\n";
}
// GL 3.2 section 2.12.4 counts the full width of every used varying and
// built-in. Do not reserve an unused float4 or a duplicate clip W when
// the interface already consumes the per-vertex or per-invocation budget.
static U varyingWidth67(const vector<Input>& vars){
    U width=0;for(auto& v:vars)width+=components(v.type);
    return width;
}
static U gsWidth67(const Shader& sh){
    return 4+varyingWidth67(sh.out)+sh.layer+sh.primitiveID+sh.clip68+sh.pointOut79;
}
static bool gsCarryW67(const Shader& sh){
    U width=gsWidth67(sh)+1;
    return width<=gsOut67&&width*U(sh.limit)<=gsTotal67;
}
static string stageIO67(const vector<Input>& vars,string name,bool pos,bool carryW){
    string code="struct "+name+"{";
    if(pos)code+="float4 p:SV_Position;";
    for(size_t j=0;j<vars.size();++j){
        if(vars[j].flat)code+="nointerpolation ";
        else if(vars[j].linear)code+="noperspective ";
        int w=components(vars[j].type);
        // Small integer bit patterns become subnormals on a float stage boundary.
        string lane=vars[j].type[0]=='i'?"int":vars[j].type[0]=='u'?"uint":"float";
        code+=lane+(w==1?string():std::to_string(w))+" v"+(j?std::to_string(j):"")+":TEXCOORD"+std::to_string(j)+";";
    }
    if(carryW)code+="float lab_w:LABW;";
    return code+"};\n";
}
static string exportIO67(const vector<Input>& vars,string dest){
    string src;
    for(size_t j=0;j<vars.size();++j){
        auto& x=vars[j];
        string expr=x.expression77.empty()?x.name:x.expression77;

        src+=dest+".v"+(j?std::to_string(j):"")+"="+expr+";";
    }
    return src;
}
static void clipFields68(string& io,bool raster){
    string kind=raster?"SV_ClipDistance":"LABCLIP";
    io.insert(io.rfind('}'),"float4 lab_lo:"+kind+"0;float4 lab_hi:"+kind+"1;");
}
static string emitClip68(const string& target,bool raster){
    string code;
    for(int i=0;i<8;i++){
        code+=target+(i<4?".lab_lo[":".lab_hi[")+std::to_string(i%4)+"]=";
        if(raster)code+="(lab_clipMask.x&"+std::to_string(1u<<i)+"u)?";
        code+="lab_clip["+std::to_string(i)+"]";
        code+=raster?":1.0;":";";
    }
    return code;
}
static const string clipInit68="float lab_clip[8]={1,1,1,1,1,1,1,1};";
static constexpr char stateLayout117[]="struct LabMips{uint4 levels[4];};struct LabSampling173{uint4 edge;float4 limits;};cbuffer LabState:register(b0){uint4 lab_a[16];uint4 lab_mask;float4 lab_view;LabMips lab_stages[3];uint4 lab_flags[3];uint4 lab_clipMask;uint4 lab_draw163;uint4 lab_fetch165[8];LabSampling173 lab_sampling173[48];};\n";
static string preamble(Program& p,Shader& sh){
    auto& prod=c->shaders[p.stages[GL_VERTEX_SHADER]];
    const auto* gs=p.stages.count(GL_GEOMETRY_SHADER)?&c->shaders.at(p.stages.at(GL_GEOMETRY_SHADER)):nullptr;
    string code;
    if(gs&&sh.type==GL_FRAGMENT_SHADER)code=stageIO67(gs->out,"LabV",true,gsCarryW67(*gs));
    else if(gs)code=stageIO67(prod.out,"LabV",gs->readsPosition||prod.out.empty(),false);
    else if(sh.type==GL_FRAGMENT_SHADER&&prod.out.size()>30)code=stageIO67(prod.out,"LabV",true,false);
    else code=interface5(prod.out,"LabV");
    if(sh.type!=GL_FRAGMENT_SHADER&&(gs?gs->pointIn79:prod.pointOut79))
        code.insert(code.rfind('}'),"float lab_size79:LABSIZE;");
    if(sh.type==GL_FRAGMENT_SHADER){
        if(sh.readsClip68)clipFields68(code,true);
    }else if(gs&&gs->readsClip68){
        clipFields68(code,false);
        code+="float lab_readClip(LabV s,int n){return n<4?s.lab_lo[n&3]:s.lab_hi[n&3];}";
    }else if(!gs&&prod.clip68)clipFields68(code,true);
    if(sh.type==GL_GEOMETRY_SHADER){
        string gsIO=stageIO67(sh.out,"LabG",true,gsCarryW67(sh)),fields;
        if(sh.clip68)clipFields68(gsIO,true);
        if(sh.layer)fields+="uint layer:SV_RenderTargetArrayIndex;";
        if(sh.primitiveID)fields+="uint primitive:SV_PrimitiveID;";
        gsIO.insert(gsIO.rfind('}'),fields);code+=gsIO;
    }
    int stage68=sh.type==GL_VERTEX_SHADER?0:sh.type==GL_FRAGMENT_SHADER?1:2;
    string sid68=std::to_string(stage68);
    code+=stateLayout117;
    code+="#define lab_mip lab_stages["+sid68+"].levels\n";
    code+="struct gl_DepthRangeParameters{float near;float far;float diff;};"
          "gl_DepthRangeParameters lab_depthRange97(){gl_DepthRangeParameters r;"
          "r.near=lab_view.z;r.far=lab_view.w;r.diff=r.far-r.near;return r;}"
          "float lab_clipZ97(float4 p){return (p.w+(lab_view.z>lab_view.w?-p.z:p.z))*0.5;}\n";
    code+="#define lab_screen float4(lab_view.xy,float(lab_flags["+sid68+"].x),asfloat(lab_flags["+sid68+"].y))\n";
    if(!p.values.words.empty())code+="cbuffer LabUniforms:register(b13){uint4 lab_u["+std::to_string(p.values.words.size()/4)+"];};\n";
    code+=sh.typeDeclarations;string getters67;
    for(auto& block:sh.blocks){
        // Each stage has its own D3D constant buffer register file. Count
        // only preceding blocks active in this stage, in linked program order.
        const int stage=sh.type==GL_VERTEX_SHADER?0:sh.type==GL_FRAGMENT_SHADER?1:2;
        size_t index=0;
        for(const auto& item:p.blocks){if(item.name==block.name)break;if(item.stages[stage])++index;}
        code+="cbuffer lab_block_"+block.name+":register(b"+std::to_string(1+index)+"){";
        code+=Layout67::declarations(block,getters67);
        code+="};\n";
    }
    code+=getters67;
    code+="#define lab_lt(a,b) ((a)<(b))\n#define lab_le(a,b) ((a)<=(b))\n#define lab_gt(a,b) ((a)>(b))\n#define lab_ge(a,b) ((a)>=(b))\n#define lab_eq(a,b) ((a)==(b))\n#define lab_ne(a,b) ((a)!=(b))\n#define lab_not(a) (!(a))\n#define lab_component(a,b) ((a)*(b))\n";
    if(sh.body.find("lab_outer")!=string::npos||sh.helpers.find("lab_outer")!=string::npos){
        for(int rows=2;rows<=4;rows++)for(int cols=2;cols<=4;cols++){
            string type="float"+std::to_string(rows)+"x"+std::to_string(cols);
            code+=type+" lab_outer(float"+std::to_string(rows)+" a,float"+std::to_string(cols)+" b){return "+type+"(";
            for(int j=0;j<rows;j++)code+=string(j?",":"")+"a["+std::to_string(j)+"]*b";
            code+=");}\n";
        }
    }
    if(sh.body.find("g32lab_inv")!=string::npos||sh.helpers.find("g32lab_inv")!=string::npos)
        code+=shader_math::definitions(true,true,false);
    if(sh.body.find("lab_even")!=string::npos||sh.helpers.find("lab_even")!=string::npos){
        code+="float lab_even(float x){float a=floor(x);float b=x-a;if(b==0.5)return a+2.0*frac(a*0.5);return b<0.5?a:a+1.0;}\n";
        for(int n=2;n<=4;n++){
            string v="float"+std::to_string(n);code+=v+" lab_even("+v+" x){return "+v+"(";
            for(int i=0;i<n;i++)code+=string(i?",":"")+"lab_even(x["+std::to_string(i)+"])";
            code+=");}\n";
        }
    }
    // GLSL evaluates each argument once. In particular, mod(t++,d)
    // cannot be expressed by a textual macro that references t twice.
    // A boolean mix selects lanes; the unselected float may be a NaN.
    auto used143=[&](const char* op){
        return sh.body.find(op)!=string::npos||sh.helpers.find(op)!=string::npos;
    };
    const bool rem143=used143("lab_mod"),blend143=used143("lab_mix");
    if(rem143||blend143)for(int n=1;n<=4;n++){
        string width=n==1?"":std::to_string(n),t="float"+width;
        if(rem143){
            code+=t+" lab_mod("+t+" x,"+t+" y){return x-y*floor(x/y);}\n";
            if(n>1)code+=t+" lab_mod("+t+" x,float y){return x-y*floor(x/y);}\n";
        }
        if(blend143){
            string fn=t+" lab_mix("+t+" x,"+t+" y,";
            code+=fn+t+" a){return lerp(x,y,a);}\n";
            if(n>1)code+=fn+"float a){return lerp(x,y,a);}\n";
            code+=fn+"bool"+width+" a){return a?y:x;}\n";
        }
    }
    code+=gradHelpers62(sh);
    code+="float2 lab_uv(uint mask,float2 uv){return ((uint(lab_screen.z)&mask)!=0)?uv:float2(uv.x,1.0-uv.y);}\n";
    code+="float lab_uv(uint mask,float u){return u;}float3 lab_uv(uint mask,float3 uv){return float3(lab_uv(mask,uv.xy),uv.z);}\n";
    int tex=0;
    for(auto& un:sh.uniforms){
        auto alias=sh.elements85.find(un.name);
        auto& logical=alias==sh.elements85.end()?un.name:alias->second.base;
        auto& u=*std::find_if(p.uniforms.begin(),p.uniforms.end(),[&](auto& v){return v.name==logical;});
        int binding=u.binding85(stage68,alias==sh.elements85.end()?0:alias->second.index);
        if(bufferSampler65(un.type)){
            string name="lab_buf_"+un.name;
            code+="Buffer<"+sampledType(un.type)+"> "+name+":register(t"+std::to_string(1+binding)+");\n";
            code+="int lab_buffer_size_"+un.name+"(){return int(lab_mip["+std::to_string(binding/4)+"]["+std::to_string(binding%4)+"]);}\n";
        }
        else if(textureSampler(un.type)){
            tex=1+binding;
            code+="\n#define lab_image_flag_"+un.name+" "+std::to_string(1u<<(tex-1))+"u\n";
            auto slot=std::to_string(tex);auto name=un.name;auto t="lab_tex_"+name;
            code+="#define lab_state173_"+name+" lab_sampling173["+std::to_string(16*stage68+binding)+"]\n";
            code+="float lab_limit173_"+name+"(float l){float3 v=lab_state173_"+name+".limits.xyz;return clamp(l+clamp(v.z,-15.0,15.0),v.x,v.y);}\n";
            if(shadow72(un.type)){code+=shadowCode72(extraTarget70(un.type),name,tex-1,sh.type==GL_FRAGMENT_SHADER);continue;}
            bool array=un.type.find("Array")!=string::npos||extraTarget70(un.type)==GL_TEXTURE_CUBE_MAP;
            code+=string((un.type=="samplerCube"||array)?"Texture2DArray":(un.type=="sampler3D"||extraTarget70(un.type)==GL_TEXTURE_3D)?"Texture3D":(un.type=="sampler1D"||extraTarget70(un.type)==GL_TEXTURE_1D)?"Texture1D":"Texture2D")+"<"+sampledType(un.type)+"> "+t+":register(t"+slot+");SamplerState lab_s_"+name+":register(s"+std::to_string(tex-1)+");\n";
            if(un.type=="sampler2D"){
                code+="int2 lab_size_"+name+"(int l){uint w,h,n;"+t+".GetDimensions(0,w,h,n);uint cfg=lab_mip["+
                      std::to_string(binding/4)+"]["+std::to_string(binding%4)+"];return max(int2(1,1),int2(w-((cfg>>28)&3u),h-((cfg>>30)&3u))>>l);}";
                code+=tex2Helpers62(sh,name,tex-1);
            }
            if(extraTarget70(un.type)==GL_TEXTURE_RECTANGLE)code+=rectCode71(name,sampledType(un.type),sh.type==GL_FRAGMENT_SHADER);
            else if(extraTarget70(un.type)==GL_TEXTURE_CUBE_MAP)code+=cubeCode71(name,sampledType(un.type));
            else if(extraTarget70(un.type)){
                E shape=extraTarget70(un.type);
                code+=un.type[0]=='s'?floatSampling74(shape,name,sh.type==GL_FRAGMENT_SHADER,tex-1):
                                      samplerCode70(un.type,name,tex-1,sh.type==GL_FRAGMENT_SHADER);
                if(shape==GL_TEXTURE_1D||shape==GL_TEXTURE_3D)
                    code+=projections74(shape,name,sampledType(un.type),sh.type==GL_FRAGMENT_SHADER);
            }
            else if(un.type=="samplerCube"){
                code+=cubeSampler161(name,tex-1,sh.type==GL_FRAGMENT_SHADER);
            }else if(un.type=="sampler1D"){
                code+="int lab_size_"+name+"(int l){uint w,n;"+t+".GetDimensions(l,w,n);return int(w);}";
                code+="float4 lab_load_"+name+"(int p,int l){return "+t+".Load(int2(p,l));}\n";
            }else if(un.type=="sampler2DArray"||un.type=="sampler3D"){
                code+="int3 lab_size_"+name+"(int l){uint w,h,d,n;"+t+".GetDimensions(l,w,h,d,n);return int3(w,h,d);}";
                code+="float4 lab_load_"+name+"(int3 p,int l){int3 size=lab_size_"+name+"(l);if((uint(lab_screen.z)&"+std::to_string(1u<<(tex-1))+"u)==0u)p.y=size.y-1-p.y;return "+t+".Load(int4(p,l));}\n";
            }else if(twoDSampler67(un.type)){
                if(un.type!="sampler2D")code+="int2 lab_size_"+name+"(int l){uint w,h,n;"+t+".GetDimensions(l,w,h,n);return int2(w,h);}";
                auto type=sampledType(un.type);
                code+=type+" lab_load_"+name+"(int2 p,int l){int2 size=lab_size_"+name+"(l);if((uint(lab_screen.z)&"+std::to_string(1u<<(tex-1))+"u)==0u)p.y=size.y-1-p.y;return "+t+".Load(int3(p,l));}\n";
                code+=type+" lab_fetch_offset_"+name+"(int2 p,int l,int2 delta){return lab_load_"+name+"(p+delta,l);}\n";
                if(integerSampler67(un.type)){
                    code+=typedLookup76(GL_TEXTURE_2D,name,type,tex-1,sh.type==GL_FRAGMENT_SHADER);
                    code+=projections74(GL_TEXTURE_2D,name,type,sh.type==GL_FRAGMENT_SHADER);
                }
            }else{
                string coord=array?"int3":"int2";
                string grid="lab_grid_"+name+"()";
                code+="int2 "+grid+"{uint v=(asuint(lab_screen.w)>>"+std::to_string(2*(tex-1))+")&3u;return int2(v==0?1:(v==3?4:2),v>=2?2:1);}";
                code+=coord+" lab_size_"+name+"(){uint w,h,n;"+t+".GetDimensions(w,h"+(array?",n":"")+");return "+coord+"(int2(w,h)/"+grid+(array?",n":"")+");}";
                code+=sampledType(un.type)+" lab_load_"+name+"("+coord+" pos,int s){int2 g="+grid+";int2 xy=pos.xy*g+int2(s&(g.x-1),s>>(g.x==4?2:(g.x==2?1:0)));xy.y=lab_size_"+name+"().y*g.y-1-xy.y;return "+t+".Load("+(array?"int4(xy,pos.z,0)":"int3(xy,0)")+");}\n";
            }
        }else{
            string expr;
            auto element=[&](int n){return std::to_string(p.values.offsets[u.slot]/4+n)+(u.length?"+"+std::to_string((u.width+3)/4)+"*lab_index":"");};
            if(matrixType(u.type)){
                int cols=u.type[3]-'0',rows=u.type.back()-'0';expr=htype(u.type)+"(";
                for(int i=0;i<rows;i++)for(int j=0;j<cols;j++){
                    int k=j*rows+i;if(i||j)expr+=",";
                    expr+="asfloat(lab_u["+element(k/4)+"]."+string(1,"xyzw"[k%4])+")";
                }
                expr+=")";
            }else{
                expr="lab_u["+element(0)+"]."+string("xyzw",u.width);
                if(u.type[0]=='i')expr="asint("+expr+")";
                else if(u.type[0]=='b')expr="("+expr+"!=0)";
                else if(u.type[0]!='u')expr="asfloat("+expr+")";
            }
            if(u.length)code+=htype(u.type)+" lab_get_"+un.name+"(int lab_index){return "+expr+";}\n";
            else code+="\nstatic const "+htype(u.type)+" "+un.name+" = ("+expr+");\n";
        }
    }
    if(sh.depth)code+="static float lab_depth;";
    if(sh.coord)code+="static float4 lab_coord;float4 lab_fragCoord100(){return lab_coord;}";
    return code+sh.helperState101+sh.helpers+"\n";
}
#include "dx_point88.hpp"
#include "dx_outputs121.hpp"
static Ptr<Blob> dense167(Program&,const string&);
static bool link(Program& p,E checkStage=0){
    p.linked=p.validated=false;p.images=0;p.log.clear();p.layouts.clear();p.gs.Reset();p.first.Reset();p.last.Reset();
    p.vs.Reset();p.ps.Reset();p.simplePS.Reset();p.attrs.clear();p.uniforms.clear();p.blocks.clear();
    p.flat=p.usesBuffer=false;p.linkedCapture.clear();p.streamMode=p.nextMode;p.values={};
    p.captureStages={};p.points88={};
    auto bad=[&](string s,int line=__builtin_LINE()){
        if(traceOn65)site125("glsl-reject",__FILE__,"link",line,int(checkStage),0);
        p.log=s;return false;
    };
    if(!p.stages.count(GL_VERTEX_SHADER)||!p.stages.count(GL_FRAGMENT_SHADER))return bad("vertex/fragment pair required");
    for(auto [stage,id]:p.stages)if(!c->shaders[id].compiled)return bad("shader not compiled");
    auto& v=c->shaders[p.stages[GL_VERTEX_SHADER]];auto& f=c->shaders[p.stages[GL_FRAGMENT_SHADER]];
    auto g=p.stages.count(GL_GEOMETRY_SHADER)?&c->shaders[p.stages[GL_GEOMETRY_SHADER]]:nullptr;
    auto fits=[](Shader& a,Shader& b){for(auto& i:b.in)if(std::none_of(a.out.begin(),a.out.end(),[&](auto& o){return o.name==i.name&&o.type==i.type&&o.flat==i.flat&&o.linear==i.linear;}))return false;return true;};
    auto matchIO=[](const Shader& from,const Shader& to){
        for(auto& entry:to.inputBlocks){
            auto i=from.outputBlocks.find(entry.first);
            if(i==from.outputBlocks.end()||i->second!=entry.second)return false;
        }
        return true;
    };
    if((g&&(!fits(v,*g)||!fits(*g,f)||!matchIO(v,*g)||!matchIO(*g,f)))||(!g&&(!fits(v,f)||!matchIO(v,f))))return bad("varying mismatch");
    p.primitive=g?g->primitive:GL_TRIANGLES;p.emitted=g?g->emitted:GL_TRIANGLE_STRIP;p.maxEmit=g?g->limit:0;
    if(g){
        if(varyingWidth67(g->in)+(g->readsPosition?4u:0u)+(g->readsClip68?8u:0u)+g->pointIn79>gsIn67)return bad("geometry input component limit");
        if(gsWidth67(*g)>gsOut67)return bad("geometry output component limit");
        if(!checkStage&&gsWidth67(*g)*U(g->limit)>gsTotal67)return bad("geometry total output component limit");
    }
    p.vertexTexture=false;
    Fragment121 fragment121;
    if(!fragment121.assign(p,f))return bad("conflicting fragment outputs or draw buffer limit");
    p.flat=f.flat&&!g;
    if(p.flat&&!v.flat)return bad("flat interpolation requires vertex/fragment pair");
    if(!p.capture.empty()){
        auto& output=g?g->out:v.out;
        if(p.capture.size()>maxOutputs66)return bad("stream output varying limit");
        for(auto& name:p.capture){
            if(!captureField77(p,output,name))return bad("invalid, overlapping or excessive feedback varying: "+name);
        }
    }
    std::map<string,int> active85;
    std::map<string,std::pair<string,int>> declared85;
    for(auto [stage,id]:p.stages){
        const auto& sh=c->shaders.at(id);
        for(auto& item:sh.declared85){
            auto prior=declared85.insert(item);
            if(!prior.second&&prior.first->second!=item.second)return bad("sampler declaration mismatch");
        }
        for(auto& item:sh.elements85){
            auto& ref=item.second;active85[ref.base]=std::max(active85[ref.base],1+ref.index);
        }
    }
    for(auto [stage,id]:p.stages){
        auto& s=c->shaders[id];int st=stage==GL_VERTEX_SHADER?0:stage==GL_FRAGMENT_SHADER?1:2;
        int stageComponents68=0,nextImage68=0;
        for(auto& x:s.uniforms){
            bool image=textureSampler(x.type)||bufferSampler65(x.type);
            if(textureSampler(x.type)&&!ordinarySampler(x.type)&&!ssaa)return bad("multisampling backend required");
            auto alias=s.elements85.find(x.name);
            bool array85=alias!=s.elements85.end();
            auto& name=array85?alias->second.base:x.name;
            int len=array85?active85.at(name):x.length;
            int width=components(x.type),count=std::max(1,len);
            if(image){
                if(nextImage68>=16)return bad("stage sampler limit");
                if(st==0)p.vertexTexture=true;
                if(bufferSampler65(x.type))p.usesBuffer=true;
                ++p.images;
            }else if((stageComponents68+=width*count)>1024)return bad("default uniform component limit");
            auto it=std::find_if(p.uniforms.begin(),p.uniforms.end(),[&](auto& u){return u.name==name;});
            if(it==p.uniforms.end()){
                int idu=int(p.values.offsets.size());
                p.uniforms.push_back({name,x.type,utype(x.type),width,idu,-1,len});
                p.values.append(count,width);it=p.uniforms.end()-1;
                if(array85)it->units85.resize(len,std::array<int,3>{-1,-1,-1});
            }else if(it->type!=x.type||it->length!=len)return bad("uniform mismatch");
            if(image){
                if(array85)it->units85[alias->second.index][st]=nextImage68++;
                else it->samplers68[st]=nextImage68++;
            }
        }
    }
    for(auto [stage,id]:p.stages)for(auto& block:c->shaders[id].blocks){
        int st=stage==GL_VERTEX_SHADER?0:stage==GL_FRAGMENT_SHADER?1:2;
        auto match=std::find_if(p.blocks.begin(),p.blocks.end(),[&](auto& candidate){return candidate.name==block.name;});
        if(match!=p.blocks.end()){
            if(match->packing!=block.packing||match->instance.empty()!=block.instance.empty()||match->fields.size()!=block.fields.size())return bad("block mismatch");
            for(size_t j=0;j<block.fields.size();j++){
                auto& x=match->fields[j];auto& y=block.fields[j];
                if(x.name!=y.name||x.type!=y.type||x.length!=y.length||x.row!=y.row||x.slot!=y.slot)return bad("block layout mismatch");
            }
            match->stages[st]=true;continue;
        }
        if(p.blocks.size()>=36)return bad("combined uniform block limit");
        for(auto& field:block.fields){
            string name=block.external(field);
            for(auto& u:p.uniforms)if(u.name==name)return bad("duplicate uniform");
            p.uniforms.push_back({name,field.type,utype(field.type),components(field.type),field.slot,int(p.blocks.size()),field.length,field.row});
        }
        p.blocks.push_back(block);
        auto& b=p.blocks.back();b.stages[st]=true;b.size140=(b.size140+15)&~15;
    }
    string vs=preamble(p,v)+"struct LabIn{",init,passFields,passCopy;
    U used=0;
    for(auto attr:v.in){
        int i=p.bindings.count(attr.name)?(int)p.bindings[attr.name]:0;
        if(!p.bindings.count(attr.name))while(i<16&&((used&(1u<<i))||std::any_of(p.bindings.begin(),p.bindings.end(),[&](auto& b){return b.second==U(i)&&std::any_of(v.in.begin(),v.in.end(),[&](auto& x){return x.name==b.first;});})))i++;
        if(i<0||i>=16||(used&(1u<<i)))return bad("attribute slot conflict");used|=1u<<i;
        attr.slot=i;p.attrs.push_back(attr);
        string type=htype(attr.type),j=std::to_string(i),a="lab_in.a"+j;
        if(utype(attr.type)&&!matrixType(attr.type)&&attr.type[0]!='b'&&!textureSampler(attr.type)&&attr.type!="usamplerBuffer"){
            vs+=type+" a"+j+":ATTR"+j+";";
            passFields+=type+" a"+j+":ATTR"+j+";";
            passCopy+="lab_in.a"+j+"=lab_src.a"+j+";";
            {
                string value="lab_a["+j+"]."+string("xyzw",components(attr.type));
                if(type[0]=='i')value="asint("+value+")";else if(type[0]=='f')value="asfloat("+value+")";
                a="((lab_mask.x & "+std::to_string(1u<<i)+"u)!=0u?"+a+":"+value+")";
            }
            init+=type+" "+attr.name+"="+a+";\n";
        }else return bad("vertex type");
    }
    if(!used)vs=preamble(p,v)+"LabV main(";
    else vs+="};LabV main(LabIn lab_in,";
    vs+="uint lab_id:SV_VertexID,uint lab_inst:SV_InstanceID){float4 lab_pos=0;"+v.helperInit101+init;
    if(v.pointOut79||(g&&g->pointIn79))vs+="float lab_size79=1.0;";
    if(v.clip68||(g&&g->readsClip68))vs+=clipInit68;
    vs+=v.outputLocals77;
    for(auto& o:v.out)if(!o.token77)vs+=htype(o.type)+" "+o.name+";";
    string vsEnd="\nLabV lab_ret;";
    if(g?g->pointIn79:v.pointOut79)vsEnd+="lab_ret.lab_size79=lab_size79;";
    if((g&&g->readsClip68)||(!g&&v.clip68))vsEnd+=emitClip68("lab_ret",!g);
    if(g){
        if(g->readsPosition||v.out.empty())vsEnd+="lab_ret.p=lab_pos;";
        vsEnd+=exportIO67(v.out,"lab_ret");
    }else{
        vsEnd+="lab_ret.p=lab_pos;lab_ret.lab_w=lab_pos.w;lab_ret.p.z=lab_clipZ97(lab_pos);";
        vsEnd+=decorate(v.out,"lab_ret.","v");
    }
    vsEnd+="return lab_ret;";
    vs+=stageReturns(v.body,vsEnd)+vsEnd+"}";
    p.vertexId163=vs.find("lab_draw163.x")!=string::npos;
    // FL10 has 16 vertex output registers but 32 geometry output registers.
    // For a wide vertex stream, forward the original attributes and IDs.
    // Run the same translated vertex function in the geometry stage, before
    // stream output. Rasterization and capture see the very same results.
    p.wideVertex=v.out.size()+(v.clip68?2:0)>14&&!g&&checkStage!=GL_FRAGMENT_SHADER;
    string wideGS,widePrefix68;
    // Flat interpolation applies only to rasterization. Preserve the
    // original per-vertex bits for SO in separate GS output semantics.
    auto saved117=[&](U j){
        if(!p.flat||j>=v.out.size()||!v.out[j].flat)return false;
        for(auto& x:p.linkedCapture)if(j>=x.semantic&&j-x.semantic<x.entries)return true;
        return false;
    };
    auto passSource68=[&](int arity){
        string n=std::to_string(arity);
        string primitive=arity==1?"point":arity==2?"line":"triangle";
        string stream=arity==1?"PointStream":arity==2?"LineStream":"TriangleStream";
        string code=p.wideVertex?widePrefix68:interface5(v.out,"LabV");
        if(!p.wideVertex&&v.clip68)clipFields68(code,true);
        bool keep=arity>1&&p.flat&&!p.capture.empty();
        if(keep){
            if(!p.wideVertex)code+=stateLayout117;
            code+="struct LabFlat117{LabV raster;";
            for(U j=0;j<v.out.size();++j)if(saved117(j)){
                string id=std::to_string(j);
                code+="nointerpolation uint4 keep"+id+":LABORIG"+id+";";
            }
            code+="};";
        }
        string outType=keep?"LabFlat117":"LabV";
        code+="[maxvertexcount("+n+")] void main("+primitive+(p.wideVertex?" LabPacket":" LabV")+" lab_input["+n+"],inout "+stream+"<"+outType+"> lab_stream){";
        auto value=[&](string index){
            if(!p.wideVertex)return "lab_input["+index+"]";
            string prefix="LabPacket lab_src=lab_input["+index+"];";
            if(used)prefix+="LabIn lab_in;"+passCopy;
            code+=prefix;
            return "lab_vertex("+string(used?"lab_in,":"")+"lab_src.ids.x,lab_src.ids.y)";
        };
        if(keep){
            code+="LabV chosen117;{int idx117=lab_flags[2].w!=0u?0:"+std::to_string(arity-1)+";";
            string chosen=value("idx117");code+="chosen117="+chosen+";}";
        }
        code+="[unroll]for(int k=0;k<"+n+";k++){";
        string item=value("k");
        if(!keep)code+="lab_stream.Append("+item+");";
        else{
            code+="LabFlat117 out117;out117.raster="+item+";";
            for(U j=0;j<v.out.size();++j)if(v.out[j].flat){
                string field=".v"+(j?std::to_string(j):"");
                if(saved117(j))code+="out117.keep"+std::to_string(j)+"=asuint(out117.raster"+field+");";
                code+="out117.raster"+field+"=chosen117"+field+";";
            }
            code+="lab_stream.Append(out117);";
        }
        return code+"}}";
    };
    if(p.wideVertex){
        string packet="struct LabPacket{"+passFields+"uint2 ids:LABID;};";
        auto entry=vs.find("LabV main(");
        if(entry==string::npos)return bad("vertex entry point");
        vs.replace(entry,10,"LabV lab_vertex(");
        widePrefix68=vs+packet;wideGS=passSource68(3);
        vs=packet+(used?"struct LabIn{"+passFields+"};":"")+"LabPacket main("+
            (used?"LabIn lab_src,":"")+"uint lab_id:SV_VertexID,uint lab_inst:SV_InstanceID){LabPacket lab_in;"+
            passCopy+"lab_in.ids=uint2(lab_id,lab_inst);return lab_in;}";
    }
    p.writesDepth104=f.depth;
    p.varyings=v.out.size();p.pointCoord=f.pointHelper101||f.body.find("gl_PointCoord")!=string::npos;
    p.pointSize79=v.pointOut79&&!g;
    p.flatMask109=0;p.flatIO109.clear();p.lastLine109.Reset();
    if(p.flat){
        p.flatIO109=interface5(v.out,"LabV");
        for(U i=0;i<v.out.size()&&i<32;i++)if(v.out[i].flat)p.flatMask109|=1u<<i;
    }
    p.point.Reset();p.line.Reset();p.logicVariants.clear();p.logicSource.clear();
    // A depth/discard pass or a sparse set of render targets need not
    // export SV_Target0. Preserve the GLSL output register widths.
    const auto& targetType=fragment121.type;
    const bool target0=!p.output.empty(),rgba=targetType[0]=="float4";
    bool integerOutput=p.outputClass[0]!='f';
    // Mobile 4 Series drops depth and discard when there are no color
    // exports at all (control119). Mirror depth to an unbound register.
    // Keep the real depth export, discard instructions and GL reflection.
    const bool depthPass=f.out.empty();
    string ps=preamble(p,f)+(target0?targetType[0]:depthPass?"float":"void")+" main(LabV lab_pixel";
    if(p.pointCoord)ps+=",float2 gl_PointCoord:LABUV";
    if(f.front)ps+=",bool lab_front:SV_IsFrontFace";
    if(f.primitiveID)ps+=",uint lab_primitive:SV_PrimitiveID";
    if(f.depth)ps+=",out float lab_depthOut104:SV_Depth";
    ps+=fragment121.parameters();
    ps+=(target0||depthPass?"):SV_Target0{":"){")+f.helperInit101;
    if(f.readsClip68)ps+="float lab_clip[8]={lab_pixel.lab_lo.x,lab_pixel.lab_lo.y,lab_pixel.lab_lo.z,lab_pixel.lab_lo.w,lab_pixel.lab_hi.x,lab_pixel.lab_hi.y,lab_pixel.lab_hi.z,lab_pixel.lab_hi.w};";
    // Unmasked shaders with no interpolated inputs can skip sample coordinate recovery.
    string direct;
    if(ssaa&&rgba&&!fragment121.broadcast&&f.out[0].length==0&&!checkStage&&!f.depth&&!f.derivatives&&!f.coord&&!p.pointCoord&&f.in.empty()&&f.out.size()==1&&f.body.find("lab_main_exit")==string::npos)
        direct=ps+"float4 "+p.output+";"+f.body+" return lab_mask.w!=0u?saturate("+p.output+"):"+p.output+";}";
    // Carry clip W explicitly. Interpolating it with the default perspective
    // correction and taking its reciprocal yields the fragment's reciprocal W
    // even when a driver supplies clip W in SV_Position.w.
    if((f.coord||ssaa)&&(g?gsCarryW67(*g):v.out.size()<=30))ps+="lab_pixel.p.w=rcp(lab_pixel.lab_w);";
    // Full GS signatures cannot carry a duplicate W. Both the Intel 2A42
    // and Microsoft FL10 software rasterizer expose interpolated clip W
    // in this path. Convert it to GL's reciprocal before sample recovery.
    else if(g&&(f.coord||ssaa)&&((c->stat.vendor==0x8086&&c->stat.device==0x2a42)||
                               (c->stat.vendor==0x1414&&c->stat.device==0x8c)))
        ps+="lab_pixel.p.w=rcp(lab_pixel.p.w);";
    if(ssaa)ps+=center62(g?g->out:v.out,f.coord,f.derivatives,g||v.out.size()>30);
    if(f.coord){
        // Apply the origin and center only to the GLSL value, after physical
        // samples have been mapped to logical pixel coordinates.
        ps+="lab_coord=lab_pixel.p;";
        // An explicit SV_Depth uses the full hardware range. Reconstruct
        // window Z for FragCoord after interpolation. lab_clipZ97 has
        // already reflected clip Z for reversed depth ranges.
        if(f.depth)ps+="lab_coord.z=min(lab_view.z,lab_view.w)+abs(lab_view.w-lab_view.z)*lab_coord.z;";
        if(!f.upper100)ps+="lab_coord.y=lab_screen.x-lab_coord.y;";
        if(f.integer100)ps+="lab_coord.xy-=float2(0.5,0.5);";
    }
    if(ssaa)ps+="uint2 lab_xy=uint2(lab_sampleXY)&(lab_grid-1u);uint lab_bit=lab_xy.x+lab_grid.x*(lab_grid.y-1u-lab_xy.y);if(lab_n!=0u&&(lab_mask.y&(1u<<lab_bit))==0u)discard;";
    const auto& prod=g?g->out:v.out;
    for(auto& a:f.in)for(size_t j=0;j<prod.size();j++)if(a.name==prod[j].name)
        {
            string input="lab_pixel.v"+(j?std::to_string(j):"")+"."+string("xyzw",components(a.type));
            if(!g){if(a.type[0]=='i')input="asint("+input+")";else if(a.type[0]=='u')input="asuint("+input+")";}
            ps+=htype(a.type)+" "+a.name+"="+input+";";
        }
    ps+=Fragment121::locals(f);
    ps+=f.body;
    auto endAt=ps.size();
    // Explicit depth uses a unit viewport. Apply GL_DEPTH_CLAMP only
    // when requested, just before exporting the shader result.
    if(f.depth)ps+="lab_depthOut104=lab_flags[1].z!=0u?"
        "clamp(lab_depth,min(lab_view.z,lab_view.w),max(lab_view.z,lab_view.w)):lab_depth;";
    ps+=fragment121.stores();
    if(rgba||targetType[0]=="int4"||targetType[0]=="uint4")p.logicSource="Texture2D<float4> lab_dest:register(t20);\n"+ps+" uint4 A=uint4(round(saturate("+p.output+")*255.0)); uint4 B=uint4(round(lab_dest.Load(int3(int2(lab_pixel.p.xy),0))*255.0));";
    if(ssaa&&rgba)ps+="if((lab_mask.z&16u)!=0u&&float(lab_bit)+0.5>saturate("+p.output+".a)*lab_n)discard;if((lab_mask.z&32u)!=0u)"+p.output+".a=1.0;";
    if(depthPass)ps+=f.depth?" return lab_depthOut104;}":" return lab_pixel.p.z;}";
    else if(!target0)ps+=" return;}";
    else if(integerOutput)ps+=" return "+p.output+";}";
    else ps+=" return lab_mask.w!=0u?saturate("+p.output+"):"+p.output+";}";
    if(f.body.find("lab_main_exit")!=string::npos)ps=stageReturns(ps,ps.substr(endAt,ps.size()-endAt-1));
    auto vertexCode=[&]{return p.attrs.size()>14?dense167(p,vs):compile(vs,"vs_4_0",p.log);};
    if(checkStage==GL_VERTEX_SHADER)return !!vertexCode()&&(!p.wideVertex||!!compile(wideGS,"gs_4_0",p.log));
    if(checkStage==GL_FRAGMENT_SHADER)return !!compile(ps,"ps_4_0",p.log);
    if(!checkStage){
    auto bv=vertexCode();if(!bv)return false;
    auto bp=compile(ps,"ps_4_0",p.log);if(!bp)return false;
    if(!valid(c->dev->CreateVertexShader(bv->GetBufferPointer(),bv->GetBufferSize(),nullptr,&p.vs))||
       !valid(c->dev->CreatePixelShader(bp->GetBufferPointer(),bp->GetBufferSize(),nullptr,&p.ps)))return bad("device shader creation");
    if(!direct.empty()){
        string message;
        auto fast=compile(direct,"ps_4_0",message);
        if(fast)c->dev->CreatePixelShader(fast->GetBufferPointer(),fast->GetBufferSize(),nullptr,&p.simplePS);
    }
    p.signature=bv;
    p.vertexSource98=used?std::move(vs):string{};
    }
    string header="[maxvertexcount(3)] void main(triangle LabV lab_input[3],inout TriangleStream<LabV> lab_stream){";
    if(g||!p.capture.empty()||p.wideVertex){
        string gs;
        if(g){
            int size=gsVertices(g->primitive);
            string shape=size==1?"point":size==2?"line":size==4?"lineadj":size==6?"triangleadj":"triangle";
            string stream=g->emitted==GL_POINTS?"PointStream":g->emitted==GL_LINE_STRIP?"LineStream":"TriangleStream";
            string dim="["+std::to_string(size)+"]";
            // GLSL aggregate resource limits are checked at link. Compile the
            // unlinked stage for syntax and type checking within the physical
            // budget. No executable is created for an over-budget program.
            U count=checkStage?std::min(U(g->limit),gsTotal67/gsWidth67(*g)):U(g->limit);
            gs=preamble(p,*g)+"[maxvertexcount("+std::to_string(count)+")] void main("+shape+" LabV lab_input"+dim+",uint lab_primitive:SV_PrimitiveID,inout "+stream+"<LabG> lab_stream){float4 lab_pos;"+g->helperInit101;
            for(auto& a:g->in)for(size_t j=0;j<v.out.size();j++)if(a.name==v.out[j].name){
                gs+=htype(a.type)+" "+a.name+dim+"={";
                for(int n=0;n<size;n++){
                    string value="lab_input["+std::to_string(n)+"].v"+(j?std::to_string(j):"")+"."+string("xyzw",components(a.type));
                    gs+=string(n?",":"")+value;
                }
                gs+="};";
            }
            if(g->pointOut79)gs+="float lab_size79=1.0;";
            gs+=g->outputLocals77;
            for(auto& a:g->out)if(!a.token77)gs+=htype(a.type)+" "+a.name+";";
            string fields=exportIO67(g->out,"lab_g");
            if(g->clip68){gs+=clipInit68;fields+=emitClip68("lab_g",true);}
            if(gsCarryW67(*g))fields+="lab_g.lab_w=lab_pos.w;";
            if(g->layer){gs+="int lab_layer;";fields+="lab_g.layer=uint(lab_layer);";}
            if(g->primitiveID){gs+="int lab_primitiveOut;";fields+="lab_g.primitive=uint(lab_primitiveOut);";}
            string body=g->body;
            for(size_t at=0;(at=body.find("lab_gs_export",at))!=string::npos;at+=fields.size())
                body.replace(at,sizeof("lab_gs_export")-1,fields);
            gs+=body+"}";
        }else if(p.wideVertex)gs=wideGS;
        else gs=passSource68(3);
        auto b=compile(gs,"gs_4_0",p.log);if(!b)return false;if(checkStage==GL_GEOMETRY_SHADER)return true;
        // Stream output needs one record per GL vertex, independent of raster expansion.
        auto raster79=b;
        p.gsPoint79=g&&g->emitted==GL_POINTS;
        if(p.gsPoint79){
            string quad=gs;
            const U rasterWidth=gsWidth67(*g)-g->pointOut79+gsCarryW67(*g)+(p.pointCoord?2u:0u);
            const bool replay=rasterWidth*4u*g->limit>gsTotal67;
            if(replay&&!pointShader88(p,*g,gs,quad))return false;
            if(!replay)p.points88.original=b;
            auto change=[&](string from,string to){
                size_t at=0;while((at=quad.find(from,at))!=string::npos){quad.replace(at,from.size(),to);at+=to.size();}
            };
            change("PointStream<LabG>","TriangleStream<LabG>");
            // Only the raster stream has corners. The capture shader keeps the original vertex.
            if(p.pointCoord){
                // SM4 packs by declaration order. Match the PS input following
                // LabV (position, varyings and reciprocal W), before system IDs.
                auto record=quad.find("struct LabG{");
                if(record==string::npos)return bad("geometry output layout");
                auto at=quad.find('}',record);
                for(const char* field:{"uint layer:SV_RenderTargetArrayIndex;","uint primitive:SV_PrimitiveID;"})
                    at=std::min(at,quad.find(field,record));
                if(at==string::npos)return bad("geometry output boundary");
                quad.insert(at,"float2 uv81:LABUV;");
            }
            string diameter81=g->pointOut79?"clamp(lab_size79,1.0,64.0)":"1.0";
            string coord81=p.pointCoord?"lab_g.uv81=corner79*float2(0.5,prm79.z<0?-0.5:0.5)+0.5;":"";
            const int outputs=replay?1:g->limit;
            change("maxvertexcount("+std::to_string(outputs)+")","maxvertexcount("+std::to_string(outputs*4)+")");
            change("lab_stream.Append(lab_g);",
                "float4 center79=lab_g.p;float3 prm79=asfloat(lab_clipMask.yzw);"
                "float radius79=prm79.x>0.0?prm79.x:"+diameter81+";"
                "[unroll]for(int i79=0;i79<4;i79++){float2 corner79=float2(i79&1,i79/2)*2-1;"
                "lab_g.p.xy=center79.xy+corner79*abs(prm79.yz)*center79.w*radius79;"+coord81+
                "lab_stream.Append(lab_g);}lab_stream.RestartStrip();");
            raster79=compile(quad,"gs_4_0",p.log);if(!raster79)return false;
        }
        if((g||p.wideVertex)&&!valid(c->dev->CreateGeometryShader(raster79->GetBufferPointer(),raster79->GetBufferSize(),nullptr,&p.gs)))return bad("geometry device creation");
        if(!p.capture.empty()){
            auto tri68=b;
            for(int k=g?2:0;k<3;++k){
                auto& variant=p.captureStages[k];
                b=tri68;
                if(k<2){b=compile(passSource68(k+1),"gs_4_0",p.log);if(!b)return false;}
                D3D11_SO_DECLARATION_ENTRY decl[maxOutputs66]{};UINT stride[maxSlots66]{};
                bool separate=p.streamMode==GL_SEPARATE_ATTRIBS;U count=U(p.linkedCapture.size());
                if(separate&&count>maxSlots66)return bad("separate feedback slot limit");
                U first[maxOutputs66]{},total=0;
                for(U i=0;i<count;++i){
                    auto& x=p.linkedCapture[i];U slot=separate?i:0;
                    first[i]=total;
                    if(x.entries>maxOutputs66-total)return bad("feedback declaration limit");
                    for(U j=0;j<x.entries;++j)
                        decl[total++]={0,(!g&&k>0&&saved117(x.semantic+j))?"LABORIG":"TEXCOORD",x.semantic+j,0,BYTE(x.width/x.entries),BYTE(slot)};
                    stride[slot]+=4*x.width;
                }
                auto hr=c->dev->CreateGeometryShaderWithStreamOutput(b->GetBufferPointer(),b->GetBufferSize(),decl,total,stride,separate?count:1,0,nullptr,&variant.stream);
                // Some FL10 providers reject mixed-width, multi-slot SO. Keep
                // the same compiled GS and build one stream declaration per slot.
                if(FAILED(hr)&&separate&&count>1){
                    for(U i=0;i<count;i++){
                        U entries=p.linkedCapture[i].entries;
                        for(U j=0;j<entries;++j)decl[first[i]+j].OutputSlot=0;
                        auto each=c->dev->CreateGeometryShaderWithStreamOutput(b->GetBufferPointer(),b->GetBufferSize(),&decl[first[i]],entries,stride+i,1,0,nullptr,&variant.splitStream[i]);
                        if(!valid(each))return bad("single-slot stream creation");
                    }
                    variant.stream=variant.splitStream[0];hr=S_OK;
                }
                if(!valid(hr))return bad("stream-output geometry creation");
            }
        }
    }
    if(p.flat)for(U i:{0u,2u}){
        string gs=interface5(v.out,"LabV")+header+"LabV lab_f;[unroll]for(int i=0;i<3;i++){lab_f=lab_input[i];";
        for(size_t j=0;j<v.out.size();j++)if(v.out[j].flat){
            string field=".v"+(j?std::to_string(j):"");gs+="lab_f"+field+"=lab_input["+std::to_string(i)+"]"+field+";";
        }
        gs+="lab_stream.Append(lab_f);}}";
        auto b=compile(gs,"gs_4_0",p.log);if(!b)return false;if(checkStage==GL_GEOMETRY_SHADER)return true;
        Ptr<GS>& shader=i?p.last:p.first;
        if(!valid(c->dev->CreateGeometryShader(b->GetBufferPointer(),b->GetBufferSize(),nullptr,&shader)))return bad("flat shader");
    }
    if(traceOn65)trace65("decision","glsl-linked",int(p.locations.size()),!!g,int(p.capture.size()));
    return p.linked=true;
}
}
