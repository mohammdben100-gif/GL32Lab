#define GL32_APP_TEST
#include "probe5.cpp"
#undef main
int main(int argc,char**argv){
    SetErrorMode(3);setbuf(stdout,nullptr);Window w;require(argc==3,"type and shape");
    require(wglMakeCurrent(w.dc,w.rc),"context");dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"D3D11");setup();
    string kind=argv[1],dim=argv[2];
    bool one=dim=="1D",row=dim=="1DArray",sign=kind=="i",floating=kind=="f";
    E t=one?GL_TEXTURE_1D:row?GL_TEXTURE_1D_ARRAY:dim=="3D"?GL_TEXTURE_3D:GL_TEXTURE_2D_ARRAY;
    string st=(floating?"":kind)+"sampler"+dim;
    string idx=one?"1":row?"ivec2(1,1)":"ivec3(1,0,1)";
    string uv=one?"0.75":row?"vec2(0.75,1.2)":"vec3(0.75,0.25,1.0)";
    if(dim=="3D")uv="vec3(0.75,0.25,0.75)";
    string outType=floating?"vec4":kind+"vec4";
    string expected=floating?"a.x==1.0&&b.y==1.0&&d.x==1.0":sign?"a.x==-5&&b.y==-23&&d.z==2147483647":"a.x==4294967295u&&b.y==2147483649u&&d.z==2147483647u";
    string size=one?"textureSize(img,0)==2":row?"textureSize(img,0).y==2":"textureSize(img,0).z==2";
    string fs="#version 150 core\nuniform "+st+" img;out vec4 c;void main(){"+outType+" a=texelFetch(img,"+idx+",0);"+outType+" b=texture(img,"+uv+");"+outType+" d=textureLod(img,"+uv+",0.0);c=("+expected+"&&"+size+")?vec4(0.0,1.0,0.0,1.0):vec4(1.0,0.0,0.0,1.0);}";
    U p=program(v4,fs);U tex;glGenTextures(1,&tex);glBindTexture(t,tex);
    glTexParameteri(t,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(t,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    int count=one?2:row?4:8,i=one?1:row?3:5;U raw[32]={};
    raw[4*i]=sign?U(-5):~0u;raw[4*i+1]=sign?U(-23):0x80000001u;raw[4*i+2]=0x7fffffffu;raw[4*i+3]=33;
    unsigned char rgba[16]{};rgba[12]=rgba[13]=rgba[15]=255;
    E internal=floating?GL_RGBA8:sign?GL_RGBA32I:GL_RGBA32UI;
    E fmt=floating?GL_RGBA:GL_RGBA_INTEGER,ty=floating?GL_UNSIGNED_BYTE:sign?GL_INT:GL_UNSIGNED_INT;
    if(one)glTexImage1D(t,0,internal,2,0,fmt,ty,raw);
    else if(row)glTexImage2D(t,0,internal,2,2,0,fmt,ty,floating?(void*)rgba:(void*)raw);
    else FN(TEXIMAGE3D,TexImage3D)(t,0,internal,2,2,2,0,fmt,ty,raw);
    ok("upload");zero4();draw5();pixel(34,37,0,255,0);
    U result[32]={};glGetTexImage(t,0,fmt,ty,result);ok("read all");
    require(!memcmp(result,floating?(void*)rgba:(void*)raw,floating?16:count*16),"every byte");
    glDeleteTextures(1,&tex);drop(p);ok("cleanup");printf("PASS %s\n",st.c_str());
}
