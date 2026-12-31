#define GL32_APP_TEST
#include "lab/probe5.cpp"
#undef main
int main(int argc,char**argv){
    SetErrorMode(3);setbuf(stdout,nullptr);Window w;
    require(argc==3&&wglMakeCurrent(w.dc,w.rc),"context");dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"D3D11");setup();
    string shape=argv[1],kind=argv[2];bool row=shape=="1DArray",a=shape=="1D",d=shape=="3D",array=shape=="2DArray";
    bool real=kind=="f",sign=kind=="i";string s=(real?"":kind)+"sampler"+shape;
    E t=a?GL_TEXTURE_1D:row?GL_TEXTURE_1D_ARRAY:d?GL_TEXTURE_3D:array?GL_TEXTURE_2D_ARRAY:GL_TEXTURE_2D;
    E in=real?GL_RGBA32F:sign?GL_RGBA32I:GL_RGBA32UI,fmt=real?GL_RGBA:GL_RGBA_INTEGER,ty=real?GL_FLOAT:sign?GL_INT:GL_UNSIGNED_INT;
    U tex;glGenTextures(1,&tex);glBindTexture(t,tex);
    glTexParameteri(t,GL_TEXTURE_MIN_FILTER,GL_NEAREST_MIPMAP_NEAREST);glTexParameteri(t,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    auto bits=[&](int i){return sign?U(-1900000001)-U(i):~0u-U(i);};
    auto expected=[&](int i)->string{return real?std::to_string(i+1)+".0":sign?std::to_string(I(bits(i))):std::to_string(bits(i))+"u";};
    U raw[3][512]={};int span[3]={};
    for(int l=0;l<3;l++){
        I width=4>>l,h=a?1:row?3:width,z=d?width:array?3:1;
        for(int j=0;j<width*h*z;j++){
            int index=100*l+j;
            if(real){float v=float(index+1);memcpy(&raw[l][4*j],&v,4);}else raw[l][4*j]=bits(index);
            raw[l][4*j+1]=real?0:0x80000001u;
        }
        span[l]=width*h*z*16;
        printf("define %s level=%d %dx%dx%d\n",s.c_str(),l,width,h,z);
        if(a)glTexImage1D(t,l,in,width,0,fmt,ty,raw[l]);
        else if(d||array)FN(TEXIMAGE3D,TexImage3D)(t,l,in,width,h,z,0,fmt,ty,raw[l]);
        else glTexImage2D(t,l,in,width,h,0,fmt,ty,raw[l]);
        ok("define mip");
        I v=0;glGetTexLevelParameteriv(t,l,GL_TEXTURE_WIDTH,&v);require(v==width,"level width");
        glGetTexLevelParameteriv(t,l,GL_TEXTURE_HEIGHT,&v);require(v==h,"level height");
        glGetTexLevelParameteriv(t,l,GL_TEXTURE_DEPTH,&v);require(v==z,"level depth");ok("level dimensions");
    }
    for(int l=2;l>=0;l--){
        U out[513]={};out[span[l]/4]=0x1251abcdu;glGetTexImage(t,l,fmt,ty,out);ok("download level");
        require(!memcmp(raw[l],out,span[l])&&out[span[l]/4]==0x1251abcdu,"exact bytes and guard");
    }
    string pos=a?"0.75":row?"vec2(0.75,2.0)":d?"vec3(0.75,0.25,0.75)":array?"vec3(0.75,0.25,2.0)":"vec2(0.75,0.25)";
    string ipos=a?"1":row?"ivec2(1,2)":d?"ivec3(1,0,1)":array?"ivec3(1,0,2)":"ivec2(1,0)";
    string grad=a||row?"0.5":d?"vec3(0.5,0.0,0.0)":"vec2(0.5,0.0)";
    string zero=a||row?"0.0":d?"vec3(0.0)":"vec2(0.0)";
    string off=a||row?"-1":d?"ivec3(-1,0,0)":"ivec2(-1,0)";
    int v=100+(a?1:row||d?5:array?9:1);
    string fs="#version 150 core\nuniform "+s+" img;out vec4 c;void main(){bool x=texelFetch(img,"+ipos+",1).x=="+expected(v)+";";
    fs+="bool y=textureLod(img,"+pos+",1.0).x=="+expected(v)+"&&textureLodOffset(img,"+pos+",1.0,"+off+").x=="+expected(v-1)+";";
    fs+="bool z=textureGrad(img,"+pos+","+grad+","+zero+").x=="+expected(v)+";";
    fs+="c=vec4(x?1.0:0.0,y?1.0:0.0,z?1.0:0.0,1.0);}";
    U p=program(v4,fs);zero4();draw5();pixel(21,59,255,255,255);
    drop(p);glDeleteTextures(1,&tex);ok("cleanup");printf("PASS mip %s\n",s.c_str());
}
