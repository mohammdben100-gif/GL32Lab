#define GL32_APP_TEST
#include "probe5.cpp"
#undef main
static void reject72(const string& type,const string& body){
    string text="#version 150 core\nuniform "+type+" img;uniform int i;out vec4 c;void main(){c=vec4("+body+");}";
    const char* src=text.c_str();U sh=FN(CREATESHADER,CreateShader)(GL_FRAGMENT_SHADER);
    FN(SHADERSOURCE,ShaderSource)(sh,1,&src,nullptr);FN(COMPILESHADER,CompileShader)(sh);
    int status=0;char log[256]={};FN(GETSHADERIV,GetShaderiv)(sh,GL_COMPILE_STATUS,&status);
    FN(GETSHADERINFOLOG,GetShaderInfoLog)(sh,sizeof(log),nullptr,log);FN(DELETESHADER,DeleteShader)(sh);ok("negative");
    printf("negative %s %s compiled=%d %s\n",type.c_str(),body.c_str(),status,log);
    require(!status&&log[0],"reject with log");
}
int main(int argc,char**argv){
    SetErrorMode(3);setbuf(stdout,nullptr);Window w;
    require((argc==2||argc==3)&&wglMakeCurrent(w.dc,w.rc),"context");dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"D3D11");setup();
    bool filtered=argc==3;
    if(string(argv[1])=="reject"){
        reject72("sampler2DShadow","texelFetch(img,ivec2(1),0)");
        reject72("samplerCubeShadow","textureLod(img,vec4(1.0),0.0)");
        reject72("sampler2DArrayShadow","textureProj(img,vec4(1.0))");
        reject72("sampler2DRectShadow","textureLod(img,vec3(1.0),0.0)");
        reject72("sampler1DArrayShadow","textureOffset(img,vec3(1.0),i)");
        reject72("sampler1DShadow","textureOffset(img,vec3(1.0),8)");
        reject72("sampler2DShadow","texture(img,vec2(0.0))");
        reject72("sampler2DShadow","texture(img,vec4(0.0))");
        puts("PASS invalid shadow calls");return 0;
    }
    string shape=argv[1];bool a=shape=="1D",b=shape=="1DArray",d=shape=="2DArray",r=shape=="2DRect",cube=shape=="Cube";
    E t=a?GL_TEXTURE_1D:b?GL_TEXTURE_1D_ARRAY:d?GL_TEXTURE_2D_ARRAY:r?GL_TEXTURE_RECTANGLE:cube?GL_TEXTURE_CUBE_MAP:GL_TEXTURE_2D;
    string coord=a?"vec3(0.75,0.0,0.5)":b?"vec3(0.75,1.0,0.5)":d?"vec4(0.75,0.25,1.0,0.5)":
                 r?"vec3(1.5,0.5,0.5)":cube?"vec4(0.5,0.5,1.0,0.5)":"vec3(0.75,0.25,0.5)";
    string fs="#version 150 core\nuniform sampler"+shape+"Shadow img;out vec4 c;void main(){";
    fs+=string(a?"int":d?"ivec3":"ivec2")+" z=textureSize(img"+(r?"":",0")+");float v=texture(img,"+coord+");";
    fs+=string("if(")+(a?"z!=2":d?"z.x!=2||z.y!=2||z.z!=2":"z.x!=2||z.y!=2")+
        ")v=0.5;c=vec4(1.0-v,v,0.0,1.0);}";
    if(filtered){
        string coord2=a?"vec3(0.5,0.0,0.5)":b?"vec3(0.5,1.0,0.5)":d?"vec4(0.5,0.25,1.0,0.5)":
                      r?"vec3(1.0,0.5,0.5)":cube?"vec4(0.0,0.5,1.0,0.5)":"vec3(0.5,0.25,0.5)";
        string grad=a||b?"0.0":cube?"vec3(0.0)":"vec2(0.0)";
        fs="#version 150 core\nuniform sampler"+shape+"Shadow img;out vec4 c;void main(){float v=texture(img,"+coord2+
            ");float g=textureGrad(img,"+coord2+","+grad+","+grad+");";
        if(a||b||(!r&&!cube&&!d))fs+="float u=textureLod(img,"+coord2+",0.0);";
        else if(r)fs+="float u=textureProj(img,vec4(2.0,1.0,1.0,2.0));";
        else if(d)fs+="float u=textureOffset(img,vec4(0.0,0.25,1.0,0.5),ivec2(1,0));";
        else fs+="float u=g;";
        fs+="c=vec4(v,g,u,1.0);}";
    }
    U p=program(v4,fs),tex;glGenTextures(1,&tex);glBindTexture(t,tex);ok("bind");
    glTexParameteri(t,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(t,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    I v=-1;glGetTexParameteriv(t,GL_TEXTURE_COMPARE_MODE,&v);require(v==GL_NONE,"default mode");
    glGetTexParameteriv(t,GL_TEXTURE_COMPARE_FUNC,&v);require(v==GL_LEQUAL,"default func");
    glTexParameteri(t,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);ok("compare");
    glTexParameteri(t,GL_TEXTURE_COMPARE_FUNC,GL_LINEAR);require(glGetError()==GL_INVALID_ENUM,"invalid func");
    glGetTexParameteriv(t,GL_TEXTURE_COMPARE_FUNC,&v);require(v==GL_LEQUAL,"preserved func");
    for(int f=0;f<(cube?6:1);++f){
        float data[8]={};if(!cube||f==4)data[b?3:d?5:1]=0.75f;
        E face=cube?GL_TEXTURE_CUBE_MAP_POSITIVE_X+f:t;
        if(a)glTexImage1D(t,0,GL_DEPTH_COMPONENT24,2,0,GL_DEPTH_COMPONENT,GL_FLOAT,data);
        else if(d)FN(TEXIMAGE3D,TexImage3D)(t,0,GL_DEPTH_COMPONENT24,2,2,2,0,GL_DEPTH_COMPONENT,GL_FLOAT,data);
        else glTexImage2D(face,0,GL_DEPTH_COMPONENT24,2,2,0,GL_DEPTH_COMPONENT,GL_FLOAT,data);
        ok("depth upload");
        glGetTexLevelParameteriv(face,0,GL_TEXTURE_DEPTH_SIZE,&v);ok("depth size");require(v==24,"depth bits");
        float out[8]={};glGetTexImage(face,0,GL_DEPTH_COMPONENT,GL_FLOAT,out);ok("depth download");
        for(int j=0;j<(a?2:d?8:4);j++)require(fabs(out[j]-data[j])<0.0000001,"depth bytes");
    }
    if(filtered){
        glTexParameteri(t,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(t,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(t,GL_TEXTURE_COMPARE_FUNC,GL_LESS);ok("linear state");
        zero4();draw5();pixel(29,49,128,128,128);
        unsigned short low=0;
        if(a)glTexSubImage1D(t,0,1,1,GL_DEPTH_COMPONENT,GL_UNSIGNED_SHORT,&low);
        else if(d)FN(TEXSUBIMAGE3D,TexSubImage3D)(t,0,1,0,1,1,1,1,GL_DEPTH_COMPONENT,GL_UNSIGNED_SHORT,&low);
        else glTexSubImage2D(cube?GL_TEXTURE_CUBE_MAP_POSITIVE_Z:t,0,1,b?1:0,1,1,GL_DEPTH_COMPONENT,GL_UNSIGNED_SHORT,&low);
        ok("replace one depth texel");
        glClearColor(1,1,1,1);glClear(GL_COLOR_BUFFER_BIT);draw5();pixel(29,49,0,0,0);
    }else for(E op=GL_NEVER;op<=GL_ALWAYS;op++){
        glTexParameteri(t,GL_TEXTURE_COMPARE_FUNC,op);glGetTexParameteriv(t,GL_TEXTURE_COMPARE_FUNC,&v);ok("func");require(E(v)==op,"func value");
        bool pass=op==GL_LESS||op==GL_LEQUAL||op==GL_NOTEQUAL||op==GL_ALWAYS;
        zero4();draw5();pixel(29,49,pass?0:255,pass?255:0,0);
    }
    glDeleteTextures(1,&tex);drop(p);ok("cleanup");printf("PASS sampler%sShadow\n",shape.c_str());
}
