#define main oldMathProbe
#include "probe3.cpp"
#undef main
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
static void roundingApp(){
    if(driver)return;
    auto p=program("#version 150\nin vec2 pos;void main(){gl_Position=vec4(pos,0.0,1.0);}",
        "#version 150\nout vec4 col;void main(){vec3 rounded=roundEven(vec3(1.5,2.5,-2.5));col=vec4(rounded.xy*0.25,rounded.z*(-0.25),1.0);}");
    glDrawArrays(GL_TRIANGLES,0,3);ok("constant rounding");putchar('\n');puts("rounding constants");
    pixel(5,40,128,128,128);drop(p);
    p=program("#version 150\nin vec2 pos;void main(){gl_Position=vec4(pos,0.0,1.0);}",
        "#version 150\nuniform vec3 val;out vec4 col;void main(){col=vec4((roundEven(val)+vec3(4.0))/8.0,1.0);}");
    I location=GL(GETUNIFORMLOCATION)("glGetUniformLocation")(p,"val");
    require(location>=0,"rounding uniform");
    for(int i=-4;i<4;i++){
        F tie=i+.5f;GL(UNIFORM3F)("glUniform3f")(location,tie-.05f,tie,tie+.05f);
        glDrawArrays(GL_TRIANGLES,0,3);
        auto byte=[](int q){return int(std::round(255.*(q+4)/8.));};
        pixel(5,40,byte(i),byte(i+(i%2!=0)),byte(i+1));
    }
    drop(p);puts("rounding_app=PASS");
}
static void matrixApp(int n){
    string num=std::to_string(n),v,f;
    if(driver){
        v="#version 120\nattribute vec2 pos;varying vec3 shade;void main(){gl_Position=vec4(pos,0.0,1.0);shade=vec3(0.5,0.25,0.5);}";
        f="#version 120\nvarying vec3 shade;void main(){gl_FragColor=vec4(shade,1.0);}";
    }else{
        v=string("#version 150 core\n#define DIM mat")+num+"\n#define VECTOR vec"+num+R"(
#if __VERSION__ != 150
#error wrong_GLSL_version
#endif
in vec2 pos;
uniform DIM transformA;
out VertexData {vec3 rgb;float opacity;} vsOut;
void main(){
    VECTOR x=VECTOR(0.0);
    x.x=1.25;x.y=0.5;
    DIM back=inverse(transformA);
    VECTOR y=back*x;
    float z=determinant(transformA)*0.125;
    vsOut.rgb=vec3(y.x,y.y,z);
    vsOut.opacity=1.0;
    gl_Position=vec4(pos,0.0,1.0);
})";
        f=R"(#version 150 core
#define PALETTE_SIZE 2
in VertexData {vec3 rgb;float opacity;} fsIn;
uniform vec4 palette[PALETTE_SIZE];
out vec4 color;
void main(){
    vec2 weights=roundEven(vec2(1.5,2.5))*0.5;
    vec4 tint=palette[palette.length()-1];
    color=vec4(fsIn.rgb.xy*weights,fsIn.rgb.z,fsIn.opacity)*tint;
})";
    }
    auto p=program(v,f);
    if(!driver){
        auto loc=GL(GETUNIFORMLOCATION)("glGetUniformLocation");
        I m=loc(p,"transformA"),a=loc(p,"palette[0]");require(m>=0&&a>=0,"uniform locations");
        F matrix[16]={};for(int i=0;i<n;i++)matrix[i*n+i]=i<2?2.f:1.f;
        matrix[n]=1;
        if(n==2)GL(UNIFORMMATRIX2FV)("glUniformMatrix2fv")(m,1,0,matrix);
        if(n==3)GL(UNIFORMMATRIX3FV)("glUniformMatrix3fv")(m,1,0,matrix);
        if(n==4)GL(UNIFORMMATRIX4FV)("glUniformMatrix4fv")(m,1,0,matrix);
        F palette[8]={1,0,0,1,1,1,1,1};
        GL(UNIFORM4FV)("glUniform4fv")(a,2,palette);ok("matrix and uniform array");
    }
    glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);glDrawArrays(GL_TRIANGLES,0,3);ok("math draw");
    std::vector<GLubyte> frame(96*96*4);
    glReadPixels(0,0,96,96,GL_RGBA,GL_UNSIGNED_BYTE,frame.data());ok("read math image");
    pixel(50,42,128,64,128);
    const int expected[]={128,64,128,255};int error=0;
    for(size_t i=0;i<frame.size();i++)error=std::max(error,std::abs(int(frame[i])-expected[i%4]));
    require(error<=1,"reference formula");
    std::ofstream file("matrix"+num+".rgba",std::ios::binary);file.write((char*)frame.data(),frame.size());file.close();require(file.good(),"frame file");
    drop(p);printf("dimension=%d max_delta=%d pixels=9216\n",n,error);
}
int main(int argc,char** argv){
    SetErrorMode(3);setbuf(stdout,nullptr);
    string mode=argc>1?argv[1]:"local";
    driver=mode=="native";dx=mode=="gpu"||mode=="samples";
    GLFWwindow* w=nullptr;Window* d=nullptr;
    if(dx){d=new Window;require(wglMakeCurrent(d->dc,d->rc),"raw WGL");}
    else{
        require(glfwInit(),"GLFW");
        glfwWindowHint(GLFW_VISIBLE,0);glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,2);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,1);
        w=glfwCreateWindow(96,96,"GLSL 150 application",nullptr,nullptr);require(w!=nullptr,"GLFW 2.1");glfwMakeContextCurrent(w);
    }
    printf("arch=%d context=%s language=%d version=%s renderer=%s\n",int(sizeof(void*)*8),dx?"WGL":"GLFW",driver?120:150,glGetString(GL_VERSION),glGetString(GL_RENDERER));
    require((addr("gl32LabInspectV1")!=nullptr)==(!driver&&!dx)&&(addr("gl32LabD3DInfoV2")!=nullptr)==dx,"backend");
    setup();roundingApp();for(int n=2;n<=4;n++)matrixApp(n);
    if(dx)delete d;else {glfwSwapBuffers(w);require(glfwGetError(nullptr)==0,"swap");glfwDestroyWindow(w);glfwTerminate();}
    puts("matrix_app=PASS");return 0;
}
