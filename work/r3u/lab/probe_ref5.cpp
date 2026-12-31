#define main baselineMain
#include "probe3.cpp"
#undef main
static void checkFeature(E stage,const char* tag,const char* body){
    U id=GL(CREATESHADER)("glCreateShader")(stage);require(id!=0,"shader name");
    const char* source[]={"#version 150 core\n",body};
    GL(SHADERSOURCE)("glShaderSource")(id,2,source,nullptr);
    GL(COMPILESHADER)("glCompileShader")(id);
    I compiled=-1;GL(GETSHADERIV)("glGetShaderiv")(id,GL_COMPILE_STATUS,&compiled);
    char log[512]{};GL(GETSHADERINFOLOG)("glGetShaderInfoLog")(id,512,nullptr,log);
    for(auto& chr:log)if(chr=='\n'||chr=='\r')chr=' ';
    printf("feature=%s compile=%d diagnostic=%.180s\n",tag,compiled,log);
    if(!compiled)require(log[0],"diagnostic");
    GL(DELETESHADER)("glDeleteShader")(id);ok("feature");
}
static void more5(){
    string vs="#version 150 core\nin vec2 pos;void main(){gl_Position=vec4(pos,0.0,1.0);}";
    auto p=program(vs,"#version 150 core\nlayout(std140) uniform A{vec4 a;};layout(std140) uniform B{vec4 b;};out vec4 col;void main(){col=a+b;}");
    I n=0;GL(GETPROGRAMIV)("glGetProgramiv")(p,GL_ACTIVE_UNIFORM_BLOCKS,&n);require(n==2,"two blocks count");
    U b[2];GL(GENBUFFERS)("glGenBuffers")(2,b);F values[2][4]={{.25f,0,.125f,1},{0,.5f,.125f,0}};
    for(int i=0;i<2;i++){
        U index=GL(GETUNIFORMBLOCKINDEX)("glGetUniformBlockIndex")(p,i?"B":"A");
        require(index==U(i),"block index");
        GL(UNIFORMBLOCKBINDING)("glUniformBlockBinding")(p,index,5-i);
        GL(BINDBUFFER)("glBindBuffer")(GL_UNIFORM_BUFFER,b[i]);
        GL(BUFFERDATA)("glBufferData")(GL_UNIFORM_BUFFER,16,values[i],GL_STATIC_DRAW);
        GL(BINDBUFFERBASE)("glBindBufferBase")(GL_UNIFORM_BUFFER,5-i,b[i]);
    }
    glDrawArrays(GL_TRIANGLES,0,3);ok("multiple blocks");pixel(24,48,64,128,64);
    GL(UNIFORMBLOCKBINDING)("glUniformBlockBinding")(p,0,4);
    glDrawArrays(GL_TRIANGLES,0,3);pixel(24,48,0,255,64);
    drop(p);GL(DELETEBUFFERS)("glDeleteBuffers")(2,b);puts("two_blocks_render=PASS");
    U texture=0;glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_CUBE_MAP,texture);
    GLubyte colors[6][4]={{255,0,0,255},{0,255,0,255},{0,0,255,255},{255,0,255,255},{0,255,255,255},{255,255,0,255}};
    for(int i=0;i<6;i++)glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X+i,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,colors[i]);
    glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_MIN_FILTER,GL_NEAREST);ok("cube upload");
    p=program(vs,"#version 150 core\nuniform samplerCube shape;uniform vec3 ray;out vec4 col;void main(){col=texture(shape,ray);}");
    I index=GL(GETUNIFORMLOCATION)("glGetUniformLocation")(p,"ray");require(index>=0,"cube ray");
    for(int i=0;i<6;i++){
        F v[3]={};v[i/2]=(i&1)?-1.f:1.f;
        GL(UNIFORM3FV)("glUniform3fv")(index,1,v);glDrawArrays(GL_TRIANGLES,0,3);ok("cube fetch");
        pixel(18,75,colors[i][0],colors[i][1],colors[i][2]);
    }
    drop(p);glDeleteTextures(1,&texture);puts("cube_six_faces=PASS");
}
static void extra5(){
    U t=0;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);
    GLubyte color[]={181,39,215,255};
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,color);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    auto p=program("#version 150 core\nin vec2 pos;uniform sampler2D imageA;out vec4 shade;void main(){gl_Position=vec4(pos,0.0,1.0);shade=texelFetch(imageA,ivec2(0),0);}",
        "#version 150 core\nstruct Pair {vec3 rgb;float a;};in vec4 shade;out vec4 col;void main(){Pair item;item.rgb=shade.rgb;item.a=1.0;col=vec4(item.rgb,item.a);}");
    glClear(GL_COLOR_BUFFER_BIT);glDrawArrays(GL_TRIANGLES,0,3);ok("vertex texel fetch and struct");pixel(29,42,181,39,215);
    drop(p);glDeleteTextures(1,&t);puts("struct_vertex_fetch=PASS");
    p=GL(CREATEPROGRAM)("glCreateProgram")();
    U ids[]={shader(GL_VERTEX_SHADER,"#version 150 core\nvoid main(){gl_Position=vec4(0.010416667,0.010416667,0.0,1.0);}"),
        shader(GL_GEOMETRY_SHADER,"#version 150 core\nlayout(points) in;layout(points,max_vertices=1) out;void main(){gl_Position=gl_in[0].gl_Position;EmitVertex();EndPrimitive();}"),
        shader(GL_FRAGMENT_SHADER,"#version 150 core\nout vec4 col;void main(){col=vec4(0.0,1.0,0.5,1.0);}")};
    for(U id:ids){GL(ATTACHSHADER)("glAttachShader")(p,id);GL(DELETESHADER)("glDeleteShader")(id);}
    GL(LINKPROGRAM)("glLinkProgram")(p);auto get=GL(GETPROGRAMIV)("glGetProgramiv");I status=0;
    get(p,GL_LINK_STATUS,&status);require(status,"point GS link");
    get(p,GL_GEOMETRY_VERTICES_OUT,&status);require(status==1,"max vertices");
    get(p,GL_GEOMETRY_INPUT_TYPE,&status);require(status==GL_POINTS,"point input");
    get(p,GL_GEOMETRY_OUTPUT_TYPE,&status);require(status==GL_POINTS,"point output");
    GL(USEPROGRAM)("glUseProgram")(p);glClear(GL_COLOR_BUFFER_BIT);glDrawArrays(GL_POINTS,0,1);ok("point gs");
    pixel(48,48,0,255,128);pixel(50,48,0,0,0);
    glDrawArrays(GL_TRIANGLES,0,3);require(glGetError()==GL_INVALID_OPERATION,"wrong GS topology");
    drop(p);puts("geometry_points=PASS");
}
int main(int argc,char** argv){
    SetErrorMode(3);setbuf(stdout,nullptr);Window w;require(wglMakeCurrent(w.dc,w.rc),"context");
    require(argc==2,"mode");string mode=argv[1];dx=mode=="gpu"||mode=="samples";driver=mode=="native";
    require(dx==(addr("gl32LabD3DInfoV2")!=nullptr),"wrong path");
    require(dx||!strcmp((const char*)glGetString(GL_VENDOR),"Intel"),"Intel hardware");
    printf("mode=%s arch=%u backend=%s\n",mode.c_str(),unsigned(sizeof(void*)*8),glGetString(GL_VERSION));
    evidence.open("checks-ref5.csv");evidence<<"command,scenario\n";setup();
    string vs=dx?"#version 150 core\nin vec2 pos;out vec2 uv;":"#version 120\nattribute vec2 pos;varying vec2 uv;";
    vs+="void main(){uv=pos*0.5+vec2(0.5,0.5);gl_Position=vec4(pos,0.0,1.0);}";
    string fs=dx?"#version 150 core\nin vec2 uv;out vec4 outColor;":"#version 120\nvarying vec2 uv;";
    fs+="uniform vec4 ramp[3];uniform int pick;void main(){vec4 a=mix(ramp[0],ramp[pick],uv.x);";
    fs+=dx?"outColor":"gl_FragColor";fs+="=mix(a,ramp[1],uv.y);}";
    auto p=program(vs,fs);
    F ramp[]={1,0,0,1, 0,1,0,1, 0,0,1,1};
    auto at=GL(GETUNIFORMLOCATION)("glGetUniformLocation");I first=at(p,"ramp[0]"),pick=at(p,"pick");require(first>=0&&pick>=0,"uniform addresses");
    GL(UNIFORM4FV)("glUniform4fv")(first,3,ramp);GL(UNIFORM1I)("glUniform1i")(pick,2);
    glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);glDrawArrays(GL_TRIANGLES,0,3);ok("shader");
    GLubyte bytes[96*96*4];
    glReadPixels(0,0,96,96,GL_RGBA,GL_UNSIGNED_BYTE,bytes);ok("image");
    int maxDelta=0,diff=0;
    for(int y=0;y<96;y++)for(int x=0;x<96;x++){
        double u=(x+.5)/96,v=(y+.5)/96;
        double rgb[]={(1-u)*(1-v),v,u*(1-v),1};
        int d=0;
        for(int j=0;j<4;j++)d=std::max(d,std::abs(int(bytes[(96*y+x)*4+j])-int(std::round(255*rgb[j]))));
        if(d)diff++;
        maxDelta=std::max(maxDelta,d);
    }
    printf("ramp pixels=9216 different_from_formula=%d max_delta=%d\n",diff,maxDelta);require(maxDelta<=1,"ramp formula");
    std::ofstream out("ramp5.rgba",std::ios::binary);out.write((const char*)bytes,sizeof bytes);out.close();require(out.good(),"reference image");drop(p);
    if(dx){
        checkFeature(GL_FRAGMENT_SHADER,"struct","struct Pair {vec3 rgb;float a;};out vec4 col;void main(){Pair p;p.rgb=vec3(0.5);p.a=1.0;col=vec4(p.rgb,p.a);}");
        checkFeature(GL_FRAGMENT_SHADER,"two_blocks","layout(std140) uniform A{vec4 a;};layout(std140) uniform B{vec4 b;};out vec4 col;void main(){col=a+b;}");
        checkFeature(GL_GEOMETRY_SHADER,"geometry_points","layout(points) in;layout(points,max_vertices=1) out;void main(){gl_Position=gl_in[0].gl_Position;EmitVertex();EndPrimitive();}");
        checkFeature(GL_FRAGMENT_SHADER,"cube","uniform samplerCube shape;out vec4 col;void main(){col=texture(shape,vec3(1.0,0.0,0.0));}");
        checkFeature(GL_VERTEX_SHADER,"vertex_fetch","uniform sampler2D imageA;void main(){gl_Position=texelFetch(imageA,ivec2(0),0);}");
        extra5();more5();
    }
    puts("probe_ref5=PASS");return 0;
}
