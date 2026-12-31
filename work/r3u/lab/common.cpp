#include "api.hpp"
#define FN(t,n) auto n=(PFNGL##t##PROC)wglGetProcAddress("gl"#n)
static void pixel(int r,int g,int b){
    GLubyte p[4]={};glReadPixels(8,8,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);
    printf("pixel=%u,%u,%u\n",p[0],p[1],p[2]);ok("read pixels");
    require(abs(p[0]-r)<=1&&abs(p[1]-g)<=1&&abs(p[2]-b)<=1,"pixel mismatch");
}
static void syncCheck(Window& w){
    FN(FENCESYNC,FenceSync); FN(ISSYNC,IsSync); FN(DELETESYNC,DeleteSync);
    FN(GETSYNCIV,GetSynciv); FN(CLIENTWAITSYNC,ClientWaitSync);FN(WAITSYNC,WaitSync);
    require(FenceSync&&IsSync&&DeleteSync&&GetSynciv&&ClientWaitSync&&WaitSync,"sync addresses");
    require(!FenceSync(0,0)&&glGetError()==GL_INVALID_ENUM,"sync condition");
    require(!FenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,1)&&glGetError()==GL_INVALID_VALUE,"sync flags");
    glClearColor(.25f,.75f,.125f,1);glClear(GL_COLOR_BUFFER_BIT);
    auto sync=FenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
    require(sync&&IsSync(sync)&&!IsSync(nullptr),"sync handles");
    auto test=ClientWaitSync(sync,GL_SYNC_FLUSH_COMMANDS_BIT,1000000000ull);
    require(test==GL_ALREADY_SIGNALED||test==GL_CONDITION_SATISFIED,"completion");
    GLsizei len=0;GLint v=-1;GetSynciv(sync,GL_SYNC_STATUS,1,&len,&v);
    require(len==1&&v==GL_SIGNALED,"status");
    WaitSync(sync,0,GL_TIMEOUT_IGNORED);ok("server wait");pixel(64,191,32);
    WaitSync(sync,0,1);require(glGetError()==GL_INVALID_VALUE,"server timeout");
    require(ClientWaitSync(sync,2,0)==GL_WAIT_FAILED&&glGetError()==GL_INVALID_VALUE,"client flags");
    Window other;require(wglMakeCurrent(other.dc,other.rc)&&!IsSync(sync),"isolated");
    require(wglMakeCurrent(w.dc,w.rc)&&IsSync(sync),"restored");
    Window shared;require(wglShareLists(w.rc,shared.rc)&&wglMakeCurrent(shared.dc,shared.rc)&&IsSync(sync),"group");
    DeleteSync(sync);require(wglMakeCurrent(w.dc,w.rc)&&!IsSync(sync),"delete across group");
    DeleteSync(sync);require(glGetError()==GL_INVALID_VALUE,"double delete");
    DeleteSync(nullptr);ok("cleanup");puts("sync=PASS");
}
static void rangeCheck(API& a){
    FN(MAPBUFFERRANGE,MapBufferRange);FN(FLUSHMAPPEDBUFFERRANGE,FlushMappedBufferRange);
    FN(UNMAPBUFFER,UnmapBuffer); FN(GETBUFFERPARAMETERIV,GetBufferParameteriv);
    FN(GETBUFFERPARAMETERI64V,GetBufferParameteri64v);FN(GETBUFFERPOINTERV,GetBufferPointerv);
    FN(GETBUFFERSUBDATA,GetBufferSubData);
    require(MapBufferRange&&FlushMappedBufferRange&&UnmapBuffer&&GetBufferParameteriv&&GetBufferParameteri64v&&GetBufferPointerv&&GetBufferSubData,"range addresses");
    GLuint b;GLenum t=GL_ARRAY_BUFFER;
    a.GenBuffers(1,&b);a.BindBuffer(t,b);GLuint data[]={11,22,33,44,55};
    a.BufferData(t,sizeof data,data,GL_DYNAMIC_DRAW);
    require(!MapBufferRange(t,-1,8,GL_MAP_WRITE_BIT)&&glGetError()==GL_INVALID_VALUE,"negative offset");
    require(!MapBufferRange(t,16,8,GL_MAP_READ_BIT)&&glGetError()==GL_INVALID_VALUE,"outside buffer");
    require(!MapBufferRange(t,0,4,GL_MAP_READ_BIT|GL_MAP_INVALIDATE_RANGE_BIT)&&glGetError()==GL_INVALID_OPERATION,"invalid flags");
    auto flags=GL_MAP_WRITE_BIT|GL_MAP_FLUSH_EXPLICIT_BIT;
    auto p=(GLuint*)MapBufferRange(t,4,12,flags);require(p!=nullptr,"mapped range");
    GLint v=-1;GLint64 off=-1;void* q=nullptr;
    GetBufferParameteriv(t,GL_BUFFER_MAP_LENGTH,&v);GetBufferParameteri64v(t,GL_BUFFER_MAP_OFFSET,&off);GetBufferPointerv(t,GL_BUFFER_MAP_POINTER,&q);
    require(v==12&&off==4&&p==q,"map state");
    GetBufferParameteriv(t,GL_BUFFER_ACCESS_FLAGS,&v);require(v==flags,"access flags");
    require(!MapBufferRange(t,0,4,GL_MAP_READ_BIT)&&glGetError()==GL_INVALID_OPERATION,"double map");
    p[0]=101;p[1]=102;p[2]=103;
    FlushMappedBufferRange(t,8,5);require(glGetError()==GL_INVALID_VALUE,"relative bounds");
    FlushMappedBufferRange(t,0,12);ok("flush valid");
    require(UnmapBuffer(t),"unmap");
    GetBufferSubData(t,0,sizeof(data),data);
    require(data[0]==11&&data[1]==101&&data[2]==102&&data[3]==103&&data[4]==55,"preserved bytes");
    p=(GLuint*)MapBufferRange(t,8,4,GL_MAP_READ_BIT);require(p&&*p==102,"read subrange");
    FlushMappedBufferRange(t,0,4);require(glGetError()==GL_INVALID_OPERATION,"flush read");
    require(UnmapBuffer(t),"unmap read");GetBufferParameteriv(t,GL_BUFFER_MAP_LENGTH,&v);require(v==0,"length reset");
    a.DeleteBuffers(1,&b);ok("range cleanup");puts("range=PASS");
}
static void shaderCheck(API& a,bool mrt){
    GLuint fb,t[2];a.GenFramebuffers(1,&fb);a.BindFramebuffer(GL_FRAMEBUFFER,fb);glGenTextures(2,t);
    for(int i=0;i<2;++i){
        glBindTexture(GL_TEXTURE_2D,t[i]);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,16,16,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
        a.FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0+i,GL_TEXTURE_2D,t[i],0);
    }
    GLenum bufs[]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};FN(DRAWBUFFERS,DrawBuffers);require(DrawBuffers,"multiple draw buffers");
    DrawBuffers(mrt?2:1,bufs);require(a.CheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"framebuffer");
    glViewport(0,0,16,16);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
    GLfloat verts[]={-1,-1,3,-1,-1,3};
    a.VertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,verts);a.EnableVertexAttribArray(0);
    string vs="#version 150\nin vec2 aPos;void main(){gl_Position=vec4(aPos,0.,1.);}";
    GLuint p=0;
    if(mrt){
        FN(BINDFRAGDATALOCATION,BindFragDataLocation);FN(GETFRAGDATALOCATION,GetFragDataLocation);
        require(BindFragDataLocation&&GetFragDataLocation,"fragment output addresses");
        GLuint v=a.shader(GL_VERTEX_SHADER,vs),f=a.shader(GL_FRAGMENT_SHADER,"#version 150\nout vec4 red;out vec4 green;void main(){red=vec4(1.,0.,0.,1.);green=vec4(0.,1.,0.,1.);}");
        p=a.CreateProgram();a.AttachShader(p,v);a.AttachShader(p,f);a.BindAttribLocation(p,0,"aPos");
        BindFragDataLocation(p,1,"red");BindFragDataLocation(p,0,"green");a.LinkProgram(p);
        GLint status=0;a.GetProgramiv(p,GL_LINK_STATUS,&status);require(status,"MRT link");
        require(GetFragDataLocation(p,"red")==1&&GetFragDataLocation(p,"green")==0&&GetFragDataLocation(p,"missing")==-1,"locations");
        a.UseProgram(p);glDrawArrays(GL_TRIANGLES,0,3);glReadBuffer(bufs[0]);pixel(0,255,0);glReadBuffer(bufs[1]);pixel(255,0,0);
        BindFragDataLocation(p,0,"red");BindFragDataLocation(p,1,"green");require(GetFragDataLocation(p,"red")==1,"pending locations");
        a.LinkProgram(p);a.GetProgramiv(p,GL_LINK_STATUS,&status);require(status&&GetFragDataLocation(p,"red")==0,"relink");
        a.UseProgram(p);glDrawArrays(GL_TRIANGLES,0,3);glReadBuffer(bufs[0]);pixel(255,0,0);glReadBuffer(bufs[1]);pixel(0,255,0);
        a.DeleteShader(v);a.DeleteShader(f);
    }else{
        p=a.program(vs,"#version 130\nprecision highp float;\nvoid main(){highp vec3 a=vec3(-1.8,2.2,-3.2);gl_FragColor=vec4(abs(trunc(a))*.25,1.);}");
        glDrawArrays(GL_TRIANGLES,0,3);pixel(64,128,191);a.UseProgram(0);a.DeleteProgram(p);
        p=a.program(vs,"#version 150 compatibility\nvoid main(){gl_FragData[0]=vec4(round(vec3(1.2,1.8,2.9))*.25,1.);}");
        glDrawArrays(GL_TRIANGLES,0,3);pixel(64,128,191);
    }
    a.UseProgram(0);a.DeleteProgram(p);a.DisableVertexAttribArray(0);
    a.BindFramebuffer(GL_FRAMEBUFFER,0);a.DeleteFramebuffers(1,&fb);glDeleteTextures(2,t);ok("shader cleanup");puts(mrt?"mrt=PASS":"glsl=PASS");
}
static void baseCheck(API& a){
    FN(DRAWELEMENTSBASEVERTEX,DrawElementsBaseVertex);FN(DRAWRANGEELEMENTSBASEVERTEX,DrawRangeElementsBaseVertex);
    FN(DRAWELEMENTSINSTANCEDBASEVERTEX,DrawElementsInstancedBaseVertex);FN(MULTIDRAWELEMENTSBASEVERTEX,MultiDrawElementsBaseVertex);
    FN(GETVERTEXATTRIBPOINTERV,GetVertexAttribPointerv);
    require(DrawElementsBaseVertex&&DrawRangeElementsBaseVertex&&DrawElementsInstancedBaseVertex&&MultiDrawElementsBaseVertex,"base addresses");
    GLuint p=a.program("#version 150\nin vec2 aPos;void main(){gl_Position=vec4(aPos,0.,1.);}","#version 150\nout vec4 target;void main(){target=vec4(.75,.25,.5,1.);}");
    GLuint vao=0;a.GenVertexArrays(1,&vao);a.BindVertexArray(vao);
    GLfloat positions[]={-5,-5,-5,-5,-5,-5,-1,-1,3,-1,-1,3};
    GLushort indices[]={0,1,2,4,5,6};
    auto vb=a.buffer(GL_ARRAY_BUFFER,positions,sizeof positions);auto eb=a.buffer(GL_ELEMENT_ARRAY_BUFFER,indices,sizeof indices);
    a.VertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,nullptr);a.EnableVertexAttribArray(0);a.BindBuffer(GL_ARRAY_BUFFER,0);
    glClearColor(0,0,0,1);
    auto clear=[](){glClear(GL_COLOR_BUFFER_BIT);};
    clear();DrawElementsBaseVertex(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,nullptr,0);pixel(0,0,0);
    clear();DrawElementsBaseVertex(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,nullptr,3);pixel(191,64,128);
    clear();DrawRangeElementsBaseVertex(GL_TRIANGLES,0,2,3,GL_UNSIGNED_SHORT,nullptr,3);pixel(191,64,128);
    clear();DrawElementsInstancedBaseVertex(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,nullptr,2,3);pixel(191,64,128);
    GLsizei count[]={3,3};GLint bases[]={0,-1};const void* offsets[]={nullptr,(void*)6};
    clear();MultiDrawElementsBaseVertex(GL_TRIANGLES,count,GL_UNSIGNED_SHORT,offsets,2,bases);pixel(191,64,128);
    void* addr=(void*)1;GetVertexAttribPointerv(0,GL_VERTEX_ATTRIB_ARRAY_POINTER,&addr);
    GLint element=0,buf=-1;glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING,&element);glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&buf);
    require(!addr&&!buf&&GLuint(element)==eb,"restore bindings");
    DrawRangeElementsBaseVertex(GL_TRIANGLES,3,2,3,GL_UNSIGNED_SHORT,nullptr,0);
    require(glGetError()==GL_INVALID_VALUE,"range error");
    DrawElementsBaseVertex(GL_TRIANGLES,3,GL_FLOAT,nullptr,3);require(glGetError()==GL_INVALID_ENUM,"index type");
    a.BindVertexArray(0);a.DeleteVertexArrays(1,&vao);
    a.DeleteBuffers(1,&eb);a.DeleteBuffers(1,&vb);a.UseProgram(0);a.DeleteProgram(p);ok("base cleanup");puts("base=PASS");
}
int main(int argc,char**argv){
    SetErrorMode(3);setbuf(stdout,nullptr);require(argc==2,"test name");
    Window w;require(wglMakeCurrent(w.dc,w.rc),"make current");
    printf("actual=%s gpu=%s\n",glGetString(GL_VERSION),glGetString(GL_RENDERER));
    inspector=(Inspect)wglGetProcAddress("gl32LabInspectV1");require(inspector,"local wrapper");API a;
    string mode=argv[1];
    if(mode=="base")baseCheck(a);else if(mode=="sync")syncCheck(w);else if(mode=="range")rangeCheck(a);else if(mode=="mrt"||mode=="glsl")shaderCheck(a,mode=="mrt");else return 1;
    return 0;
}
