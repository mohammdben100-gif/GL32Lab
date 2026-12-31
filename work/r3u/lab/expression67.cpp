#define INCLUDE64
#include "feature63.cpp"
#undef main
static int failures;
static void reject67(const char *expr){
    string text="#version 150 core\nout vec4 c;void main(){"+string(expr)+" c=vec4(1.);}";
    const char *src=text.c_str();
    U sh=FN(CREATESHADER,CreateShader)(GL_FRAGMENT_SHADER);
    FN(SHADERSOURCE,ShaderSource)(sh,1,&src,nullptr);
    FN(COMPILESHADER,CompileShader)(sh);
    int status=0;
    FN(GETSHADERIV,GetShaderiv)(sh,GL_COMPILE_STATUS,&status);
    char log[256]={};
    FN(GETSHADERINFOLOG,GetShaderInfoLog)(sh,sizeof(log),nullptr,log);
    FN(DELETESHADER,DeleteShader)(sh);ok("negative");
    printf("%s %s %s\n",status?"ACCEPTED INVALID":"rejected",expr,log);
    if(status||!log[0])++failures;
}
int main(int argc,char**argv){
    SetErrorMode(3);setbuf(stdout,nullptr);require(argc==2,"args");Window w;require(wglMakeCurrent(w.dc,w.rc),"context");
    dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"D3D11");string mode=argv[1];setup();
    if(mode=="reject"){
        for(auto e:{"uint v=1u & 3;","int v=1 | 3u;","uint v=1u ^ (1+2);","int v=4;v%=3u;",
                    "uint v=2u;v^=3;","uint v=2u;v<<=uvec2(1u);","int v=1 << 2.0;",
                    "int v=~true;","bool v=(uvec2(1u)==1u);","bool v=1 ^^ true;",
                    "bool v=true ^ ^ false;","bool v=true ^/**/^ false;"})reject67(e);
    }else{
        string expr;
        if(mode=="shift")expr=R"(
            int a=int(seed); uint b=seed;
            int v=a >> 16u; a >>= 31u;
            b >>= 1;
            c=vec4(float(v==-32768),float(a==-1),float(b==0x40000003u),1.);)";
        else if(mode=="shape")expr=R"(
            ivec3 a=ivec3(int(seed),-1,8);
            a >>= uvec3(1u,31u,2u);
            bool eq=a==ivec3(-1073741821,-1,2);
            bool ne=a!=ivec3(-1073741821,-1,3);
            c=vec4(float(eq),float(ne),float(a.y==-1),1.);)";
        else if(mode=="logic")expr=R"(
            bool a=(seed & 1u)==0u;
            bool b=false || true ^^ true && false;
            bool d=false ^^ a ^^ false;
            c=vec4(float(a),float(b),float(d),1.);)";
        else if(mode=="macros")expr=R"(
            // ^^ 
            bool a=(seed & 1u)==0u;
            bool b=XOR(a,false);
            bool d=a^^false; /* ^^ */
            c=vec4(float(a),float(b),float(d),1.);)";
        else if(mode=="flow")expr=R"(
            uint x=seed;int i=0;
            do{switch(i){case 0:x^=7u;break;case 1:x|=1u;break;default:x&=0x80000000u;}++i;}while(i<3);
            c=vec4(float(x==0x80000000u),float((seed>>31)==1u),float((~seed)==0x7ffffff9u),1.);)";
        else require(false,"mode");
        string fs="#version 150 core\n";
        if(mode=="macros")fs+="#define lab_logical_xor67 42\n#define XOR(A,B) ((A) ^^ (B))\n";
        fs+="uniform uint seed;out vec4 c;void main(){"+expr+"}";
        U p=program(v4,fs.c_str());
        FN(UNIFORM1UI,Uniform1ui)(location5(p,"seed"),0x80000006u);
        zero4();draw5();pixel(20,34,255,255,255);drop(p);
    }
    glFinish();ok("final");printf("%s %s\n",failures?"FAIL":"PASS",argv[1]);return failures?1:0;
}
