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
 if(k=="invalid"){
    for(auto x:{"-1","3","0.5","index85","true","1/0"}){
        negative85("#version 150\nuniform sampler2D a[3];uniform int index85;out vec4 c;void main(){c=texture(a["+string(x)+"],vec2(0.5));}");
    }
    puts("PASS sampler85 invalid");return 0;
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
 drop(p);ok("teardown");printf("PASS sampler85 %s\n",k.c_str());
}
