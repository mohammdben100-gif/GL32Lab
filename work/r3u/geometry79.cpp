#define INCLUDE64
#include "lab/feature63.cpp"
#undef main
int main(int argc,char** argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window win;require(wglMakeCurrent(win.dc,win.rc),"context");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx&&argc==2,"D3D and case required");setup();
 string k=argv[1];
 if(k=="raster"||k=="gsraster"){
    F pair[]={-0.5f,0,0.5f,0};
    FN(BUFFERDATA,BufferData)(GL_ARRAY_BUFFER,sizeof pair,pair,GL_STATIC_DRAW);
    U p=FN(CREATEPROGRAM,CreateProgram)();
    for(auto s:{shader(GL_VERTEX_SHADER,"#version 150\nin vec2 pos;void main(){gl_Position=vec4(pos,0.0,1.0);gl_PointSize=8.0+pos.x*8.0;}"),
           shader(GL_FRAGMENT_SHADER,"#version 150\nout vec4 c;void main(){c=vec4(1.0);}")}){
        FN(ATTACHSHADER,AttachShader)(p,s);FN(DELETESHADER,DeleteShader)(s);
    }
    if(k=="gsraster"){
        auto s=shader(GL_GEOMETRY_SHADER,"#version 150\nlayout(points) in;layout(points,max_vertices=1) out;void main(){gl_Position=gl_in[0].gl_Position;gl_PointSize=gl_in[0].gl_PointSize+2.0;EmitVertex();}");
        FN(ATTACHSHADER,AttachShader)(p,s);FN(DELETESHADER,DeleteShader)(s);
    }
    FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");FN(LINKPROGRAM,LinkProgram)(p);
    I linked=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&linked);require(linked,"raster link");
    FN(USEPROGRAM,UseProgram)(p);glPointSize(8);
    for(int state:{0,1,0}){
        if(state)glEnable(0x8642);else glDisable(0x8642);
        I actual=-1;glGetIntegerv(0x8642,&actual);
        require(actual==state&&glIsEnabled(0x8642)==state,"program point size query");
        zero4();glDrawArrays(GL_POINTS,0,2);ok("raster");
        unsigned char out[96*96*4];glReadPixels(0,0,96,96,GL_RGBA,GL_UNSIGNED_BYTE,out);ok("read");
        unsigned errors=0;
        for(int y=0;y<96;y++)for(int x=0;x<96;x++){
            int center=x<48?24:72,r=state?(x<48?2:6)+(k=="gsraster"):4;
            bool lit=x>=center-r&&x<center+r&&y>=48-r&&y<48+r;
            errors+=out[(y*96+x)*4]!=(lit?255:0);
        }
        printf("state=%d errors=%u\n",state,errors);require(!errors,"point size mask");
    }
    drop(p);printf("PASS geometry79 %s\n",k.c_str());return 0;
 }
 bool line=k=="line",adj=k=="adj",id=k=="id",sz=k=="size",empty=k=="empty",branch=k=="branch";
 U mode=line?GL_LINES_ADJACENCY:adj?GL_TRIANGLES_ADJACENCY:GL_TRIANGLES;
 F verts[]={-1,-1,3,-1,-1,3,0,0,0,0,0,0};
 if(adj){verts[2]=0;verts[4]=3;verts[5]=-1;verts[8]=-1;verts[9]=3;}
 FN(BUFFERDATA,BufferData)(GL_ARRAY_BUFFER,sizeof verts,verts,GL_STATIC_DRAW);
 string vs=sz?"#version 150\nin vec2 pos;void main(){gl_Position=vec4(pos,0.0,1.0);gl_PointSize=pos.x+3.0;}":v4;
 string g="#version 150\nlayout("+string(line?"lines_adjacency":adj?"triangles_adjacency":"triangles")+") in;layout(triangle_strip,max_vertices=3) out;void main(){";
 auto emit=[&](int j){return "gl_Position=gl_in["+std::to_string(adj?j*2:j)+"].gl_Position;"+(id?"gl_PrimitiveID=gl_PrimitiveIDIn+7;":"")+"EmitVertex();";};
 string tri=emit(0)+emit(1)+emit(2)+"EndPrimitive();";
 if(branch)g+="if(gl_PrimitiveIDIn==0){"+tri+"}else{"+emit(0)+"EndPrimitive();}";
 else if(sz)g+="if(gl_in[1].gl_PointSize==6.0){"+tri+"}";
 else if(!empty)g+=tri;
 g+="}";
 string f="#version 150\nout vec4 c;void main(){c=vec4(0.25,0.5,0.75,1.0);";
 if(id)f+="if(gl_PrimitiveID!=7)c=vec4(1.0);";
 f+="}";
 U p=FN(CREATEPROGRAM,CreateProgram)();
 for(auto s:{shader(GL_VERTEX_SHADER,vs),shader(GL_GEOMETRY_SHADER,g),shader(GL_FRAGMENT_SHADER,f)}){
    FN(ATTACHSHADER,AttachShader)(p,s);FN(DELETESHADER,DeleteShader)(s);
 }
 FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");FN(LINKPROGRAM,LinkProgram)(p);
 I n=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&n);
 if(!n){char msg[2048]={};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,2047,nullptr,msg);puts(msg);}
 require(n,"link");FN(USEPROGRAM,UseProgram)(p);zero4();
 glDrawArrays(mode,0,line?4:adj?6:3);ok("draw");
 for(int x:{13,53,84})pixel(x,23,empty?0:64,empty?0:128,empty?0:191);
 drop(p);glFinish();ok("finish");printf("PASS geometry79 %s\n",k.c_str());
}
