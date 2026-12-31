#pragma once
static void checkPixel(int x,int y,int r,int g,int b){
    GLubyte v[4]={};glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,v);
    printf(" (%d,%d)=%d,%d,%d",x,y,v[0],v[1],v[2]);
    require(abs(v[0]-r)<=2&&abs(v[1]-g)<=2&&abs(v[2]-b)<=2,"pixel mismatch");
}
static void simple(const char* label){
    glClear(GL_COLOR_BUFFER_BIT);glDrawArrays(GL_TRIANGLES,0,3);
    printf("%s",label);checkPixel(32,32,51,153,204);checkPixel(1,1,0,0,0);puts("");ok(label);
}
#include "extra.hpp"
static void samples(API& gl,bool indexed,int size,int leftR,int leftG,int rightG,const char* label){
    glViewport(0,0,size,size);glClear(GL_COLOR_BUFFER_BIT);
    if(indexed)gl.DrawElementsInstanced(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,nullptr,2);
    else gl.DrawArraysInstanced(GL_TRIANGLES,0,3,2);
    printf("%s",label);checkPixel(size/4,size/2,leftR,leftG,102);
    checkPixel(3*size/4,size/2,51,rightG,102);checkPixel(size/2,size/2,0,0,0);puts("");ok(label);
    std::vector<unsigned char> pix(size*size*4);
    glReadPixels(0,0,size,size,GL_RGBA,GL_UNSIGNED_BYTE,pix.data());
    std::ofstream o(string(label)+".rgba",std::ios::binary);
    o.write((const char*)pix.data(),pix.size());require(o.good(),"frame capture");
}
static void replaceText(string& s,const string& find,const string& v){
    size_t at=0;bool done=false;
    while((at=s.find(find,at))!=string::npos){s.replace(at,find.size(),v);at+=v.size();done=true;}
    require(done,"variant token");
}
static void vaoTest(API& gl,GLuint vbo,GLuint ebo){
    GLuint va[2];gl.GenVertexArrays(2,va);
    require(!gl.IsVertexArray(va[0]),"generated / bound distinction");
    gl.BindVertexArray(va[0]);require(gl.IsVertexArray(va[0]),"vao query");
    gl.vertex(vbo);gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER,ebo);
    gl.BindVertexArray(va[1]);
    float pts[]={0.45f,-0.7f,0.95f,-0.7f,0.7f,0.7f};unsigned short rev[]={2,1,0};
    GLuint v2=gl.buffer(GL_ARRAY_BUFFER,pts,sizeof pts),e2=gl.buffer(GL_ELEMENT_ARRAY_BUFFER,rev,sizeof rev);
    gl.vertex(v2);
    for(int i=0;i<4;i++){
        gl.BindVertexArray(va[i%2]);GLint active=-1,elem=-1,arr=-1,at=-1;
        glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&active);glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING,&elem);
        glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&arr);gl.GetVertexAttribiv(0,GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING,&at);
        require((GLuint)active==va[i%2]&&(GLuint)elem==(i%2?e2:ebo)&&(GLuint)arr==v2&&(GLuint)at==(i%2?v2:vbo),"vao restore");
        glClear(GL_COLOR_BUFFER_BIT);glDrawElements(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,nullptr);
        printf("VAO%d ",i%2);
        if(i%2){checkPixel(32,32,0,0,0);checkPixel(54,32,51,153,204);}
        else checkPixel(32,32,51,153,204);
        puts("");ok("VAO draw");
    }
    gl.DeleteVertexArrays(2,va);
    GLint val=-1;glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&val);
    require(!gl.IsVertexArray(va[0])&&val==0,"VAO delete");
    gl.BindVertexArray(va[0]);require(glGetError()==GL_INVALID_OPERATION,"invalid VAO should fail");
    gl.BindBuffer(GL_ARRAY_BUFFER,vbo);gl.DeleteBuffers(1,&v2);gl.DeleteBuffers(1,&e2);
    ok("VAO lifecycle");
}
static void contexts(Window& w){
    auto original=stats();auto other=wglCreateContext(w.dc);require(other,"second context");
    require(wglMakeCurrent(w.dc,other),"switch context");
    auto fresh=stats();GLint a=-1;
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&a);
    require(fresh.serial!=original.serial&&!fresh.translates&&!a,"independent contexts");
    require(wglMakeCurrent(nullptr,nullptr),"release context");
    require(!wglGetProcAddress("gl32LabInspectV1"),"no current context");
    require(wglMakeCurrent(w.dc,w.rc)&&stats().serial==original.serial,"restore context");
    require(wglDeleteContext(other),"delete context");
    puts("contexts=PASS");
}
static void runDraws(Window& w,bool timings){
    bool local=inspector!=nullptr;API gl;
    const float pts[]={-0.8f,-0.8f,0.8f,-0.8f,0,0.8f};unsigned short idx[]={0,1,2};
    glViewport(0,0,64,64);glDisable(GL_DITHER);glClearColor(0,0,0,1);
    GLuint vbo=gl.buffer(GL_ARRAY_BUFFER,pts,sizeof pts),ebo=gl.buffer(GL_ELEMENT_ARRAY_BUFFER,idx,sizeof idx);
    gl.vertex(vbo);
    string vs="#version 120\nattribute vec2 aPos;void main(){gl_Position=vec4(aPos,0.,1.);}\n";
    string fs="#version 120\nvoid main(){gl_FragColor=vec4(0.2,0.6,0.8,1.0);}\n";
    GLuint basic=gl.program(vs,fs);
    simple("native120");
    GLuint tex=0,fbo=0;glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,64,64,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);glBindTexture(GL_TEXTURE_2D,0);
    gl.GenFramebuffers(1,&fbo);gl.BindFramebuffer(GL_FRAMEBUFFER,fbo);
    gl.FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
    glDrawBuffer(GL_COLOR_ATTACHMENT0);glReadBuffer(GL_COLOR_ATTACHMENT0);
    require(gl.CheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"FBO complete");
    simple("FBO_RGBA8");
    extensionTests(gl,fbo,tex);
    if(local)vaoTest(gl,vbo,ebo);
    gl.UseProgram(0);gl.DeleteProgram(basic);
    string vert=file(local?"case150.vert":"case120.vert"),frag=file(local?"case150.frag":"case120.frag");
    double rate=tickRate();auto start=ticks();
    GLuint p=gl.program(vert,frag);
    printf("program_build_ms=%.4f\n",1e3*(ticks()-start)/rate);
    samples(gl,false,64,102,102,204,"arrays");samples(gl,true,64,102,102,204,"elements");
    auto old=stats();GLuint again=gl.program(vert,frag);
    if(local)require(stats().hits==old.hits+2&&stats().translates==old.translates,"cache reuse");
    gl.UseProgram(0);gl.DeleteProgram(again);
    string v2=vert,f2=frag;
    replaceText(v2,"instanceIndex","valueId");replaceText(f2,"instanceIndex","valueId");
    replaceText(f2,"i, 1.0, 2.0","i, 2.0, 3.0");replaceText(f2,"2.5 + i","0.5 + i");
    if(local)replaceText(f2,"color","customResult");
    GLuint second=gl.program(v2,f2);
    samples(gl,true,48,153,0,102,"variant");
    gl.UseProgram(0);gl.DeleteProgram(second);
    if(local){
        gl.shader(GL_FRAGMENT_SHADER,"#version 150\nout vec4 col;\nvoid main(){col=vec4(float(1u));uint x=1u;}",false);
        require(!wglGetProcAddress("glBlitFramebuffer")&&!wglGetProcAddress("glTexImage2DMultisample"),"unimplemented functions");
        auto fence=(PFNGLFENCESYNCPROC)wglGetProcAddress("glFenceSync");
        auto valid=(PFNGLISSYNCPROC)wglGetProcAddress("glIsSync");
        auto release=(PFNGLDELETESYNCPROC)wglGetProcAddress("glDeleteSync");
        require(fence&&valid&&release,"sync addresses");
        auto done=fence(GL_SYNC_GPU_COMMANDS_COMPLETE,0);require(done&&valid(done),"completed draw");
        release(done);require(!valid(done),"released fence");
        auto request=(HGLRC(WINAPI*)(HDC,HGLRC,const int*))wglGetProcAddress("wglCreateContextAttribsARB");
        int attributes[]={0x2091,3,0x2092,2,0x9126,1,0};
        require(request&&!request(w.dc,nullptr,attributes)&&GetLastError()==0x2095&&wglGetCurrentContext()==w.rc,"3.2 rejected, current context preserved");
        contexts(w);
    }
    gl.UseProgram(p);
    samples(gl,true,64,102,102,204,"restored");
    if(timings)bench(gl);
    gl.UseProgram(0);gl.DeleteProgram(p);gl.DisableVertexAttribArray(0);
    gl.DeleteBuffers(1,&vbo);gl.DeleteBuffers(1,&ebo);
    gl.BindFramebuffer(GL_FRAMEBUFFER,0);gl.DeleteFramebuffers(1,&fbo);glDeleteTextures(1,&tex);
    ok("cleanup");
    if(local){
        auto st=stats();printf("translations=%u cache_hits=%u rejected=%u vao_changes=%u\n",st.translates,st.hits,st.failures,st.vaoChanges);
    }
}
