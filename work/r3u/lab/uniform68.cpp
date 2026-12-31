#define GL32_APP_TEST
#include "probe5.cpp"
#undef main
int main(int argc,char**argv){
    SetErrorMode(3);setbuf(stdout,nullptr);
    Window w;require(wglMakeCurrent(w.dc,w.rc),"context");dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"D3D11");setup();
    string mode=argc==2?argv[1]:"array";
    auto set=FN(UNIFORM1I,Uniform1i);U p=0;
    auto unit=FN(ACTIVETEXTURE,ActiveTexture);
    if(mode=="array"){
        p=program(v4,"#version 150 core\nuniform vec4 colors[255];uniform int idx;out vec4 c;void main(){c=colors[idx];}");
        I first=location5(p,"colors[0]"),last=location5(p,"colors[254]"),idx=location5(p,"idx");
        require(last==first+254,"array locations");
        std::vector<float> input(255*4,.0f);input[1017]=1;input[1019]=1;
        FN(UNIFORM4FV,Uniform4fv)(first,255,input.data());set(idx,254);ok("long upload");zero4();draw5();pixel(48,48,0,255,0);
        F value[4]{};FN(GETUNIFORMFV,GetUniformfv)(p,last,value);require(!value[0]&&value[1]==1&&value[3]==1,"last read");
        set(idx,1);zero4();draw5();pixel(48,48,0,0,0);
        FN(UNIFORM4F,Uniform4f)(first+1,1,0,0,1);zero4();draw5();pixel(48,48,255,0,0);
    }else if(mode=="gs"){
        U tex;glGenTextures(1,&tex);unit(GL_TEXTURE0+47);glBindTexture(GL_TEXTURE_2D,tex);
        unsigned char data[]={7,33,201,255};glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,data);ok("unit 47");
        p=FN(CREATEPROGRAM,CreateProgram)();
        U stages[]={shader(GL_VERTEX_SHADER,v4),
          shader(GL_GEOMETRY_SHADER,"#version 150 core\nlayout(triangles) in;layout(triangle_strip,max_vertices=3) out;uniform sampler2D img;out vec4 tint;void main(){for(int j=0;j<3;++j){gl_Position=gl_in[j].gl_Position;tint=texelFetch(img,ivec2(0,0),0);EmitVertex();}EndPrimitive();}"),
          shader(GL_FRAGMENT_SHADER,"#version 150 core\nin vec4 tint;out vec4 c;void main(){c=tint;}")};
        for(U id:stages){FN(ATTACHSHADER,AttachShader)(p,id);FN(DELETESHADER,DeleteShader)(id);}
        FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");FN(LINKPROGRAM,LinkProgram)(p);
        I status=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&status);
        if(!status){char msg[4096]{};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,sizeof msg,nullptr,msg);puts(msg);}
        require(status,"geometry sample link");FN(USEPROGRAM,UseProgram)(p);
        set(location5(p,"img"),47);zero4();draw5();pixel(44,44,7,33,201);
        glDeleteTextures(1,&tex);
    }else{
        p=program("#version 150 core\nin vec2 pos;uniform usamplerBuffer va;out float exact;void main(){exact=texelFetch(va,0).x==4294967295u?1.0:0.0;gl_Position=vec4(pos,0.0,1.0);}",
          "#version 150 core\nin float exact;uniform isamplerBuffer a;uniform usamplerBuffer b;out vec4 c;void main(){c=vec4(exact,texelFetch(a,1).x==-5?1.0:0.0,texelFetch(b,2).x==2147483649u&&textureSize(b)==3?1.0:0.0,1.0);}");
        U buf[3],tex[3],words[]={0xffffffffu,0xfffffffbu,0x80000001u};
        FN(GENBUFFERS,GenBuffers)(3,buf);glGenTextures(3,tex);
        for(U j=0;j<3;j++){
            unit(GL_TEXTURE0+29+j);glBindTexture(GL_TEXTURE_BUFFER,tex[j]);
            FN(BINDBUFFER,BindBuffer)(GL_TEXTURE_BUFFER,buf[j]);
            FN(BUFFERDATA,BufferData)(GL_TEXTURE_BUFFER,sizeof words,words,GL_STATIC_DRAW);
            FN(TEXBUFFER,TexBuffer)(GL_TEXTURE_BUFFER,j==1?GL_R32I:GL_R32UI,buf[j]);
            set(location5(p,j==0?"va":j==1?"a":"b"),29+j);ok("buffer unit");
        }
        zero4();draw5();pixel(30,30,255,255,255);
        glDeleteTextures(3,tex);FN(DELETEBUFFERS,DeleteBuffers)(3,buf);
    }
    drop(p);ok("cleanup");printf("PASS %s\n",mode.c_str());
}
