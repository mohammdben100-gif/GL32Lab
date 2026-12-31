#define GL32_APP_TEST
#include "probe5.cpp"
#undef main
int main(int argc,char**argv){
    SetErrorMode(3);setbuf(stdout,nullptr);Window w;
    require(argc==3&&wglMakeCurrent(w.dc,w.rc),"context");dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"D3D11");setup();
    string kind=argv[1],shape=argv[2];bool sign=kind=="i",real=kind=="f",cube=shape=="Cube";
    string st=(real?"":kind)+"sampler"+shape;
    string vec=real?"vec4":kind+"vec4";
    E t=cube?GL_TEXTURE_CUBE_MAP:GL_TEXTURE_RECTANGLE;
    string fs="#version 150 core\nuniform "+st+" img;uniform int face;out vec4 c;void main(){";
    if(cube){
        fs+="vec3 p=vec3(0.0);if(face==0)p=vec3(1.0,0.5,0.5);if(face==1)p=vec3(-1.0,0.5,-0.5);"
           "if(face==2)p=vec3(-0.5,1.0,-0.5);if(face==3)p=vec3(-0.5,-1.0,0.5);"
           "if(face==4)p=vec3(-0.5,0.5,1.0);if(face==5)p=vec3(0.5,0.5,-1.0);"
           "ivec2 size=textureSize(img,0);"+vec+" a=texture(img,p);"+vec+" b=textureLod(img,p,0.0);";
    }else fs+="ivec2 size=textureSize(img);"+vec+" a=texture(img,vec2(1.5,0.5));"+vec+" b=texelFetch(img,ivec2(1,0));";
    string check=real?"a.x==1.0&&b.y==1.0":sign?"a.x==-5-face&&b.y==-2147483647":"a.x==4294967295u-uint(face)&&b.y==2147483649u";
    fs+="c=("+check+"&&size.x==2&&size.y==2)?vec4(0.0,1.0,0.0,1.0):vec4(1.0,0.0,0.0,1.0);}";
    U p=program(v4,fs),tex=0;
    glGenTextures(1,&tex);glBindTexture(t,tex);ok("target");
    glTexParameteri(t,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(t,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    E internal=real?GL_RGBA8:sign?GL_RGBA32I:GL_RGBA32UI,fmt=real?GL_RGBA:GL_RGBA_INTEGER;
    E ty=real?GL_UNSIGNED_BYTE:sign?GL_INT:GL_UNSIGNED_INT;
    for(int f=0;f<(cube?6:1);++f){
        U raw[16]={},out[16]={};U i=cube?0:4;
        if(real)raw[1]=0xff00ffffu;
        else{raw[i]=sign?U(-5-f):~0u-U(f);raw[i+1]=0x80000001u;}
        E target=cube?GL_TEXTURE_CUBE_MAP_POSITIVE_X+f:t;
        glTexImage2D(target,0,internal,2,2,0,fmt,ty,raw);ok("upload face");
        glGetTexImage(target,0,fmt,ty,out);ok("readback face");require(!memcmp(raw,out,real?16:64),"exact data");
    }
    for(int face=0;face<(cube?6:1);face++){
        if(!real)FN(UNIFORM1I,Uniform1i)(location5(p,"face"),face);
        zero4();draw5();pixel(23,31,0,255,0);
    }
    glDeleteTextures(1,&tex);drop(p);ok("cleanup");printf("PASS %s\n",st.c_str());
}
