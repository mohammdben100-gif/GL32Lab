#include "api.hpp"
static void color(int x,int r,int g,int b){
    GLubyte p[4]={};glReadPixels(x,33,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);ok("pixel");
    printf("x=%d rgb=%d,%d,%d expected=%d,%d,%d\n",x,p[0],p[1],p[2],r,g,b);
    require(abs(p[0]-r)<=1&&abs(p[1]-g)<=1&&abs(p[2]-b)<=1,"pixel comparison");
}
int main(int argc,char** argv){
    SetErrorMode(3);setbuf(stdout,nullptr);require(argc==2,"case");
    Window w;require(wglMakeCurrent(w.dc,w.rc),"window");
    inspector=(Inspect)wglGetProcAddress("gl32LabInspectV1");require(inspector,"wrapper");
    API a;string mode=argv[1];
    printf("version=%s shader=%s\n",glGetString(GL_VERSION),glGetString(GL_SHADING_LANGUAGE_VERSION));
    GLfloat vertices[]={-1,-1,3,-1,-1,3};
    GLuint vb=a.buffer(GL_ARRAY_BUFFER,vertices,sizeof vertices);
    a.VertexAttribPointer(0,2,GL_FLOAT,0,0,nullptr);a.EnableVertexAttribArray(0);
    glViewport(0,0,96,96);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
    GLuint prog=0;
    if(mode=="affine"){
        prog=a.program(R"(#version 150
in vec2 aPos;
noperspective out float noPersp;
out float standard;
void main(){
    float w=aPos.x>0.0?4.0:1.0;noPersp=aPos.x>0.0?1.0:0.0;
    standard=noPersp;gl_Position=vec4(aPos*w,0.,w);
    if(aPos.x<1.0)return;
})",R"(#version 150
noperspective in float noPersp;
in float standard;
out vec4 color;
void main(){color=vec4(noPersp,standard,gl_FragCoord.w,1.0);})");
        glDrawArrays(GL_TRIANGLES,0,3);
        for(int x:{1,31,63,91}){
            double t=(x+.5)/192.,q=1-.75*t;
            color(x,int(round(t*255)),int(round(255*t*.25/q)),int(round(q*255)));
        }
    }else if(mode=="negative"){
        a.shader(GL_VERTEX_SHADER,"#version 150\nuniform sampler2D atlas;void main(){gl_Position=textureLod(atlas,vec2(.25),1.0);}",false);
        a.shader(GL_FRAGMENT_SHADER,"#version 150\nnoperspective in float v;out vec4 result;void main(){result=vec4(gl_FragCoord.x,v,0.,1.);}",false);
        a.DisableVertexAttribArray(0);a.DeleteBuffers(1,&vb);ok("rejections");puts("negative=PASS");return 0;
    }else return 3;
    a.UseProgram(0);a.DeleteProgram(prog);a.DisableVertexAttribArray(0);a.DeleteBuffers(1,&vb);ok("cleanup");
    printf("%s=PASS\n",argv[1]);return 0;
}
