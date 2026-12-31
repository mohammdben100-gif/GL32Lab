#define GL32_APP_TEST
#include "lab/probe5.cpp"
#undef main
#include <cmath>
#include <limits>
using Create98=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
int main(int argc,char**argv){
 SetErrorMode(3);setbuf(stdout,nullptr);Window w;
 require(argc==2&&wglMakeCurrent(w.dc,w.rc),"bootstrap");
 require(strstr((const char*)glGetString(GL_VENDOR),"Intel")!=nullptr,"hardware");
 auto create=(Create98)wglGetProcAddress("gl32LabCreateEngineContext");
 string mode=argv[1];
 int a[]={0x2091,3,0x2092,2,0x9126,mode=="bgra"?2:1,0};
 require(create&&wglMakeCurrent(nullptr,nullptr),"creator");
 auto rc=create(w.dc,nullptr,a);require(rc&&wglMakeCurrent(w.dc,rc),"candidate");
 dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx&&counters5().vendor==0x8086,"Intel D3D");
 U vao=0,b=0,tex=0,fb=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 setup();I pos=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&pos);
 glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,96,96,0,GL_RGBA,GL_FLOAT,nullptr);
 FN(GENFRAMEBUFFERS,GenFramebuffers)(1,&fb);FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,fb);
 FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
 require(FN(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus)(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"float target");
 bool pure=mode=="integer";
 string t=pure?"ivec4":"vec4";
 U p=program("#version 150\nin vec2 pos;in "+t+" attr;flat out vec4 value;void main(){gl_Position=vec4(pos,0.0,1.0);value=vec4(attr);}",
   "#version 150\nflat in vec4 value;out vec4 c;void main(){c=value;}");
 I slot=FN(GETATTRIBLOCATION,GetAttribLocation)(p,"attr");require(slot>0,"active attribute");
 FN(GENBUFFERS,GenBuffers)(1,&b);FN(BINDBUFFER,BindBuffer)(GL_ARRAY_BUFFER,b);
 FN(ENABLEVERTEXATTRIBARRAY,EnableVertexAttribArray)(slot);ok("setup");
 auto pointer=FN(VERTEXATTRIBPOINTER,VertexAttribPointer);
 auto state=[&](E key,I expect){I val=-123;FN(GETVERTEXATTRIBIV,GetVertexAttribiv)(slot,key,&val);
    if(val!=expect)printf("key=%04x got=%d expect=%d\n",key,val,expect);require(val==expect,"attribute metadata");};
 unsigned pixels=0;
 auto run=[&](auto sample,E type,int n,bool norm,bool padded=false){
    using T=decltype(sample);
    const bool bgra=n==GL_BGRA;int count=bgra?4:n;
    T vals[4]={sample,T(0),T(17),std::numeric_limits<T>::max()};
    if(type==GL_HALF_FLOAT){vals[2]=T(0x3400);vals[3]=T(0x3c00);}
    if(type==GL_FLOAT){vals[2]=T(.25);vals[3]=T(1);}
    int step=padded?count+2:count,off=padded?1:0;
    T data[20]={};for(int j=0;j<3;j++)for(int i=0;i<count;i++)data[j*step+off+i]=vals[i];
    FN(BUFFERDATA,BufferData)(GL_ARRAY_BUFFER,sizeof(T)*(step*2+off+count),data,GL_STATIC_DRAW);
    I stride=padded?step*sizeof(T):0;const void* addr=(const void*)(uintptr_t)(off*sizeof(T));
    if(pure)FN(VERTEXATTRIBIPOINTER,VertexAttribIPointer)(slot,n,type,stride,addr);
    else pointer(slot,n,type,norm,stride,addr);
    ok("input pointer");state(GL_VERTEX_ATTRIB_ARRAY_TYPE,type);state(GL_VERTEX_ATTRIB_ARRAY_SIZE,n);
    state(GL_VERTEX_ATTRIB_ARRAY_STRIDE,stride);state(GL_VERTEX_ATTRIB_ARRAY_NORMALIZED,norm);
    state(GL_VERTEX_ATTRIB_ARRAY_INTEGER,pure);state(GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING,b);
    void* q=nullptr;FN(GETVERTEXATTRIBPOINTERV,GetVertexAttribPointerv)(slot,GL_VERTEX_ATTRIB_ARRAY_POINTER,&q);require(q==addr,"offset");
    for(int pass=0;pass<2;pass++){
        zero4();draw5();
        if(padded){
            I bytes=0;FN(GETBUFFERPARAMETERIV,GetBufferParameteriv)(GL_ARRAY_BUFFER,GL_BUFFER_SIZE,&bytes);
            require(bytes==I(sizeof(T)*(step*2+off+count)),"logical size");
            T readback[24]={};FN(GETBUFFERSUBDATA,GetBufferSubData)(GL_ARRAY_BUFFER,0,bytes,readback);
            require(!memcmp(readback,data,bytes),"logical bytes");ok("buffer readback");
            if(!pass)FN(BUFFERSUBDATA,BufferSubData)(GL_ARRAY_BUFFER,0,bytes,data);
        }
        float out[4]={};glReadPixels(20,40,1,1,GL_RGBA,GL_FLOAT,out);ok("read float");
        for(int i=0;i<4;i++){
            int j=bgra&&i<3?2-i:i;
            double ref=j<count?double(vals[j]):double(j==3);
            if(type==GL_HALF_FLOAT&&j<count){const double decoded[]={-.5,0.,.25,1.};ref=decoded[j];}
            else if(norm&&type!=GL_FLOAT&&j<count){
                double max=double(std::numeric_limits<T>::max());
                ref=std::numeric_limits<T>::is_signed?(2.*ref+1.)/(2.*max+1.):ref/max;
            }
            if(!(std::abs(out[i]-ref)<=1e-6*(1.+std::abs(ref)))){
                printf("type=%x n=%d norm=%d index=%d got=%.10g expected=%.10g\n",type,n,norm,i,out[i],ref);
                require(false,"input result");}
        }
        ++pixels;
    }
 };
 if(mode=="bgra"){
    pointer(slot,GL_BGRA,GL_UNSIGNED_BYTE,0,0,nullptr);require(glGetError()==GL_INVALID_VALUE,"BGRA requires normalization");
    pointer(slot,GL_BGRA,GL_BYTE,1,0,nullptr);require(glGetError()==GL_INVALID_VALUE,"BGRA requires unsigned byte");
    run((unsigned char)201,GL_UNSIGNED_BYTE,GL_BGRA,true);
 }else for(int n:{4,3,1,2}){
    if(mode=="unsigned"||mode=="signed"){
        for(bool norm:{true,false}){
            if(mode=="unsigned"){run((unsigned char)233,GL_UNSIGNED_BYTE,n,norm);run((unsigned short)61222,GL_UNSIGNED_SHORT,n,norm,true);run(3333333333u,GL_UNSIGNED_INT,n,norm);}
            else{run((signed char)-126,GL_BYTE,n,norm);run((short)-32768,GL_SHORT,n,norm,true);run(-1256789012,GL_INT,n,norm);}
        }
    }else if(mode=="integer"){run((signed char)-123,GL_BYTE,n,false);run((short)-32000,GL_SHORT,n,false,true);}
    else if(mode=="fp"){run(-.5f,GL_FLOAT,n,true);run((unsigned short)0xb800,GL_HALF_FLOAT,n,false);}
    else require(false,"mode");
 }
 FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,0);FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&fb);glDeleteTextures(1,&tex);
 drop(p);FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);U names[]={b,U(pos)};FN(DELETEBUFFERS,DeleteBuffers)(2,names);
 ok("release");require(wglMakeCurrent(w.dc,w.rc)&&wglDeleteContext(rc),"cleanup");
 printf("PASS input98 %s pixels=%u\n",argv[1],pixels);
}
