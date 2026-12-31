static void geometryTest(){
 U p=FN(CREATEPROGRAM,CreateProgram)();
 U vs=shader(GL_VERTEX_SHADER,"#version 150\nin vec2 pos;out vec2 tint;void main(){tint=vec2(.25,.75);gl_Position=vec4(pos,0.,1.);}");
 U gs=shader(GL_GEOMETRY_SHADER,R"(#version 150 core
layout(triangles) in;
layout(triangle_strip,max_vertices=3) out;
in vec2 tint[];
out vec2 changed;
void main(){
 for(int j=0;j<3;++j){
    gl_Position=gl_in[j].gl_Position;
    gl_Position.x=gl_Position.x*0.25;
    changed=tint[j].yx;
    EmitVertex();
 }
 EndPrimitive();
})");
 U fs=shader(GL_FRAGMENT_SHADER,"#version 150\nin vec2 changed;out vec4 c;void main(){c=vec4(changed,.5,1.);}");
 I kind=0;FN(GETSHADERIV,GetShaderiv)(gs,GL_SHADER_TYPE,&kind);require(kind==GL_GEOMETRY_SHADER,"geometry type");
 for(U x:{vs,gs,fs}){FN(ATTACHSHADER,AttachShader)(p,x);FN(DELETESHADER,DeleteShader)(x);}
 FN(BINDATTRIBLOCATION,BindAttribLocation)(p,0,"pos");FN(LINKPROGRAM,LinkProgram)(p);I status=0;FN(GETPROGRAMIV,GetProgramiv)(p,GL_LINK_STATUS,&status);
 if(!status){char msg[4096]={};FN(GETPROGRAMINFOLOG,GetProgramInfoLog)(p,4096,nullptr,msg);puts(msg);}
 require(status,"geometry link");FN(USEPROGRAM,UseProgram)(p);zero4();draw5();
 pixel(42,42,191,64,128);pixel(10,28,0,0,0);drop(p);
}
static void indexedTest(){
 U t[2]={};glGenTextures(2,t);U f=fbo63();E bufs[]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};
 for(int i=0;i<2;i++){
 glBindTexture(GL_TEXTURE_2D,t[i]);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,96,96,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
 FN(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D)(GL_FRAMEBUFFER,bufs[i],GL_TEXTURE_2D,t[i],0);}
 FN(DRAWBUFFERS,DrawBuffers)(2,bufs);check63();zero4();
 FN(COLORMASKI,ColorMaski)(1,0,1,0,1);FN(ENABLEI,Enablei)(GL_BLEND,1);
 glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
 auto p=program(v4,"#version 150\nout vec4 a;out vec4 b;void main(){a=vec4(1.,0.,1.,1.);b=vec4(1.,1.,1.,0.5);}");
 draw5();glReadBuffer(bufs[0]);pixel(17,29,255,0,255);glReadBuffer(bufs[1]);pixel(17,29,0,128,0);
 FN(DISABLEI,Disablei)(GL_BLEND,1);draw5();glReadBuffer(bufs[1]);pixel(17,29,0,255,0);drop(p);
 glColorMask(1,1,1,1);unbind63();glDeleteTextures(2,t);FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&f);
}
static void arrayTest(){
 U t=0;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D_ARRAY,t);ok("array bind");
 I layers=0;glGetIntegerv(GL_MAX_ARRAY_TEXTURE_LAYERS,&layers);printf("3d layers=%d\n",layers);require(layers>=2,"array limit");
 GLubyte bytes[]={200,80,41,255,70,155,16,255};
 FN(TEXIMAGE3D,TexImage3D)(GL_TEXTURE_2D_ARRAY,0,GL_RGBA8,1,1,2,0,GL_RGBA,GL_UNSIGNED_BYTE,bytes);
 glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_NEAREST);ok("array image");
 U p=program(v4,"#version 150\nuniform sampler2DArray layers;uniform float layer;out vec4 c;void main(){c=texture(layers,vec3(.5,.5,layer));}");
 FN(UNIFORM1I,Uniform1i)(location5(p,"layers"),0);auto loc=location5(p,"layer");
 FN(UNIFORM1F,Uniform1f)(loc,0);zero4();draw5();pixel(10,15,200,80,41);
 FN(UNIFORM1F,Uniform1f)(loc,1);draw5();pixel(36,53,70,155,16);
 FN(TEXSUBIMAGE3D,TexSubImage3D)(GL_TEXTURE_2D_ARRAY,0,0,0,1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,bytes);draw5();pixel(36,53,200,80,41);
 drop(p);glDeleteTextures(1,&t);
}
