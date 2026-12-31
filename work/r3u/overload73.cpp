#define GL32_APP_TEST
#include "lab/probe5.cpp"
#undef main
// GLSL 1.50 texture and texelFetch coordinate-width properties.
// The oracle uses the signature table, independent of the lowerer's
// dimension calculation. Test every scalar/vector width using a named
// argument as well as an expression, exposing implicit HLSL truncation.
struct Signature73 {const char* kind;int width;const char* suffix;};
static const Signature73 regular[]={
    {"1D",1,nullptr},{"2D",2,nullptr},{"3D",3,nullptr},{"Cube",3,nullptr},{"2DRect",2,nullptr},
    {"1DArray",2,nullptr},{"2DArray",3,nullptr},{"Buffer",1,""},{"2DMS",2,",0"},{"2DMSArray",3,",0"}
};
static const Signature73 depth[]={
    {"1DShadow",3,nullptr},{"2DShadow",3,nullptr},{"CubeShadow",4,nullptr},
    {"2DRectShadow",3,nullptr},{"1DArrayShadow",3,nullptr},{"2DArrayShadow",4,nullptr}
};
static int cases73,fail73;
static void property73(const string& st,const Signature73& sig,int width,bool variable){
    bool fetch=sig.suffix!=nullptr;
    string type=width==1?(fetch?"int":"float"):string(fetch?"ivec":"vec")+std::to_string(width);
    string ctor=type+(fetch?"(0)":"(0.25)");
    string coord=variable?"pos":ctor;
    string call=fetch?"texelFetch(img,"+coord+sig.suffix+")":"texture(img,"+coord+")";
    string text="#version 150 core\nuniform "+st+" img;out vec4 c;void main(){"+
        (variable?type+" pos="+ctor+";":"")+"c=vec4("+call+");}";
    const char* src=text.c_str();U sh=FN(CREATESHADER,CreateShader)(GL_FRAGMENT_SHADER);
    FN(SHADERSOURCE,ShaderSource)(sh,1,&src,nullptr);FN(COMPILESHADER,CompileShader)(sh);
    int status=0;char log[512]={};FN(GETSHADERIV,GetShaderiv)(sh,GL_COMPILE_STATUS,&status);
    FN(GETSHADERINFOLOG,GetShaderInfoLog)(sh,sizeof(log),nullptr,log);FN(DELETESHADER,DeleteShader)(sh);ok("compile or reject");
    ++cases73;
    if(!!status!=(width==sig.width)||(!status&&!log[0])){
        ++fail73;printf("mismatch %s %s var=%d compiled=%d expected=%d %.180s\n",st.c_str(),type.c_str(),variable,status,width==sig.width,log);
    }
}
static int project74(string kind,string dim,string op){
    bool line=dim=="1D",vol=dim=="3D",rect=dim=="2DRect",real=kind=="f",sign=kind=="i";
    E target=line?GL_TEXTURE_1D:vol?GL_TEXTURE_3D:rect?GL_TEXTURE_RECTANGLE:GL_TEXTURE_2D;
    string sampler=(real?"":kind)+"sampler"+dim;
    string fs="#version 150 core\nuniform "+sampler+" img;out vec4 c;void main(){bool pass=true;";
    int checks=0;
    for(string fn:{"textureProj","textureProjGrad","textureProjOffset","textureProjGradOffset","textureProjLod","textureProjLodOffset","textureGradOffset","textureLodOffset","textureOffset"}){
        if(op!="all"&&op!=fn)continue;
        bool proj=fn.find("Proj")!=string::npos,offset=fn.find("Offset")!=string::npos;
        if(rect&&fn.find("Lod")!=string::npos)continue;
        for(int wide=0;wide<=(proj&&!vol?1:0);++wide){
            string q=line?(wide?"vec4(0.75,0.5,0.25,2.0)":"vec2(0.75,2.0)"):vol?"vec4(0.75,1.25,1.75,2.0)":
                rect?(wide?"vec4(3.0,5.0,9.0,2.0)":"vec3(3.0,5.0,2.0)"):(wide?"vec4(0.75,1.25,9.0,2.0)":"vec3(0.75,1.25,2.0)");
            if(!proj)q=line?"0.375":vol?"vec3(0.375,0.625,0.875)":rect?"vec2(1.5,2.5)":"vec2(0.375,0.625)";
            string g=line?"0.0":vol?"vec3(0.0)":"vec2(0.0)";
            string call=fn+"(img,"+q;
            if(fn.find("Grad")!=string::npos)call+=","+g+","+g;
            if(fn.find("Lod")!=string::npos)call+=",0.0";
            if(offset)call+=line?",1":vol?",ivec3(1,-1,-1)":",ivec2(1,-1)";
            call+=")";
            int at=offset?(line?2:vol?38:6):(line?1:vol?57:9);
            string expected=real?std::to_string(at+1)+".0":sign?std::to_string(-1700000000-at):std::to_string(4294967295u-U(at))+"u";
            fs+="pass=pass&&("+call+".x=="+expected+");";++checks;
        }
    }
    require(checks>0,"nonempty projective set");
    fs+="c=pass?vec4(0.0,1.0,0.0,1.0):vec4(1.0,0.0,0.0,1.0);}";
    printf("probe %s %s %d\n",sampler.c_str(),op.c_str(),checks);
    U p=program(v4,fs),tex=0;
    glGenTextures(1,&tex);glBindTexture(target,tex);
    glTexParameteri(target,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(target,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    U raw[256]={};float fp[256]={};
    for(U i=0;i<64;i++){raw[4*i]=sign?U(-1700000000)-i:~0u-i;fp[4*i]=float(i+1);}
    E fmt=real?GL_RGBA:GL_RGBA_INTEGER,ty=real?GL_FLOAT:sign?GL_INT:GL_UNSIGNED_INT;
    E internal=real?GL_RGBA32F:sign?GL_RGBA32I:GL_RGBA32UI;
    const void* data=real?(void*)fp:(void*)raw;
    if(line)glTexImage1D(target,0,internal,4,0,fmt,ty,data);
    else if(vol)FN(TEXIMAGE3D,TexImage3D)(target,0,internal,4,4,4,0,fmt,ty,data);
    else glTexImage2D(target,0,internal,4,4,0,fmt,ty,data);
    ok("texture data");zero4();draw5();pixel(31,37,0,255,0);
    glDeleteTextures(1,&tex);drop(p);ok("cleanup");printf("PASS projective %s %d\n",sampler.c_str(),checks);return 0;
}
int main(int argc,char**argv){
    SetErrorMode(3);setbuf(stdout,nullptr);Window w;
    require((argc==2||argc==4)&&wglMakeCurrent(w.dc,w.rc),"context");dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"D3D11");setup();
    if(argc==4)return project74(argv[1],argv[2],argv[3]);
    string group=argv[1];
    for(int width=1;width<=4;width++)for(bool variable:{false,true}){
        if(group=="shadow")for(auto sig:depth)property73(string("sampler")+sig.kind,sig,width,variable);
        else for(auto sig:regular)property73((group=="float"?"":group)+"sampler"+sig.kind,sig,width,variable);
    }
    printf("group=%s cases=%d mismatches=%d\n",group.c_str(),cases73,fail73);
    require(!fail73&&cases73==(group=="shadow"?48:80),"GLSL coordinate resolution");puts("PASS GLSL overload width");
}
