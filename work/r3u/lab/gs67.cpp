#define INCLUDE64
#include "feature63.cpp"
#undef main

// Use all four channels of each varying. The reference is generated on
// the host, independently of the vertex and geometry shader expressions.
static void boundary(int inputs,int outputs,int vertices,bool noPosition=false,bool dynamicW=false){
 auto literal=[](int n){return std::to_string(n)+".0";};
 string v="#version 150\nin vec2 pos;",g="#version 150\nlayout(triangles) in;layout(points,max_vertices="+std::to_string(vertices)+") out;",f="#version 150\nout vec4 c;";
 string vs=noPosition?"":"gl_Position=vec4(pos,4.0,2.0);";
 string gs=noPosition?"vec4 acc=vec4(0.0);":"vec4 acc=gl_in[1].gl_Position;";
 int ref[4]={3,-1,4,2};if(noPosition)for(auto& n:ref)n=0;
 for(int i=1;i<=inputs;i++){
    auto a="att"+std::to_string(i);
    v+="out vec4 "+a+";";
    vs+=a+"=vec4(pos*"+literal(i)+","+literal(2*i)+","+literal(3*i+1)+");";
    g+="in vec4 "+a+"[];";
    gs+="acc+="+a+"[1];";
    ref[0]+=3*i;ref[1]-=i;ref[2]+=2*i;ref[3]+=3*i+1;
 }
 gs+="for(int r=0;r<"+std::to_string((vertices+7)/8)+";r++){for(int j=0;j<8;j++){"
     "float num=float(r*8+j);float scale="+string(dynamicW?"(j<4?1.0:2.0)":"1.0")+";"
     "gl_Position=scale*vec4((float(j)*6.0+2.5)/24.0-2.0,(float(r)*6.0+2.5)/24.0-2.0,0.0,2.0);";
 string fs="float num=floor(gl_FragCoord.x/6.0)+8.0*floor(gl_FragCoord.y/6.0);vec4 err=vec4(0.0);";
 for(int i=1;i<=outputs;i++){
    auto a="res"+std::to_string(i);
    g+="out vec4 "+a+";";
    gs+=a+"=acc*"+literal(i)+"+vec4(num);";
    f+="in vec4 "+a+";";
    fs+="err+=abs("+a+"-(vec4("+literal(ref[0]*i)+","+literal(ref[1]*i)+","+literal(ref[2]*i)+","+literal(ref[3]*i)+")+vec4(num)));";
 }
 v+="void main(){"+vs+"}";
 g+="void main(){"+gs+"EmitVertex();}}EndPrimitive();}";
 fs+="float expectedW="+string(dynamicW?"(gl_FragCoord.x<24.0?0.5:0.25)":"0.5")+";";
 f+="void main(){"+fs+"c=vec4(dot(err,vec4(1.0))<0.25?1.0:0.0,abs(gl_FragCoord.w-expectedW)<0.001?1.0:clamp(gl_FragCoord.w*0.125,0.0,0.75),1.0,1.0);}";
 printf("inputs=%d outputs=%d max_vertices=%d scalar_budget=%d\n",4*(inputs+!noPosition),4*(outputs+1),vertices,4*(outputs+1)*vertices);
 U p=FN(CREATEPROGRAM,CreateProgram)();
 auto attach=[&](E stage,const string& src){
    auto s=FN(CREATESHADER,CreateShader)(stage);const char* body=src.c_str();
    FN(SHADERSOURCE,ShaderSource)(s,1,&body,nullptr);FN(COMPILESHADER,CompileShader)(s);
    I n=0;FN(GETSHADERIV,GetShaderiv)(s,GL_COMPILE_STATUS,&n);
    if(!n){char msg[1024]={};FN(GETSHADERINFOLOG,GetShaderInfoLog)(s,1024,nullptr,msg);printf("stage 0x%x %s\n",stage,msg);}
    require(n,"compile stage");
    FN(ATTACHSHADER,AttachShader)(p,s);FN(DELETESHADER,DeleteShader)(s);
 };
 attach(GL_VERTEX_SHADER,v);attach(GL_GEOMETRY_SHADER,g);attach(GL_FRAGMENT_SHADER,f);
 FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");FN(LINKPROGRAM,LinkProgram)(p);
 I n=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&n);
 if(!n){char s[2048]={};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,sizeof s,nullptr,s);puts(s);}
 if((outputs+1)*4*vertices>1024){require(!n,"reject aggregate overflow");FN(DELETEPROGRAM,DeleteProgram)(p);return;}
 require(n,"GS link");
 FN(GETPROGRAMIV,GetProgramiv)(p,GL_GEOMETRY_VERTICES_OUT,&n);require(n==vertices,"vertices query");
 FN(USEPROGRAM,UseProgram)(p);zero4();draw5();
 std::vector<GLubyte> image(96*96*4);
 glReadPixels(0,0,96,96,GL_RGBA,GL_UNSIGNED_BYTE,image.data());ok("image");
 int lit=0,wrong=0;
 for(int y=0;y<96;++y)for(int x=0;x<96;++x){
    auto at=&image[4*(x+96*y)];
    int expected=x<48&&x%6==2&&y%6==2&&y/6*8+x/6<vertices?255:0;
    lit+=at[2]>0;
    if(at[0]!=expected||at[1]!=expected||at[2]!=expected||at[3]!=255){
        if(wrong<4)printf("pixel %d %d got %d %d %d %d expected RGB %d\n",x,y,at[0],at[1],at[2],at[3],expected);
        ++wrong;
    }
 }
 printf("lit=%d mismatched=%d pixels=9216\n",lit,wrong);
 require(lit==vertices&&!wrong,"GS geometry and computed channels");
 drop(p);
}
static void triangle(){
 U p=FN(CREATEPROGRAM,CreateProgram)();
 U stages[]={shader(GL_VERTEX_SHADER,v4),
 shader(GL_GEOMETRY_SHADER,"#version 150\nlayout(triangles) in;layout(triangle_strip,max_vertices=128) out;"
 "out vec4 info;void main(){for(int j=0;j<3;j++){gl_Position=gl_in[j].gl_Position*(j==1?4.0:2.0);"
 "info=vec4(0.25,0.5,0.75,1.0);EmitVertex();}EndPrimitive();}"),
 shader(GL_FRAGMENT_SHADER,"#version 150\nin vec4 info;out vec4 c;void main(){c=vec4(info.x,gl_FragCoord.w,info.z,info.w);}")};
 for(auto id:stages){FN(ATTACHSHADER,AttachShader)(p,id);FN(DELETESHADER,DeleteShader)(id);}
 FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");FN(LINKPROGRAM,LinkProgram)(p);
 I n=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&n);require(n,"triangle link");
 FN(USEPROGRAM,UseProgram)(p);zero4();draw5();
 for(int x:{13,53,84})pixel(x,23,64,int((0.5-(x+0.5)/192.0*0.25)*255.0+0.5),191);
 drop(p);
}
int main(int argc,char** argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window win;require(wglMakeCurrent(win.dc,win.rc),"context");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"D3D required");setup();
 string mode=argc>1?argv[1]:"combined";
 if(mode=="query"){
    int failed=0;
    for(E e:{GL_MAX_GEOMETRY_INPUT_COMPONENTS,GL_MAX_GEOMETRY_OUTPUT_COMPONENTS,GL_MAX_GEOMETRY_TOTAL_OUTPUT_COMPONENTS}){
      I n=-1;glGetIntegerv(e,&n);E err=glGetError();printf("query=0x%x value=%d error=0x%x\n",e,n,err);
      failed+=err||n!=(e==GL_MAX_GEOMETRY_INPUT_COMPONENTS?64:e==GL_MAX_GEOMETRY_OUTPUT_COMPONENTS?128:1024);
    }
    require(!failed,"component queries");
 }else if(mode=="tiny")boundary(2,3,8);
 else if(mode=="input")boundary(15,1,8);
 else if(mode=="data")boundary(16,2,8,true);
 else if(mode=="output")boundary(1,31,8);
 else if(mode=="combined")boundary(15,31,8);
 else if(mode=="variable")boundary(15,31,8,false,true);
 else if(mode=="triangle")triangle();
 else if(mode=="total")boundary(1,1,128);
 else if(mode=="overflow")boundary(1,31,16);
 else require(false,"known mode");
 glFinish();ok("finish");printf("PASS gs67 %s\n",mode.c_str());return 0;
}
