static void atlasTest(){
 U t=0;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D_MULTISAMPLE_ARRAY,t);
 FN(TEXIMAGE3DMULTISAMPLE,TexImage3DMultisample)(GL_TEXTURE_2D_MULTISAMPLE_ARRAY,4,GL_RGBA8,96,96,2,1);
 U f=fbo63();auto target=FN(FRAMEBUFFERTEXTURELAYER,FramebufferTextureLayer);
 target(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,t,0,0);check63();
 auto fill=program(v4,"#version 150\nout vec4 c;void main(){c=vec4(0.,1.,0.,1.);}");
 for(I y=0;y<2;y++){
 target(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,t,0,y);check63();
 glClearColor(1-y,0,y,1);glClear(GL_COLOR_BUFFER_BIT);glEnable(GL_SAMPLE_MASK);FN(SAMPLEMASKI,SampleMaski)(0,y?10:5);
 draw5();glDisable(GL_SAMPLE_MASK);
 }
 drop(fill);unbind63();
 auto read=program(v4,"#version 150\nuniform sampler2DMSArray img;uniform int slice;uniform int pick;out vec4 c;void main(){ivec3 dim=textureSize(img);c=texelFetch(img,ivec3(dim.xy/2,slice),pick);}");
 FN(UNIFORM1I,Uniform1i)(location5(read,"img"),0);
 auto ix=location5(read,"slice"),sample=location5(read,"pick");
 for(I y=0;y<2;y++)for(I j=0;j<4;j++){
 FN(UNIFORM1I,Uniform1i)(ix,y);FN(UNIFORM1I,Uniform1i)(sample,j);zero4();draw5();
 bool green=(j%2)==y;pixel(8,31,!green&&!y?255:0,green?255:0,!green&&y?255:0);
 }
 FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_FRAMEBUFFER,f);glClearColor(1,1,1,1);glClear(GL_COLOR_BUFFER_BIT);ok("white clear");
 FN(BINDFRAMEBUFFER,BindFramebuffer)(GL_DRAW_FRAMEBUFFER,0);
 FN(BLITFRAMEBUFFER,BlitFramebuffer)(0,0,96,96,0,0,96,96,GL_COLOR_BUFFER_BIT,GL_NEAREST);
 unbind63();pixel(12,12,255,255,255);pixel(48,48,255,255,255);pixel(88,88,255,255,255);zero4();
 draw5();pixel(8,31,255,255,255);drop(read);glDeleteTextures(1,&t);FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&f);
}
