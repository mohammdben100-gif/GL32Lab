#define GL32_APP_TEST
#include "probe5.cpp"
#undef main
int main(int argc,char**argv){
    SetErrorMode(3);setbuf(stdout,nullptr);
    Window w;require(wglMakeCurrent(w.dc,w.rc),"context");dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"D3D11");setup();
    string stage=argc==2?argv[1]:"vs";bool gs=stage!="vs",relay=stage=="relay";
    string body;
    for(int i=0;i<8;i++){
        string axis=i%4==0?"q.x":i%4==1?"-q.x":i%4==2?"q.y":"-q.y";
        body+="gl_ClipDistance["+std::to_string(i)+"]="+axis+"+0.25;";
    }
    string v="#version 150 core\nin vec2 pos;";
    if(!gs||relay)v+="out float gl_ClipDistance[8];";
    v+="void main(){vec4 q=vec4(pos,0.0,1.0);gl_Position=q;";
    if(!gs||relay)v+=body;
    v+="}";
    string g="#version 150 core\nlayout(triangles) in;layout(triangle_strip,max_vertices=3) out;out float gl_ClipDistance[8];"
    "void main(){for(int j=0;j<3;++j){vec4 q=gl_in[j].gl_Position;gl_Position=q;";
    if(relay)for(int i=0;i<8;i++){
        string index="["+std::to_string(i)+"]";
        g+="gl_ClipDistance"+index+"=gl_in[j].gl_ClipDistance"+index+";";
    }else g+=body;
    g+="EmitVertex();}EndPrimitive();}";
    U p=FN(CREATEPROGRAM,CreateProgram)();
    auto attach=[&](U type,string code){U s=shader(type,code);FN(ATTACHSHADER,AttachShader)(p,s);FN(DELETESHADER,DeleteShader)(s);};
    attach(GL_VERTEX_SHADER,v);if(gs)attach(GL_GEOMETRY_SHADER,g);
    attach(GL_FRAGMENT_SHADER,"#version 150 core\nout vec4 c;void main(){c=vec4(0.0,1.0,0.0,1.0);}");
    FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");FN(LINKPROGRAM,LinkProgram)(p);
    I status=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&status);
    if(!status){char msg[4096]{};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,sizeof msg,nullptr,msg);puts(msg);}
    require(status,"clip link");FN(USEPROGRAM,UseProgram)(p);
    for(int n=0;n<=9;n++){
        for(int i=0;i<8;i++){
            bool active=n==8||n==i;
            if(active)glEnable(GL_CLIP_DISTANCE0+i);else glDisable(GL_CLIP_DISTANCE0+i);
            ok("set clip enable");require(glIsEnabled(GL_CLIP_DISTANCE0+i)==active,"clip state");
        }
        zero4();draw5();
        pixel(48,48,0,255,0);
        for(int side=0;side<4;side++){
            int x[]={16,80,48,48},y[]={48,48,16,80};
            bool cut=n==8||(n<8&&n%4==side);
            pixel(x[side],y[side],0,cut?0:255,0);
        }
    }
    I count=0;glGetIntegerv(GL_MAX_CLIP_DISTANCES,&count);ok("planes limit");printf("planes=%d\n",count);
    require(count>=8,"clip limit");drop(p);printf("PASS %s 50 pixels\n",stage.c_str());
}
