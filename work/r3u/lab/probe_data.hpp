#include "probe_attr.hpp"
static void buffers(){
    U raw[8]={5,8,11,17,77,99,34,65537},empty[8]={};
    U b[]={buffer(GL_COPY_READ_BUFFER,32,raw),buffer(GL_COPY_WRITE_BUFFER,32,empty)};
    GLint64 n=0;GetBufferParameteri64v(GL_COPY_READ_BUFFER,GL_BUFFER_SIZE,&n);require(n==32,"buffer size");
    CopyBufferSubData(GL_COPY_READ_BUFFER,GL_COPY_WRITE_BUFFER,8,4,16);
    U* w=(U*)MapBufferRange(GL_COPY_WRITE_BUFFER,8,12,GL_MAP_WRITE_BIT|GL_MAP_FLUSH_EXPLICIT_BIT);
    require(w,"map write");w[1]=0xfedcba98;FlushMappedBufferRange(GL_COPY_WRITE_BUFFER,4,4);require(UnmapBuffer(GL_COPY_WRITE_BUFFER),"unmap write");
    const U* r=(U*)MapBufferRange(GL_COPY_WRITE_BUFFER,0,32,GL_MAP_READ_BIT);
    U expected[]={0,11,17,0xfedcba98,99,0,0,0};require(r&&!memcmp(r,expected,32),"mapped range, GPU copy");
    require(UnmapBuffer(GL_COPY_WRITE_BUFFER),"unmap read");
    require(!MapBufferRange(GL_COPY_WRITE_BUFFER,30,12,GL_MAP_READ_BIT)&&glGetError()==GL_INVALID_VALUE,"map range bounds");
    DeleteBuffers(2,b);ok("buffers");puts("buffer_copy_map=PASS");
}
static void syncTest(){
    auto h=FenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
    require(h&&IsSync(h),"fence");
    I v=0,n=0;GetSynciv(h,GL_SYNC_CONDITION,1,&n,&v);require(n==1&&v==GL_SYNC_GPU_COMMANDS_COMPLETE,"sync condition");
    WaitSync(h,0,GL_TIMEOUT_IGNORED);
    E answer=ClientWaitSync(h,GL_SYNC_FLUSH_COMMANDS_BIT,3000000000ull);
    require(answer==GL_ALREADY_SIGNALED||answer==GL_CONDITION_SATISFIED,"query wait");
    GetSynciv(h,GL_SYNC_STATUS,1,&n,&v);require(v==GL_SIGNALED,"signal");
    DeleteSync(h);require(!IsSync(h),"delete fence");ok("fence tests");puts("fence=PASS");
}
static void uniformTest(){
    const char* v=R"(#version 150
    in vec2 pos;
    in uvec4 codes;
    out vec4 vColor;
    uniform uint u1;
    uniform uvec2 u2;
    uniform uvec3 u3;
    uniform uvec4 u4;
    layout(std140) uniform Scene { vec4 tint; vec4 delta; };
    void main(){
       gl_Position=vec4(pos,0.0,1.0);
       vColor=vec4(float((codes.x & 255u)+u1),float(u2.y+u4.w),float(u3.z),255.0)/255.0*tint+delta;
    })";
    U p=program(v,pass);
    U b=GetUniformBlockIndex(p,"Scene");require(b==0&&GetUniformBlockIndex(p,"unknown")==GL_INVALID_INDEX,"block");
    I v0=0,n=0;char name[32]={};
    GetActiveUniformBlockName(p,b,32,&n,name);require(n==5&&string(name)=="Scene","block name");
    GetActiveUniformBlockiv(p,b,GL_UNIFORM_BLOCK_DATA_SIZE,&v0);require(v0==32,"std140 size");
    const char* names[]={"tint","delta","none"};U ids[3]={};GetUniformIndices(p,3,names,ids);
    require(ids[0]!=GL_INVALID_INDEX&&ids[1]!=GL_INVALID_INDEX&&ids[2]==GL_INVALID_INDEX,"uniform indices");
    I offsets[2];GetActiveUniformsiv(p,2,ids,GL_UNIFORM_OFFSET,offsets);require(!offsets[0]&&offsets[1]==16,"offsets");
    GetActiveUniformName(p,ids[1],32,&n,name);require(n==5&&string(name)=="delta","uniform name");
    F data[8]={1,1,1,1,0,0,0,0};U ub=buffer(GL_UNIFORM_BUFFER,32,data);
    BindBufferBase(GL_UNIFORM_BUFFER,4,ub);
    UniformBlockBinding(p,0,4);
    GetActiveUniformBlockiv(p,0,GL_UNIFORM_BLOCK_BINDING,&v0);require(v0==4,"UBO slot");
    GetIntegeri_v(GL_UNIFORM_BUFFER_BINDING,4,&v0);require(U(v0)==ub,"UBO binding");
    BindBufferRange(GL_UNIFORM_BUFFER,4,ub,0,32);
    GLint64 size=0;GetInteger64i_v(GL_UNIFORM_BUFFER_SIZE,4,&size);require(size==32,"range");
    U val[]={3,60,71,11};
    I l1=GetUniformLocation(p,"u1"),l2=GetUniformLocation(p,"u2"),l3=GetUniformLocation(p,"u3"),l4=GetUniformLocation(p,"u4");
    Uniform1ui(l1,3);Uniform2ui(l2,3,60);Uniform3ui(l3,3,60,71);Uniform4ui(l4,3,60,71,11);
    auto verify=[&](){for(I j=0;j<4;j++){U a[4]={};GetUniformuiv(p,j,a);require(!memcmp(a,val,(j+1)*4),"unsigned uniform");}};
    verify();Uniform1uiv(l1,1,val);Uniform2uiv(l2,1,val);Uniform3uiv(l3,1,val);Uniform4uiv(l4,1,val);verify();
    VertexAttribI4ui(1,0xf000000du,1,2,3);
    clear();glDrawArrays(GL_TRIANGLES,0,3);ok("integer current draw");
    printf("constant_u32");pixel(24,48,16,71,71);puts("");
    U payload[]={0xf000007fu,0,0,1,0xf000007fu,0,0,1,0xf000007fu,0,0,1};
    U vb=buffer(GL_ARRAY_BUFFER,sizeof payload,payload);
    VertexAttribIPointer(1,4,GL_UNSIGNED_INT,16,nullptr);EnableVertexAttribArray(1);
    GetVertexAttribIiv(1,GL_VERTEX_ATTRIB_ARRAY_INTEGER,&v0);require(v0==1,"integer array");
    clear();glDrawArrays(GL_TRIANGLES,0,3);ok("array draw");printf("vbo_u32");pixel(24,48,130,71,71);puts("");
    data[5]=.2f;BindBuffer(GL_UNIFORM_BUFFER,ub);BufferSubData(GL_UNIFORM_BUFFER,0,32,data);
    glDrawArrays(GL_TRIANGLES,0,3);printf("ubo_changed");pixel(24,48,130,122,71);puts("");
    DisableVertexAttribArray(1);UseProgram(0);DeleteProgram(p);DeleteBuffers(1,&vb);DeleteBuffers(1,&ub);
    ok("uniform tests");
}
static void texelTest(){
    U a[]={90,0xf1000099u,10,11};U b=buffer(GL_TEXTURE_BUFFER,16,a);
    U t;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_BUFFER,t);TexBuffer(GL_TEXTURE_BUFFER,GL_R32UI,b);
    const char* ps=R"(#version 150
        uniform usamplerBuffer samplesU;
        out vec4 resultColor;
        void main(){ resultColor=vec4(float(texelFetch(samplesU,1).x & 255u)/255.0,0.2,0.4,1.0); })";
    U p=program(basicV,ps);Uniform1i(GetUniformLocation(p,"samplesU"),0);
    clear();glDrawArrays(GL_TRIANGLES,0,3);ok("texelFetch");
    printf("buffer_fetch");pixel(24,48,153,51,102);puts("");
    UseProgram(0);DeleteProgram(p);glDeleteTextures(1,&t);DeleteBuffers(1,&b);
}
