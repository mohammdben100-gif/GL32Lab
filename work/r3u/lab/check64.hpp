#include "readTyped65.hpp"
static void verifyAttr(int n,const char* name){
 I a[4]={};U b[4]={};
 FN(GETVERTEXATTRIBIIV,GetVertexAttribIiv)(1,GL_CURRENT_VERTEX_ATTRIB,a);
 FN(GETVERTEXATTRIBIUIV,GetVertexAttribIuiv)(1,GL_CURRENT_VERTEX_ATTRIB,b);
 for(int i=0;i<4;i++)require(a[i]==(i<n?i+2:int(i==3))&&a[i]==I(b[i]),"attribute component");
 ok(name);printf("%s PASS\n",name);
}
static void integer64(){
#include "verify64.inc"
 U vao=0;FN(GENVERTEXARRAYS,GenVertexArrays)(1,&vao);FN(BINDVERTEXARRAY,BindVertexArray)(vao);setup();
 U b;FN(GENBUFFERS,GenBuffers)(1,&b);FN(BINDBUFFER,BindBuffer)(GL_ARRAY_BUFFER,b);GLubyte colors[]={16,32,64,16,32,64,16,32,64};
 FN(BUFFERDATA,BufferData)(GL_ARRAY_BUFFER,sizeof colors,colors,GL_STATIC_DRAW);
 FN(VERTEXATTRIBIPOINTER,VertexAttribIPointer)(1,3,GL_UNSIGNED_BYTE,0,nullptr);
 FN(ENABLEVERTEXATTRIBARRAY,EnableVertexAttribArray)(1);
 I flag=0;FN(GETVERTEXATTRIBIIV,GetVertexAttribIiv)(1,GL_VERTEX_ATTRIB_ARRAY_INTEGER,&flag);require(flag,"integer flag");
 FN(BINDVERTEXARRAY,BindVertexArray)(0);FN(BINDVERTEXARRAY,BindVertexArray)(vao);
 auto p=program("#version 150 core\nlayout(location=0) in vec2 pos;layout(location=1) in uvec3 rgb;out vec3 v;void main(){gl_Position=vec4(pos,0.,1.);v=vec3(rgb)/255.;}",
 "#version 150 core\nin vec3 v;layout(location=0) out vec4 c;void main(){c=vec4(v,1.);}");
 zero4();draw5();pixel(13,30,16,32,64);drop(p);
 FN(DISABLEVERTEXATTRIBARRAY,DisableVertexAttribArray)(1);FN(DELETEBUFFERS,DeleteBuffers)(1,&b);
 p=program(v4,"#version 150\nuniform uint a;uniform uvec2 b;uniform uvec3 c;uniform uvec4 d;out vec4 col;void main(){col=vec4(float(a+b.y),float(c.z),float(d.w),255.)/255.;}");
 I a=location5(p,"a"),q=location5(p,"b"),c=location5(p,"c"),d=location5(p,"d");
 FN(UNIFORM1UI,Uniform1ui)(a,20);FN(UNIFORM2UI,Uniform2ui)(q,2,12);FN(UNIFORM3UI,Uniform3ui)(c,2,6,60);FN(UNIFORM4UI,Uniform4ui)(d,4,6,4,104);
 zero4();draw5();pixel(11,21,32,60,104);
 U v[]={5,10,25,40},out[4]={};
 FN(UNIFORM1UIV,Uniform1uiv)(a,1,v);FN(UNIFORM2UIV,Uniform2uiv)(q,1,v);FN(UNIFORM3UIV,Uniform3uiv)(c,1,v);FN(UNIFORM4UIV,Uniform4uiv)(d,1,v);
 FN(GETUNIFORMUIV,GetUniformuiv)(p,d,out);require(!memcmp(v,out,16),"uint vector");
 draw5();pixel(37,37,15,25,40);drop(p);
 FN(DELETEVERTEXARRAYS,DeleteVertexArrays)(1,&vao);
}
static void state64(){
 auto blend=FN(ISENABLEDI,IsEnabledi);FN(ENABLEI,Enablei)(GL_BLEND,0);require(blend(GL_BLEND,0)&&glIsEnabled(GL_BLEND),"enabled blend");
 FN(DISABLEI,Disablei)(GL_BLEND,0);require(!blend(GL_BLEND,0)&&!glIsEnabled(GL_BLEND),"disabled blend");
 zero4();FN(COLORMASKI,ColorMaski)(0,1,0,1,1);GLboolean bm[4]{};
 FN(GETBOOLEANI_V,GetBooleani_v)(GL_COLOR_WRITEMASK,0,bm);require(bm[0]&&!bm[1]&&bm[2]&&bm[3],"write state");
 glClearColor(1,1,1,1);glClear(GL_COLOR_BUFFER_BIT);pixel(18,25,255,0,255);glColorMask(1,1,1,1);
 U tex=0;glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
 I a[]={-128,0,444,10},b[4]={};U c[]={0xfabc0000u,4,100,0},d[4]={};
 FN(TEXPARAMETERIIV,TexParameterIiv)(GL_TEXTURE_2D,GL_TEXTURE_BORDER_COLOR,a);
 FN(GETTEXPARAMETERIIV,GetTexParameterIiv)(GL_TEXTURE_2D,GL_TEXTURE_BORDER_COLOR,b);require(!memcmp(a,b,16),"border int");
 FN(TEXPARAMETERIUIV,TexParameterIuiv)(GL_TEXTURE_2D,GL_TEXTURE_BORDER_COLOR,c);
 FN(GETTEXPARAMETERIUIV,GetTexParameterIuiv)(GL_TEXTURE_2D,GL_TEXTURE_BORDER_COLOR,d);require(!memcmp(c,d,16),"border uint");glDeleteTextures(1,&tex);
 glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D_MULTISAMPLE,tex);
 FN(TEXIMAGE2DMULTISAMPLE,TexImage2DMultisample)(GL_TEXTURE_2D_MULTISAMPLE,4,GL_RGBA8UI,96,96,1);
 U f=fbo63();FN(FRAMEBUFFERTEXTURE,FramebufferTexture)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,tex,0);check63();
 U values[]={17,44,187,255};FN(CLEARBUFFERUIV,ClearBufferuiv)(GL_COLOR,0,values);
 FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_DRAW_FRAMEBUFFER,0);
 FN(BLITFRAMEBUFFER,BlitFramebuffer)(0,0,96,96,0,0,96,96,GL_COLOR_BUFFER_BIT,GL_NEAREST);
 inspectUnsigned65(18,25,17,44,187);glDeleteTextures(1,&tex);FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&f);
}
