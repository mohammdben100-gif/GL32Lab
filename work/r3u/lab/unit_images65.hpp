#include "readTyped65.hpp"
static void image65(const string& m){
 U t=0;glGenTextures(1,&t);
 if(m=="glFramebufferTexture3D"){
    glDeleteTextures(1,&t);sliceTest();
    FN(FRAMEBUFFERTEXTURE3D,FramebufferTexture3D)(0,GL_COLOR_ATTACHMENT0,GL_TEXTURE_3D,0,0,0);
    expect65(GL_INVALID_ENUM);return;
 }
 if(m.find("TexParameter")!=string::npos){
   glBindTexture(GL_TEXTURE_2D,t);
   if(m.find("Iuiv")!=string::npos){
     U v[]={0xffffffffu,3u,0x80000000u,42u},q[4]={};auto set=FN(TEXPARAMETERIUIV,TexParameterIuiv);auto get=FN(GETTEXPARAMETERIUIV,GetTexParameterIuiv);
     if(m=="glGetTexParameterIuiv"){get(GL_TEXTURE_2D,GL_TEXTURE_BORDER_COLOR,q);require(!q[0]&&!q[1]&&!q[2]&&!q[3],"default border");}
     else{set(0,GL_TEXTURE_BORDER_COLOR,v);expect65(GL_INVALID_ENUM);}
     set(GL_TEXTURE_2D,GL_TEXTURE_BORDER_COLOR,v);get(GL_TEXTURE_2D,GL_TEXTURE_BORDER_COLOR,q);require(!memcmp(v,q,16),"unsigned border");
   }else{
     I v[]={-255,0,56,255},q[4]={};auto set=FN(TEXPARAMETERIIV,TexParameterIiv);auto get=FN(GETTEXPARAMETERIIV,GetTexParameterIiv);
     if(m=="glGetTexParameterIiv"){get(0,GL_TEXTURE_BORDER_COLOR,q);expect65(GL_INVALID_ENUM);}
     else{set(0,GL_TEXTURE_BORDER_COLOR,v);expect65(GL_INVALID_ENUM);}
     set(GL_TEXTURE_2D,GL_TEXTURE_BORDER_COLOR,v);get(GL_TEXTURE_2D,GL_TEXTURE_BORDER_COLOR,q);require(!memcmp(v,q,16),"signed border");
   }
 }else if(m=="glTexBuffer"){
   glBindTexture(GL_TEXTURE_BUFFER,t);U b;FN(GENBUFFERS,GenBuffers)(1,&b);FN(BINDBUFFER,BindBuffer)(GL_TEXTURE_BUFFER,b);
   U v[]={8,12,17};FN(BUFFERDATA,BufferData)(GL_TEXTURE_BUFFER,12,v,GL_STATIC_DRAW);
   auto set=FN(TEXBUFFER,TexBuffer);set(GL_TEXTURE_BUFFER,GL_RGBA8,b);I n=-1;
   glGetTexLevelParameteriv(GL_TEXTURE_BUFFER,0,GL_TEXTURE_WIDTH,&n);require(n==3,"texel count");
   glGetTexLevelParameteriv(GL_TEXTURE_BUFFER,0,GL_TEXTURE_BUFFER_DATA_STORE_BINDING,&n);require(U(n)==b,"store");
   set(GL_TEXTURE_BUFFER,GL_RGBA8,0);glGetTexLevelParameteriv(GL_TEXTURE_BUFFER,0,GL_TEXTURE_WIDTH,&n);require(n==0,"detach");
   FN(DELETEBUFFERS,DeleteBuffers)(1,&b);
 }else if(m=="glSampleMaski"){
   auto set=FN(SAMPLEMASKI,SampleMaski);I value=0;set(0,0xa5a5f00fu);set(1,123);expect65(GL_INVALID_VALUE);
   FN(GETINTEGERI_V,GetIntegeri_v)(GL_SAMPLE_MASK_VALUE,0,&value);require(U(value)==0xa5a5f00fu,"mask unchanged");
 }else if(m=="glRenderbufferStorageMultisample"){
   U r=0;FN(GENRENDERBUFFERS,GenRenderbuffers)(1,&r);FN(BINDRENDERBUFFER,BindRenderbuffer)(GL_RENDERBUFFER,r);
   auto put=FN(RENDERBUFFERSTORAGEMULTISAMPLE,RenderbufferStorageMultisample);
   put(GL_RENDERBUFFER,4,GL_RGBA8,23,25);
   auto q=FN(GETRENDERBUFFERPARAMETERIV,GetRenderbufferParameteriv);I n=0;
   q(GL_RENDERBUFFER,GL_RENDERBUFFER_SAMPLES,&n);require(n==4,"samples");
   q(GL_RENDERBUFFER,GL_RENDERBUFFER_WIDTH,&n);require(n==23,"width");
   put(0,4,GL_RGBA8,23,25);expect65(GL_INVALID_ENUM);
   FN(DELETERENDERBUFFERS,DeleteRenderbuffers)(1,&r);
 }else{
   bool array=m=="glTexImage3DMultisample"||m=="glFramebufferTextureLayer";
   E target=array?GL_TEXTURE_2D_MULTISAMPLE_ARRAY:GL_TEXTURE_2D_MULTISAMPLE;
   glBindTexture(target,t);I n=0;
   if(array)FN(TEXIMAGE3DMULTISAMPLE,TexImage3DMultisample)(target,4,GL_RGBA8,96,96,3,1);
   else FN(TEXIMAGE2DMULTISAMPLE,TexImage2DMultisample)(target,4,m=="glClearBufferuiv"?GL_RGBA8UI:GL_RGBA8,96,96,1);
   if(m=="glTexImage3DMultisample"||m=="glTexImage2DMultisample"){
     glGetTexLevelParameteriv(target,0,GL_TEXTURE_SAMPLES,&n);require(n==4,"samples");
     glGetTexLevelParameteriv(target,0,array?GL_TEXTURE_DEPTH:GL_TEXTURE_HEIGHT,&n);require(n==(array?3:96),"image shape");
     if(array)FN(TEXIMAGE3DMULTISAMPLE,TexImage3DMultisample)(GL_TEXTURE_2D,2,GL_RGBA8,96,96,3,1);
     else FN(TEXIMAGE2DMULTISAMPLE,TexImage2DMultisample)(GL_TEXTURE_2D,2,GL_RGBA8,96,96,1);
     expect65(GL_INVALID_ENUM);
   }else{
     U f=fbo63();
     if(array)FN(FRAMEBUFFERTEXTURELAYER,FramebufferTextureLayer)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,t,0,2);
     else FN(FRAMEBUFFERTEXTURE,FramebufferTexture)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,t,0);
     check63();
     if(m=="glFramebufferTextureLayer"||m=="glFramebufferTexture"){
       FN(GETFRAMEBUFFERATTACHMENTPARAMETERIV,GetFramebufferAttachmentParameteriv)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,array?GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LAYER:GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,&n);
       require(U(n)==(array?2:t),"logical attachment");
     }else if(m=="glGetMultisamplefv"){
       auto get=FN(GETMULTISAMPLEFV,GetMultisamplefv);F xy[4][2]{};
       for(U i=0;i<4;i++){get(GL_SAMPLE_POSITION,i,xy[i]);for(F a:xy[i])require(a>=0&&a<1,"sample bounds");for(U j=0;j<i;j++)require(memcmp(xy[i],xy[j],sizeof xy[i]),"different samples");}
       get(GL_SAMPLE_POSITION,4,xy[0]);expect65(GL_INVALID_VALUE);
     }else{
       if(m=="glClearBufferuiv"){U value[]={64,128,191,255};FN(CLEARBUFFERUIV,ClearBufferuiv)(GL_COLOR,0,value);}
       else{require(m=="glBlitFramebuffer","known image case");glClearColor(.25,.5,.75,1);glClear(GL_COLOR_BUFFER_BIT);}
       FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_DRAW_FRAMEBUFFER,0);auto blit=FN(BLITFRAMEBUFFER,BlitFramebuffer);
       if(m=="glBlitFramebuffer"){blit(0,0,96,96,0,0,96,96,GL_COLOR_BUFFER_BIT,0);expect65(GL_INVALID_ENUM);}
       blit(0,0,96,96,0,0,96,96,GL_COLOR_BUFFER_BIT,GL_NEAREST);
       if(m=="glClearBufferuiv")inspectUnsigned65(13,22,64,128,191);
       else{unbind63();pixel(13,22,64,128,191);}
     }
     unbind63();FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&f);
   }
 }
 glDeleteTextures(1,&t);
}
