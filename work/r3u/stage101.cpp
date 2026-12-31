#define GL32_APP_TEST
#include "lab/probe5.cpp"
#undef main
#include <cmath>
int main(int argc,char**argv){
    SetErrorMode(3);setbuf(stdout,nullptr);Window w;require(argc==2&&wglMakeCurrent(w.dc,w.rc),"bootstrap");
    dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx&&counters5().vendor==0x8086,"Intel hardware");setup();
    string k=argv[1],pre="#version 150 core\n";
    bool pt=k=="point",geo=k=="geometry",inst=k=="ids",facing=k=="face";
    U p=FN(CREATEPROGRAM,CreateProgram)();
    auto stage=[&](E type,string code){
        auto s=shader(type,pre+code);FN(ATTACHSHADER,AttachShader)(p,s);FN(DELETESHADER,DeleteShader)(s);
    };
    if(inst){
        stage(GL_VERTEX_SHADER,"in vec2 pos;flat out vec2 ids;int localVertex(){return gl_VertexID;}"
          "vec2 readIds(){return vec2(float(localVertex()),float(gl_InstanceID));}"
          "void main(){gl_Position=vec4(pos,0.0,1.0);ids=readIds();}");
        stage(GL_FRAGMENT_SHADER,"flat in vec2 ids;out vec4 c;void main(){c=vec4(ids/4.0,0.25,1.0);}");
    }else{
        stage(GL_VERTEX_SHADER,pt?"void main(){gl_Position=vec4(0.0,0.0,0.0,1.0);}":
                                      "in vec2 pos;void main(){gl_Position=vec4(pos,0.0,1.0);}");
        if(geo)stage(GL_GEOMETRY_SHADER,
          "layout(triangles) in;layout(triangle_strip,max_vertices=3) out;"
          "int sequence(){return gl_PrimitiveIDIn+3;}"
          "void main(){for(int i=0;i<3;i++){gl_Position=gl_in[i].gl_Position;gl_PrimitiveID=sequence();EmitVertex();}EndPrimitive();}");
        if(pt)stage(GL_FRAGMENT_SHADER,"vec2 pointUV(){return gl_PointCoord;}out vec4 c;void main(){c=vec4(pointUV(),0.25,1.0);}");
        else if(facing)stage(GL_FRAGMENT_SHADER,"bool facingValue(){return gl_FrontFacing;}out vec4 c;void main(){c=vec4(facingValue()?1.0:0.0,0.5,0.25,1.0);}");
        else stage(GL_FRAGMENT_SHADER,"int prim(){return gl_PrimitiveID;}out vec4 c;void main(){c=vec4(float(prim())/8.0,0.5,0.25,1.0);}");
    }
    FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");FN(LINKPROGRAM,LinkProgram)(p);
    I linked=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&linked);
    if(!linked){char msg[2048]={};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,sizeof msg,nullptr,msg);puts(msg);}
    require(linked,"link stages");FN(USEPROGRAM,UseProgram)(p);
    if(geo||k=="frag"){
        float vertices[]={-1,-1,3,-1,-1,3,-1,-1,3,-1,-1,3};
        FN(BUFFERDATA,BufferData)(GL_ARRAY_BUFFER,sizeof vertices,vertices,GL_STATIC_DRAW);
    }
    unsigned pixels=0;
    for(int flip:{0,1,0}){
        zero4();
        if(inst)FN(DRAWARRAYSINSTANCED,DrawArraysInstanced)(GL_TRIANGLES,0,3,flip?4:2);
        else if(pt){
            glPointSize(16);FN(POINTPARAMETERI,PointParameteri)(GL_POINT_SPRITE_COORD_ORIGIN,flip?GL_LOWER_LEFT:GL_UPPER_LEFT);
            glDrawArrays(GL_POINTS,0,1);
        }else{
            if(facing)glFrontFace(flip?GL_CW:GL_CCW);
            glDrawArrays(GL_TRIANGLES,0,facing||!flip?3:6);
        }
        ok("draw");
        for(int x:{41,46,51,54})for(int y:{42,49,53}){
            unsigned char q[4]={};glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,q);ok("read");
            double r=inst?.5:facing?1.-flip:pt?(x-39.5)/16.:((geo?3.:0.)+flip)/8.;
            double g=inst?(flip?.75:.25):pt?(flip?(y-39.5):(55.5-y))/16.:.5;
            double ref[]={r,g,.25,1.};
            for(int i=0;i<4;++i)if(std::abs(double(q[i])-255.*ref[i])>1.01){
                printf("flip=%d pos=%d/%d actual=%u,%u,%u,%u expected=%g,%g,0.25,1\n",flip,x,y,q[0],q[1],q[2],q[3],r,g);
                require(false,"built-in value");}
            ++pixels;
        }
    }
    drop(p);printf("PASS stage101 %s pixels=%u\n",argv[1],pixels);
}
