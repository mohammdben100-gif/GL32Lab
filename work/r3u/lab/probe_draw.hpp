static void baseDraws(){
    const char* vs=R"(#version 150
    in vec2 pos; out vec4 vColor;
    void main(){
        gl_Position=vec4(pos.x+float(gl_InstanceID),pos.y,0.0,1.0);
        vColor=vec4(0.2,0.6,0.8,1.0);
    })";
    U p=program(vs,pass);
    U vao;GenVertexArrays(1,&vao);BindVertexArray(vao);require(IsVertexArray(vao),"VAO active");
    F data[]={-.875f,-.6f,-.125f,-.6f,-.5f,.6f,.125f,-.6f,.875f,-.6f,.5f,.6f};
    unsigned short ix[]={0,1,2,0xffff,3,4,5};
    U v=buffer(GL_ARRAY_BUFFER,sizeof data,data),e=buffer(GL_ELEMENT_ARRAY_BUFFER,sizeof ix,ix);
    VertexAttribPointer(0,2,GL_FLOAT,0,0,nullptr);EnableVertexAttribArray(0);
    auto both=[](const char* label){printf("%s",label);pixel(24,48,51,153,204);pixel(72,48,51,153,204);puts("");};
    auto right=[](const char* label){printf("%s",label);pixel(24,48,0,0,0);pixel(72,48,51,153,204);puts("");};
    clear();DrawElementsBaseVertex(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,nullptr,3);right("base");
    clear();DrawRangeElementsBaseVertex(GL_TRIANGLES,0,2,3,GL_UNSIGNED_SHORT,nullptr,3);right("range");
    I n[]={3,3},base[]={0,3};const void* offsets[]={nullptr,nullptr};
    clear();MultiDrawElementsBaseVertex(GL_TRIANGLES,n,GL_UNSIGNED_SHORT,offsets,2,base);both("multi");
    clear();DrawElementsInstancedBaseVertex(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,(void*)8,2,-3);both("negative_base");
    clear();DrawElementsInstanced(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,nullptr,2);both("draw_inst");
    clear();DrawArraysInstanced(GL_TRIANGLES,0,3,2);both("array_inst");
    PrimitiveRestartIndex(0xffff);glEnable(GL_PRIMITIVE_RESTART);
    GLint64 value=0;GetInteger64v(GL_PRIMITIVE_RESTART_INDEX,&value);require(value==65535,"restart value");
    clear();glDrawElements(GL_TRIANGLE_STRIP,7,GL_UNSIGNED_SHORT,nullptr);both("restart");pixel(48,48,0,0,0);puts("");
    glDisable(GL_PRIMITIVE_RESTART);UseProgram(0);DeleteProgram(p);
    const char* flatV=R"(#version 150
        in vec2 pos; flat out vec4 vColor;
        void main(){gl_Position=vec4(pos,0.0,1.0);vColor=vec4(float(gl_VertexID)*0.4,0.2,0.4,1.0);})";
    const char* flatF=R"(#version 150
        flat in vec4 vColor; out vec4 resultColor;
        void main(){resultColor=vColor;})";
    U flat=program(flatV,flatF);
    clear();ProvokingVertex(GL_FIRST_VERTEX_CONVENTION);glDrawArrays(GL_TRIANGLES,0,3);
    printf("first_vs_last");pixel(24,48,0,51,102);
    ProvokingVertex(GL_LAST_VERTEX_CONVENTION);glDrawArrays(GL_TRIANGLES,0,3);pixel(24,48,204,51,102);puts("");
    DeleteVertexArrays(1,&vao);require(!IsVertexArray(vao),"VAO deleted");
    DeleteBuffers(1,&v);DeleteBuffers(1,&e);UseProgram(0);DeleteProgram(flat);
    ok("base/flat");
}
static void negativeTest(Window& w){
    auto s=CreateShader(GL_FRAGMENT_SHADER);
    const char* unsupported="#version 150\nlayout(location=1) out vec4 v;void main(){v=vec4(1.0);}";
    ShaderSource(s,1,&unsupported,nullptr);CompileShader(s);I result=1;GetShaderiv(s,GL_COMPILE_STATUS,&result);
    require(!result,"unsupported layout");DeleteShader(s);
    glEnd();require(glGetError()==GL_INVALID_OPERATION,"end without begin rejected");
    glBegin(GL_TRIANGLES);glBegin(GL_TRIANGLES);glEnd();require(glGetError()==GL_INVALID_OPERATION,"nested begin rejected");
    require(!wglGetProcAddress("glNoSuchCommand"),"unknown name rejected");
    auto old=stats();auto next=wglCreateContext(w.dc);require(next&&wglMakeCurrent(w.dc,next),"new context");
    require(stats().draws==0,"isolated context");clear();pixel(24,48,0,0,0);puts("");
    require(wglMakeCurrent(w.dc,w.rc)&&stats().draws==old.draws,"restore");
    require(wglDeleteContext(next),"context destruction");
    ok("negative tests");puts("negative_contexts=PASS");
}
static void present(Window& w){
    auto swap=(BOOL(WINAPI*)(HDC))GetProcAddress(GetModuleHandleA("opengl32.dll"),"wglSwapBuffers");
    require(swap&&swap(w.dc),"DXGI swap");ok("present");puts("DXGI=PASS");
}
