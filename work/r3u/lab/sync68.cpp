#define main share67_prior_main
#include "share67.cpp"
#undef main
int main(){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w,z;
 require(wglMakeCurrent(w.dc,w.rc),"bootstrap");
 auto create=(Make)wglGetProcAddress("gl32LabCreateTranslatedV2");
 int attr[]={0x2091,3,0x2092,2,0x9126,2,0};
 require(create!=nullptr,"internal context");
 auto a=create(w.dc,nullptr,attr);require(a&&wglMakeCurrent(w.dc,a),"producer");
 auto b=create(z.dc,a,attr);require(b!=nullptr,"sharing");
 auto fence=FN(FENCESYNC,FenceSync);auto known=FN(ISSYNC,IsSync);auto server=FN(WAITSYNC,WaitSync);
 auto query=FN(GETSYNCIV,GetSynciv);auto client=FN(CLIENTWAITSYNC,ClientWaitSync);auto del=FN(DELETESYNC,DeleteSync);
 require(fence&&known&&server&&query&&client&&del,"sync entrypoints");
 require(!fence(GL_NONE,0)&&glGetError()==GL_INVALID_ENUM,"condition");
 require(!fence(GL_SYNC_GPU_COMMANDS_COMPLETE,1)&&glGetError()==GL_INVALID_VALUE,"creation flags");
 del(nullptr);require(!known(nullptr)&&!glGetError(),"null delete");
 GLuint t=0;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);
 unsigned char pixel[4]={11,58,203,255};
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
 int immediate=0,late=0;
 for(int j=0;j<24;j++){
    pixel[0]=21+j;
    glTexSubImage2D(GL_TEXTURE_2D,0,0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
    auto h=fence(GL_SYNC_GPU_COMMANDS_COMPLETE,0);require(h&&known(h)&&!glGetError(),"sync handle");
    auto first=client(h,0,0);require(first==GL_ALREADY_SIGNALED||first==GL_TIMEOUT_EXPIRED,"zero deadline");
    immediate+=first==GL_ALREADY_SIGNALED;late+=first==GL_TIMEOUT_EXPIRED;
    require(client(h,4,1)==GL_WAIT_FAILED&&glGetError()==GL_INVALID_VALUE,"bad flags");
    server(h,1,GL_TIMEOUT_IGNORED);require(glGetError()==GL_INVALID_VALUE,"server flags");
    server(h,0,0);require(glGetError()==GL_INVALID_VALUE,"server deadline");
    GLint state=9;GLsizei len=-1;
    query(h,GL_SYNC_STATUS,0,&len,&state);require(!len&&state==9&&!glGetError(),"zero capacity");
    query(h,GL_SYNC_STATUS,-1,&len,&state);require(glGetError()==GL_INVALID_VALUE,"negative capacity");
    query(h,GL_NONE,1,&len,&state);require(glGetError()==GL_INVALID_ENUM,"bad field");
    glFlush();require(wglMakeCurrent(z.dc,b)&&known(h),"peer fence");
    server(h,0,GL_TIMEOUT_IGNORED);require(!glGetError(),"server wait");
    auto wait=client(h,GL_SYNC_FLUSH_COMMANDS_BIT,2000000000ull);
    require(wait==GL_ALREADY_SIGNALED||wait==GL_CONDITION_SATISFIED,"bounded wait");
    auto field=[&](GLenum n,GLint expected){
        state=-2;len=-1;query(h,n,1,&len,&state);require(!glGetError()&&len==1&&state==expected,"sync query");
    };
    field(GL_SYNC_FLAGS,0);field(GL_SYNC_CONDITION,GL_SYNC_GPU_COMMANDS_COMPLETE);
    field(GL_OBJECT_TYPE,GL_SYNC_FENCE);field(GL_SYNC_STATUS,GL_SIGNALED);
    glBindTexture(GL_TEXTURE_2D,t);verify(t,pixel[0]);del(h);
    require(!known(h)&&!glGetError(),"peer deleted");
    require(wglMakeCurrent(w.dc,a)&&!known(h),"delete propagated");
    require(client(h,0,0)==GL_WAIT_FAILED&&glGetError()==GL_INVALID_VALUE,"deleted wait");
    del(h);require(glGetError()==GL_INVALID_VALUE,"double delete");
 }
 glDeleteTextures(1,&t);require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(b)&&wglDeleteContext(a),"cleanup");
 printf("PASS shared sync rounds=24 immediate=%d timeout=%d\n",immediate,late);
}
