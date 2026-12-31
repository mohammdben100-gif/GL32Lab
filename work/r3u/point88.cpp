#define INCLUDE64
#include "lab/feature63.cpp"
#undef main
int main(int argc,char**argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;require(argc==2&&wglMakeCurrent(w.dc,w.rc),"setup");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"D3D");setup();
 string k=argv[1];bool gs=k!="vs",tri=k=="tri"||k=="layer",layer=k=="layer"||k=="layerOnly",uv=k!="plain"&&k!="largePlain";
 bool many=k=="large"||k=="largePlain";bool sized=k=="large";unsigned fb=0,tex=0;
 if(layer){
    glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D_ARRAY,tex);
    FN(TEXIMAGE3D,TexImage3D)(GL_TEXTURE_2D_ARRAY,0,GL_RGBA8,96,96,3,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    FN(GENFRAMEBUFFERS,GenFramebuffers)(1,&fb);FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,fb);
    FN(FRAMEBUFFERTEXTURE,FramebufferTexture)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,tex,0);
    ok("layered attach");
    require(FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"layer complete");
 }
 string v="#version 150\nin vec2 pos;void main(){gl_Position=vec4(pos,0.0,1.0);gl_PointSize=16.0;}";
 string g="#version 150\nlayout("+string(tri?"triangles":"points")+") in;layout(points,max_vertices=1) out;void main(){gl_Position=gl_in[0].gl_Position;";
 if(sized)g+="gl_PointSize=gl_in[0].gl_PointSize;";
 if(layer)g+="gl_Layer=1;";
 g+="EmitVertex();EndPrimitive();}";
 string f="#version 150\nout vec4 c;void main(){c="+string(uv?"vec4(gl_PointCoord,1.0,1.0)":"vec4(1.0)")+";}";
 if(many){
   g="#version 150\nlayout(points) in;layout(points,max_vertices=128) out;void main(){"
     "for(int i=0;i<128;++i){gl_Position=vec4((float(i%16)+0.5)/8.0-1.0,(float(i/16)+0.5)/4.0-1.0,0.0,1.0);";
   if(sized)g+="gl_PointSize=4.0;";
   g+="EmitVertex();EndPrimitive();}}";
 }
 U p=FN(CREATEPROGRAM,CreateProgram)();
 auto stage=[&](E t,const string& src){auto s=shader(t,src);FN(ATTACHSHADER,AttachShader)(p,s);FN(DELETESHADER,DeleteShader)(s);};
 stage(GL_VERTEX_SHADER,v);if(gs)stage(GL_GEOMETRY_SHADER,g);stage(GL_FRAGMENT_SHADER,f);
 FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");FN(LINKPROGRAM,LinkProgram)(p);
 I good=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&good);
 if(!good){char msg[2048]={};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,2047,nullptr,msg);puts(msg);}
 require(good,"link point");FN(USEPROGRAM,UseProgram)(p);
 F data[]={-0.25,0.25,0,0,0.5,0.5};
 FN(BUFFERDATA,BufferData)(GL_ARRAY_BUFFER,sizeof data,data,GL_STATIC_DRAW);
 if(sized)glEnable(0x8642);else glPointSize(many?4:16);ok("point state");
 int errors=0;
 for(int origin:{GL_UPPER_LEFT,GL_LOWER_LEFT,GL_UPPER_LEFT}){
    FN(POINTPARAMETERI,PointParameteri)(GL_POINT_SPRITE_COORD_ORIGIN,origin);
    I value=0;glGetIntegerv(GL_POINT_SPRITE_COORD_ORIGIN,&value);require(value==origin,"origin");
    zero4();glDrawArrays(tri?GL_TRIANGLES:GL_POINTS,0,tri?3:1);ok("draw");
    std::vector<unsigned char> buf(4*96*96*(layer?3:1));
    if(layer)glGetTexImage(GL_TEXTURE_2D_ARRAY,0,GL_RGBA,GL_UNSIGNED_BYTE,buf.data());
    else glReadPixels(0,0,96,96,GL_RGBA,GL_UNSIGNED_BYTE,buf.data());
    ok("read");
    int bad=0;for(int z=0;z<(layer?3:1);z++)for(int y=0;y<96;y++)for(int x=0;x<96;x++){
        bool lit=(!layer||z==1)&&x>=28&&x<44&&y>=52&&y<68;
        int row=origin==GL_UPPER_LEFT?67-y:y-52;
        int r=lit?(uv?((x-28)*2+1)*255/32:255):0,h=lit?(uv?(row*2+1)*255/32:255):0;
        if(many){
            int u=x%6-1,v=y%12-4;lit=u>=0&&u<4&&v>=0&&v<4;
            if(origin==GL_UPPER_LEFT)v=3-v;
            r=lit?(uv?(u*2+1)*255/8:255):0; h=lit?(uv?(v*2+1)*255/8:255):0;
        }
        auto d=buf.data()+((z*96+y)*96+x)*4;
        if(abs(d[0]-r)>1||abs(d[1]-h)>1||d[2]!=(lit?255:0)){
            if(!bad)printf("x=%d y=%d z=%d expected=%d/%d/%d got=%u/%u/%u\n",x,y,z,r,h,lit?255:0,d[0],d[1],d[2]);++bad;
        }
    }
    printf("origin=%x bad=%d\n",origin,bad);errors+=bad;
 }
 drop(p);
 if(layer){FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,0);FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&fb);glDeleteTextures(1,&tex);}
 ok("release");require(!errors,"pixels");printf("PASS point88 %s\n",k.c_str());
}
