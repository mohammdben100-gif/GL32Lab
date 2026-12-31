#define GL32_APP_TEST
#include "lab/probe5.cpp"
#undef main
static void negative85(const string& src){
 U id=FN(CREATESHADER,CreateShader)(GL_FRAGMENT_SHADER);
 const char* t=src.c_str();FN(SHADERSOURCE,ShaderSource)(id,1,&t,nullptr);FN(COMPILESHADER,CompileShader)(id);
 int q=1;FN(GETSHADERIV,GetShaderiv)(id,GL_COMPILE_STATUS,&q);require(!q,"illegal sampler index accepted");FN(DELETESHADER,DeleteShader)(id);
}
int main(int argc,char**argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;require(argc==2&&wglMakeCurrent(w.dc,w.rc),"bootstrap");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"hardware");setup();
 string k=argv[1];
 if(k=="arrayInvalid"){
    for(string formal:{"sampler2D s[2]","usampler2D s[3]","sampler2D s"}){
        negative85("#version 150\nuniform sampler2D a[3];vec4 readArg("+formal+"){return vec4(0.0);}out vec4 c;void main(){c=readArg(a);}");
    }
    negative85("#version 150\nuniform sampler2D a[3];uniform int j;vec4 readArg(sampler2D s[3]){return texelFetch(s[j],ivec2(0),0);}out vec4 c;void main(){c=readArg(a);}");
    puts("PASS helper95 arrayInvalid");return 0;
 }
 if(k=="types"){
    string head="#version 150\nuniform isampler2D image;out vec4 color;";
    negative85(head+"vec4 readArg(ivec2 q,sampler2D img){return texelFetch(img,q,0);}void main(){color=readArg(ivec2(0),image);}");
    negative85(head+"ivec4 readArg(out isampler2D img){return texelFetch(img,ivec2(0),0);}void main(){color=vec4(readArg(image));}");
    negative85(head+"ivec4 readArg(isampler2D img){return texelFetch(img,ivec2(0),0);}void main(){int image=0;color=vec4(readArg(image));}");
    puts("PASS helper95 types");return 0;
 }
 if(k=="invalid"){
    for(auto x:{"-1","3","0.5","index85","true","1/0"}){
        negative85("#version 150\nuniform sampler2D a[3];uniform int index85;out vec4 c;void main(){c=texture(a["+string(x)+"],vec2(0.5));}");
    }
    puts("PASS helper95 invalid");return 0;
 }
 bool sign=k=="signed",uns=k=="unsigned",integer=sign||uns,common=k=="shared",sparse=k=="sparse",expr=k=="expr",collision=k=="collision";
 string sam=sign?"isampler2D":uns?"usampler2D":"sampler2D";
 string decl="uniform "+sam+" images["+(expr?"1+2":"3")+"];";
 string head="#version 150\n";
 string vs=common?head+decl+"in vec2 pos;void main(){float s=texelFetch(images[1],ivec2(0),0).x;gl_Position=vec4(pos,0.0,s>0.49&&s<0.51?1.0:0.0);}":v4;
 string fs=head+decl+(collision?"uniform sampler1D alt;":"")+"out vec4 c;void main(){";
 if(integer){
    string f=sign?"-2147483647":"4294967295u";
    fs+="bool b=texelFetch(images[0],ivec2(0),0).x=="+f+"&&texelFetch(images[1],ivec2(0),0).x=="+(sign?"-37":"37u")+"&&texelFetch(images[2],ivec2(0),0).x=="+(sign?"763":"763u")+";c=b?vec4(0.25,0.5,0.75,1.0):vec4(1.0);";
 }else{
    fs+="c=vec4(texelFetch(images[0],ivec2(0),0).x,";
    fs+=sparse||common?"0.5,":"texelFetch(images[1],ivec2(0),0).x,";
    fs+="texelFetch(images["+string(expr?"images.length()-1":"2")+"],ivec2(0),0).x,1.0);";
    if(collision)fs+="c+=texelFetch(alt,0,0);";
 }
 string ret=sign?"ivec4":uns?"uvec4":"vec4";
 if(k=="global"){
    fs.insert(fs.find("out vec4 c;"),"vec4 fromGlobal(ivec2 q){return texelFetch(images[0],q,0);}");
    string old="texelFetch(images[0],ivec2(0),0)";
    fs.replace(fs.find(old),old.size(),"fromGlobal(ivec2(0))");
 }else if(k=="array"||k=="arrayNested"||k=="arrayExpr"){
    fs=head+decl;
    if(k=="arrayNested")fs+="vec4 innerSample(sampler2D x){return texelFetch(x,ivec2(0),0);}";
    fs+="vec4 readAll(ivec2 uv,const in sampler2D s["+string(k=="arrayExpr"?"1+2":"3")+"]){return vec4(";
    fs+=k=="arrayNested"?"innerSample(s[0]).x,innerSample(s[1]).x,innerSample(s[2]).x":
       "texelFetch(s[0],uv,0).x,texelFetch(s[1],uv,0).x,texelFetch(s[s.length()-1],uv,0).x";
    fs+=",1.0);}out vec4 c;void main(){c=readAll(ivec2(0),images);";
 }else if(k=="two"){
    fs=head+decl+"vec3 joinImages(sampler2D a,ivec2 q, in sampler2D b, sampler2D d){"
       "return vec3(texelFetch(a,q,0).x,texelFetch(b,q,0).x,texelFetch(d,q,0).x);}"
       "out vec4 c;void main(){c=vec4(joinImages(images[0],ivec2(0,0),images[1],images[2]),1.0);";
 }else{
    for(int j=0;j<3;j++){
       string key="texelFetch(images["+std::to_string(j)+"],ivec2(0),0)";
       auto i=fs.find(key);require(i!=string::npos,"call site");
       string image="images["+std::to_string(j)+"]";
       string args=k=="second"?"ivec2(0,0),"+image:k=="only"?image:image+",ivec2(0)";
       fs.replace(i,key.size(),"fromImage("+args+")");
    }
    string fun=ret+" fromImage(in "+sam+" source, ivec2 q){return texelFetch(source,q,0);}";
    if(k=="second")fun="vec4 fromImage(ivec2 q,const in sampler2D source){return texelFetch(source,q,0);}";
    if(k=="only")fun="vec4 fromImage(sampler2D source){return texelFetch(source,ivec2(0),0);}";
    if(k=="shadow")fun="vec4 fromImage(in sampler2D source,ivec2 q){{int source=1;if(source!=1)return vec4(0.0);}return texelFetch(source,q,0);}";
    if(k=="nested")fun="vec4 readInner(ivec2 p,sampler2D x){return texelFetch(x,p,0);}vec4 fromImage(in sampler2D source,ivec2 q){return readInner(q,source);}";
    if(k=="overloaded")fun+="vec4 fromImage(in usampler2D source,ivec2 q){return vec4(texelFetch(source,q,0));}";
    fs.insert(fs.find("out vec4 c;"),fun);
 }
 U p=program(vs,fs+"}");FN(USEPROGRAM,UseProgram)(p);
 I base=location5(p,"images");require(base==location5(p,"images[0]")&&base+2==location5(p,"images[2]")&&FN(GETUNIFORMLOCATION,GetUniformLocation)(p,"images[3]")==-1,"array locations");
 I n=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_ACTIVE_UNIFORMS,&n);require(n==(collision?2:1),"logical active count");
 bool seen=false;
 for(I a=0;a<n;a++){
    char name[64]={};E t=0;I len=0;FN(GETACTIVEUNIFORM,GetActiveUniform)(p,a,64,nullptr,&len,&t,name);
    if(!strcmp(name,"images[0]")){require(len==3&&t==E(sign?GL_INT_SAMPLER_2D:uns?GL_UNSIGNED_INT_SAMPLER_2D:GL_SAMPLER_2D),"array metadata");seen=true;}
 }
 require(seen,"logical uniform name");
 I units[]={47,19,3};if(collision){
    FN(VALIDATEPROGRAM,ValidateProgram)(p);I status=1;FN(GETPROGRAMIV,GetProgramiv)(p,GL_VALIDATE_STATUS,&status);
    require(!status,"conflicting sampler targets");FN(UNIFORM1IV,Uniform1iv)(base,3,units);
    FN(VALIDATEPROGRAM,ValidateProgram)(p);FN(GETPROGRAMIV,GetProgramiv)(p,GL_VALIDATE_STATUS,&status);require(status,"distinct sampler units");
 }else{
    U ids[3];glGenTextures(3,ids);
    U values[3]={sign?0x80000001u:0xffffffffu,sign?U(-37):37,763};
    for(int j=0;j<3;j++){
        if(sparse&&j==1)continue;
        FN(ACTIVETEXTURE,ActiveTexture)(GL_TEXTURE0+units[j]);glBindTexture(GL_TEXTURE_2D,ids[j]);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        unsigned char v[]={static_cast<unsigned char>(64+64*j),0,0,255};
        if(integer)glTexImage2D(GL_TEXTURE_2D,0,sign?GL_R32I:GL_R32UI,1,1,0,GL_RED_INTEGER,sign?GL_INT:GL_UNSIGNED_INT,values+j);
        else glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,v);
    }
    FN(UNIFORM1IV,Uniform1iv)(base,3,units);ok("set array");
    for(int i=0;i<3;i++){I r=-1;FN(GETUNIFORMIV,GetUniformiv)(p,base+i,&r);require(r==units[i],"unit roundtrip");}
    I bad[]={21,48,2};FN(UNIFORM1IV,Uniform1iv)(base,3,bad);require(glGetError()==GL_INVALID_VALUE,"invalid unit");
    I saved=-1;FN(GETUNIFORMIV,GetUniformiv)(p,base,&saved);require(saved==47,"atomic unit upload");
    zero4();draw5();pixel(21,63,64,128,integer?191:192);
    if(!integer){FN(UNIFORM1I,Uniform1i)(base+2,47);zero4();draw5();pixel(21,63,64,128,64);}
    glDeleteTextures(3,ids);
 }
 drop(p);ok("teardown");printf("PASS helper95 %s\n",k.c_str());
}
