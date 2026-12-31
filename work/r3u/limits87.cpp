#define GL32_APP_TEST
#include "lab/probe5.cpp"
#undef main
static void limits87(std::initializer_list<std::pair<E,I>> cases){
    int bad=0;
    for(auto [token,want]:cases){
        I n=-99;GLint64 m=-99;
        glGetIntegerv(token,&n);auto e=glGetError();FN(GETINTEGER64V,GetInteger64v)(token,&m);auto f=glGetError();
        printf("enum=%x expected=%d result=%d wide=%lld error=%x/%x\n",token,want,n,(long long)m,e,f);
        if(e||f||n!=want||m!=want)++bad;
    }
    require(!bad,"limits after real draw");
}
static U stages87(const string& v,const string& g,const string& f){
    U p=FN(CREATEPROGRAM,CreateProgram)();
    auto add=[&](E t,const string& s){
        printf("compile=%x at=%lu\n",t,GetTickCount());auto id=shader(t,s);printf("compiled=%x at=%lu\n",t,GetTickCount());FN(ATTACHSHADER,AttachShader)(p,id);FN(DELETESHADER,DeleteShader)(id);
    };
    add(GL_VERTEX_SHADER,v);if(!g.empty())add(GL_GEOMETRY_SHADER,g);add(GL_FRAGMENT_SHADER,f);
    FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");puts("link");FN(LINKPROGRAM,LinkProgram)(p);puts("linked");
    I n=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&n);
    if(!n){char log[2048]={};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,2047,nullptr,log);puts(log);}
    require(n,"link");FN(USEPROGRAM,UseProgram)(p);return p;
}
int main(int argc,char**argv){
    SetErrorMode(3);setbuf(stdout,nullptr);Window w;require(argc==2&&wglMakeCurrent(w.dc,w.rc),"bootstrap");
    dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"D3D");setup();
    string mode=argv[1],head="#version 150\n",v=head+"in vec2 pos;",g=head+"layout(triangles) in;layout(triangle_strip,max_vertices=3) out;",f=head+"out vec4 c;";
    string good="vec4(0.25,0.5,0.75,1.0)";
    if(mode=="blocks"||mode=="small"){
        string expr[3],decl[3];
        for(int i=0;i<36;i++){
            string n=std::to_string(i),a="data"+n;
            decl[i/12]+="layout(std140) uniform Set"+n+"{vec4 "+a+"[4096];};\n";
            expr[i/12]+="+"+a+"[0]+"+a+"[4095]";
        }
        for(int i=0;i<3;i++){
            auto n=std::to_string(i);decl[i]+="uniform vec4 standalone"+n+"[256];";
            expr[i]="standalone"+n+"[255]"+expr[i];
        }
        v+=decl[0]+"out vec4 contribution;void main(){gl_Position=vec4(pos,0.,1.);contribution="+expr[0]+";}";
        g+=decl[1]+"in vec4 contribution[];out vec4 sum87;void main(){for(int j=0;j<3;j++){gl_Position=gl_in[j].gl_Position;sum87=contribution[j]+"+expr[1]+";EmitVertex();}EndPrimitive();}";
        f+=decl[2]+"in vec4 sum87;void main(){vec4 r=sum87+"+expr[2]+";c=r==vec4(675.,81.,114.,150.)?"+good+":vec4(1.);}";
        if(mode=="small")for(auto src:{&v,&g,&f})for(auto key:{string("4095"),string("4096")}){
            for(size_t j=0;(j=src->find(key,j))!=string::npos;)src->replace(j,4,key=="4095"?"15":"16");
        }
        U p=stages87(v,g,f),buf[36];FN(GENBUFFERS,GenBuffers)(36,buf);
        std::vector<F> words(16384,0.f);
        for(int j=0;j<36;j++){
            words[0]=F(j+1);words[61]=1;words[62]=2;words[63]=2;words[1]=1;words[2]=1;words[3]=2;
            words[16380]=0;words[16381]=1;words[16382]=2;words[16383]=2;
            FN(BINDBUFFER,BindBuffer)(GL_UNIFORM_BUFFER,buf[j]);FN(BUFFERDATA,BufferData)(GL_UNIFORM_BUFFER,65536,words.data(),GL_STATIC_DRAW);
            auto name="Set"+std::to_string(j);U b=FN(GETUNIFORMBLOCKINDEX,GetUniformBlockIndex)(p,name.c_str());require(b!=GL_INVALID_INDEX,"block index");
            FN(UNIFORMBLOCKBINDING,UniformBlockBinding)(p,b,j);FN(BINDBUFFERBASE,BindBufferBase)(GL_UNIFORM_BUFFER,j,buf[j]);
        }
        for(int s=0;s<3;s++){
            string name="standalone"+std::to_string(s)+"[255]";FN(UNIFORM4F,Uniform4f)(location5(p,name.c_str()),3,3,2,2);
        }
        ok("bind 36");puts("ready");zero4();draw5();puts("drawn");pixel(30,40,64,128,191);drop(p);FN(DELETEBUFFERS,DeleteBuffers)(36,buf);ok("36 blocks");
        if(mode=="blocks")limits87({{GL_MAX_UNIFORM_BLOCK_SIZE,65536},{GL_MAX_UNIFORM_BUFFER_BINDINGS,36},{GL_MAX_COMBINED_UNIFORM_BLOCKS,36},
            {GL_MAX_COMBINED_VERTEX_UNIFORM_COMPONENTS,197632},{GL_MAX_COMBINED_GEOMETRY_UNIFORM_COMPONENTS,197632},{GL_MAX_COMBINED_FRAGMENT_UNIFORM_COMPONENTS,197632}});
    }else if(mode=="offset"){
        f+="uniform sampler2D img;void main(){vec4 r=texelFetchOffset(img,ivec2(8,0),0,ivec2(-8,0))+texelFetchOffset(img,ivec2(8,0),0,ivec2(7,0));c=r;}";
        U p=stages87(v4,"",f);U t=0;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);
        unsigned char pix[64]={};pix[0]=64;pix[61]=128;pix[62]=191;pix[63]=255;
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,16,1,0,GL_RGBA,GL_UNSIGNED_BYTE,pix);
        zero4();draw5();pixel(12,12,64,128,191);glDeleteTextures(1,&t);drop(p);
        limits87({{GL_MIN_PROGRAM_TEXEL_OFFSET,-8},{GL_MAX_PROGRAM_TEXEL_OFFSET,7}});
    }else{
        bool geometry=mode=="fragment";int count=geometry?31:15;string write,read="vec4(0.)";
        for(int j=1;j<=count;j++){
            auto n=std::to_string(j),id="v"+n;
            (geometry?g:v)+="out vec4 "+id+";";f+="in vec4 "+id+";";
            write+=id+"=vec4("+n+".0,1.0,2.0,3.0);";read+="+"+id;
        }
        if(geometry){v=v4;g+="void main(){for(int j=0;j<3;j++){gl_Position=gl_in[j].gl_Position;"+write+"EmitVertex();}EndPrimitive();}";}
        else {v+="void main(){gl_Position=vec4(pos,0.,1.);"+write+"}";g.clear();}
        f+="void main(){vec4 sum87="+read+";c=(sum87=="+string(geometry?"vec4(496.,31.,62.,93.)":"vec4(120.,15.,30.,45.)")+"&&gl_FragCoord.w>0.0)?"+good+":vec4(1.);}";
        U p=stages87(v,g,f);zero4();draw5();pixel(40,28,64,128,191);drop(p);
        if(geometry)limits87({{GL_MAX_FRAGMENT_INPUT_COMPONENTS,128}});
        else limits87({{GL_MAX_VERTEX_OUTPUT_COMPONENTS,64},{GL_MAX_VARYING_COMPONENTS,60}});
    }
    glFinish();ok("finish");printf("PASS limits87 %s\n",mode.c_str());
}
