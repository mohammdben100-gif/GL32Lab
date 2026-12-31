#pragma once
// One-to-one primitive emission is a per-vertex operation. Prove that
// property before fusing the stage. Other topologies require a real GS.
namespace glsl{
static Result geometry64(const string& src){
 std::vector<string> t;int line=1;std::vector<int> lines;
 for(size_t i=0;i<src.size();){
 char c=src[i];
 if(isspace((unsigned char)c)){if(c=='\n')line++;i++;continue;}
 if(c=='/'&&i+1<src.size()&&src[i+1]=='/'){while(i<src.size()&&src[i]!='\n')++i;continue;}
 size_t j=i++;if(ident(c)||isdigit((unsigned char)c))while(i<src.size()&&(ident(src[i])||isdigit((unsigned char)src[i])))i++;
 t.push_back(src.substr(j,i-j));lines.push_back(line);
 }
 size_t k=0;
 auto fail=[&](const string& message){
  int n=k<t.size()?lines[k]:line;
  return Result{"#version 120\n#error geometry_not_lowerable\n","Geometry line "+std::to_string(n)+": "+message+"\nOriginal: "+sourceLine64(src,n)+"\nGenerated: #error geometry_not_lowerable",true};
 };
 auto take=[&](const char* value){if(k>=t.size()||t[k]!=value)return false;++k;return true;};
 if(!take("#")||!take("version")||!take("150"))return fail("expected GLSL 150");
 if(!take("core"))take("compatibility");
 for(auto v:{"layout","(","triangles",")","in",";","layout","(","triangle_strip",",","max_vertices","=","3",")","out",";"})
 if(!take(v))return fail("requires triangles to a three-vertex strip");
 string declarations,body;std::unordered_set<string> inputs;
 while(k<t.size()&&(t[k]=="in"||t[k]=="out")){
 bool in=t[k++]=="in";if(k+2>=t.size())return fail("interface");string type=t[k++],name=t[k++];
 if(type!="float"&&type!="vec2"&&type!="vec3"&&type!="vec4")return fail("expected floating varying");
 if(in){if(!take("[")||!take("]"))return fail("vertex input array");inputs.insert(name);}
 if(!take(";"))return fail("expected semicolon");declarations+="varying "+type+" "+name+";\n";
 }
 for(auto v:{"void","main","(",")","{","for","(","int"})if(!take(v))return fail("expected a single ordered emission loop");
 if(k>=t.size())return fail("index name");string index=t[k++];
 for(auto v:{"=","0",";"})if(!take(v))return fail("loop start");
 if(!take(index.c_str())||!take("<")||!take("3")||!take(";"))return fail("loop bounds");
 if(take("+")){if(!take("+")||!take(index.c_str()))return fail("increment");}
 else if(!take(index.c_str())||!take("+")||!take("+"))return fail("increment");
 if(!take(")")||!take("{"))return fail("loop body");
 bool pos=false;
 while(k<t.size()&&t[k]!="EmitVertex"){
 auto token=t[k++];
 if(token=="gl_in"||inputs.count(token)){
 if(!take("[")||!take(index.c_str())||!take("]"))return fail("cross-vertex dependency");
 if(token=="gl_in"){if(!take(".")||!take("gl_Position"))return fail("unsupported built-in");token="gl_Position";}
 }else if(token==index||token=="{"||token=="}"||token=="return"||token=="if"||token=="EndPrimitive"||(token.find("gl_")==0&&token!="gl_Position"))
 return fail("operation requires geometry hardware");
 if(token=="gl_Position"&&k<t.size()&&t[k]=="=")pos=true;
 body+=token;
 }
 if(!pos)return fail("missing position");
 for(auto v:{"EmitVertex","(",")",";","}","EndPrimitive","(",")",";","}"})if(!take(v))return fail("expected one emit per input, then EndPrimitive");
 if(k!=t.size())return fail("unexpected statements");
 Result result{"#version 120\n"+declarations+"void g32lab_geometry(){"+body+"}\n",{},true};
 result.meta.geometry=true;return result;
}
}
