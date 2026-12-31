#define INCLUDE64
#include "feature63.cpp"
#undef main
int main(){
 SetErrorMode(3);setbuf(stdout,nullptr);Window win;require(wglMakeCurrent(win.dc,win.rc),"context");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"D3D required");setup();
 U p=FN(CREATEPROGRAM,CreateProgram)();
 U stages[]={shader(GL_VERTEX_SHADER,v4),
 shader(GL_GEOMETRY_SHADER,"#version 150\nlayout(triangles) in;layout(points,max_vertices=256) out;"
 "void main(){for(int r=0;r<16;r++){for(int j=0;j<16;j++){"
 "gl_Position=vec4((float(j)*6.0+2.5)/48.0-1.0,(float(r)*6.0+2.5)/48.0-1.0,0.0,1.0);EmitVertex();}}EndPrimitive();}"),
 shader(GL_FRAGMENT_SHADER,"#version 150\nout vec4 c;void main(){c=vec4(1.0,0.0,1.0,1.0);}")};
 for(auto id:stages){FN(ATTACHSHADER,AttachShader)(p,id);FN(DELETESHADER,DeleteShader)(id);}
 FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");FN(LINKPROGRAM,LinkProgram)(p);
 I n=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&n);
 if(!n){char s[2048]={};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,sizeof s,nullptr,s);puts(s);}require(n,"GS link");
 FN(GETPROGRAMIV,GetProgramiv)(p,GL_GEOMETRY_VERTICES_OUT,&n);require(n==256,"GS vertices");
 FN(USEPROGRAM,UseProgram)(p);zero4();draw5();
 std::vector<GLubyte> image(96*96*4);
 glReadPixels(0,0,96,96,GL_RGBA,GL_UNSIGNED_BYTE,image.data());ok("image");
 int lit=0,wrong=0;
 for(int y=0;y<96;++y)for(int x=0;x<96;++x){
    auto at=&image[4*(x+96*y)];
    int expected=x%6==2&&y%6==2?255:0;
    lit+=at[0]>0;
    if(at[0]!=expected||at[1]||at[2]!=expected||at[3]!=255){
        if(wrong<4)printf("pixel %d %d got %d %d %d %d expected %d 0 %d 255\n",x,y,at[0],at[1],at[2],at[3],expected,expected);
        ++wrong;
    }
 }
 printf("lit=%d mismatched=%d pixels=9216\n",lit,wrong);
 require(lit==256&&wrong==0,"256 distinct point outputs");
 drop(p);glFinish();ok("finish");puts("PASS emit66");return 0;
}
