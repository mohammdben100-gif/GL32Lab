#define GL32_APP_TEST
#include "probe5.cpp"
#undef main
int main(int argc,char**argv){
    SetErrorMode(3);setbuf(stdout,nullptr);Window w;
    require(wglMakeCurrent(w.dc,w.rc),"context");dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"D3D11");setup();
    string mode=argc==2?argv[1]:"large";
    U names[2]{};FN(GENBUFFERS,GenBuffers)(2,names);
    auto bind=FN(BINDBUFFER,BindBuffer);auto data=FN(BUFFERDATA,BufferData);auto sub=FN(BUFFERSUBDATA,BufferSubData);
    auto copy=FN(COPYBUFFERSUBDATA,CopyBufferSubData);auto map=FN(MAPBUFFERRANGE,MapBufferRange);
    auto flush=FN(FLUSHMAPPEDBUFFERRANGE,FlushMappedBufferRange);auto unmap=FN(UNMAPBUFFER,UnmapBuffer);
    auto read=FN(GETBUFFERSUBDATA,GetBufferSubData);
    const E t=GL_UNIFORM_BUFFER;
    auto range=FN(BINDBUFFERRANGE,BindBufferRange);
    int off=mode=="large"?65536:32,bytes=mode=="large"?131077:mode=="odd"?113:128;
    std::vector<unsigned char> init(bytes,0x7b);
    float green[]={0,1,0,1},red[]={1,0,0,1},blue[]={0,0,1,1};
    memcpy(init.data()+off,green,16);memcpy(init.data(),red,16);
    bind(t,names[0]);data(t,bytes,init.data(),GL_DYNAMIC_DRAW);ok("allocate UBO");
    U p=program(v4,"#version 150\nlayout(std140) uniform Palette {vec4 ink;};out vec4 c;void main(){c=ink;}");
    U block=FN(GETUNIFORMBLOCKINDEX,GetUniformBlockIndex)(p,"Palette");require(block!=GL_INVALID_INDEX,"block");
    FN(UNIFORMBLOCKBINDING,UniformBlockBinding)(p,block,35);
    range(t,35,names[0],off,16);ok("bind range");
    auto check=[&](int r,int g,int b){zero4();draw5();pixel(43,28,r,g,b);};
    check(0,255,0);
    if(mode=="copy"){
        bind(GL_COPY_READ_BUFFER,names[0]);bind(GL_COPY_WRITE_BUFFER,names[0]);
        copy(GL_COPY_READ_BUFFER,GL_COPY_WRITE_BUFFER,0,off,16);ok("same distinct ranges");check(255,0,0);
        copy(GL_COPY_READ_BUFFER,GL_COPY_WRITE_BUFFER,off,off+4,16);
        require(glGetError()==GL_INVALID_VALUE,"overlap");
        bind(GL_COPY_READ_BUFFER,names[1]);data(GL_COPY_READ_BUFFER,16,blue,GL_STATIC_DRAW);
        copy(GL_COPY_READ_BUFFER,GL_COPY_WRITE_BUFFER,0,off,16);ok("generic to UBO");check(0,0,255);
        copy(t,GL_COPY_READ_BUFFER,0,0,16);ok("UBO to generic");
        float actual[4]={};read(GL_COPY_READ_BUFFER,0,16,actual);require(!memcmp(actual,red,16),"copied back");
    }else{
        auto memory=(unsigned char*)map(t,off-8,24,GL_MAP_WRITE_BIT|GL_MAP_FLUSH_EXPLICIT_BIT);
        require(memory&&!glGetError(),"write map");void* ptr=nullptr;
        FN(GETBUFFERPOINTERV,GetBufferPointerv)(t,GL_BUFFER_MAP_POINTER,&ptr);require(ptr==memory,"map pointer");
        memcpy(memory+8,blue,16);
        flush(t,9,16);require(glGetError()==GL_INVALID_VALUE,"bad relative flush");
        flush(t,8,16);ok("explicit flush");require(unmap(t),"unmap");check(0,0,255);
        auto again=map(t,off,16,GL_MAP_READ_BIT|GL_MAP_WRITE_BIT);require(again&&!memcmp(again,blue,16),"read map");
        memcpy(again,red,16);require(unmap(t),"unmap changed range");check(255,0,0);
    }
    sub(t,off,16,green);ok("subdata");check(0,255,0);
    range(t,35,names[0],off+1,16);require(glGetError()==GL_INVALID_VALUE,"alignment error");
    range(t,35,names[0],off,16);check(0,255,0);
    unsigned char tail=0;read(t,bytes-1,1,&tail);require(tail==0x7b,"last byte");ok("sentinel");
    drop(p);FN(DELETEBUFFERS,DeleteBuffers)(2,names);ok("cleanup");printf("PASS %s\n",mode.c_str());
}
