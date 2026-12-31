static void sliceTest(){
 U tex=0;glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_3D,tex);
 glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 std::vector<GLubyte> init(16*16*3*4,0);
 FN(TEXIMAGE3D,TexImage3D)(GL_TEXTURE_3D,0,GL_RGBA8,16,16,3,0,GL_RGBA,GL_UNSIGNED_BYTE,init.data());
 ok("3D source");U f=fbo63();FN(FRAMEBUFFERTEXTURE3D,FramebufferTexture3D)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_3D,tex,0,1);
 check63();I name=0;FN(GETFRAMEBUFFERATTACHMENTPARAMETERIV,GetFramebufferAttachmentParameteriv)(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,&name);
 require(U(name)==tex,"original 3D name");glClearColor(.25,.75,.5,1);glClear(GL_COLOR_BUFFER_BIT);pixel(4,6,64,191,128);
 unbind63();ok("3D writeback");
 glGetTexImage(GL_TEXTURE_3D,0,GL_RGBA,GL_UNSIGNED_BYTE,init.data());ok("3D result");
 for(int k=0;k<3;k++)for(int j=0;j<256;j++){
 auto v=init.data()+(k*256+j)*4;
 if(!j)printf("layer=%d color=%u,%u,%u,%u\n",k,v[0],v[1],v[2],v[3]);
 if(k==1)require(abs(v[0]-64)<=1&&abs(v[1]-191)<=1&&abs(v[2]-128)<=1&&v[3]==255,"middle layer");
 else require(!(v[0]|v[1]|v[2]|v[3]),"other layer untouched");
 }
 FN(DELETEFRAMEBUFFERS,DeleteFramebuffers)(1,&f);glDeleteTextures(1,&tex);
}
static void primitiveTest(){
 FN(DISABLEVERTEXATTRIBARRAY,DisableVertexAttribArray)(0);
 FN(BINDBUFFER,BindBuffer)(GL_ARRAY_BUFFER,0);
 F pos[]={-1,-1,3,-1,-1,3},colors[]={1,0,0,0,1,0,0,0,1};
 glVertexPointer(2,GL_FLOAT,0,pos);glColorPointer(3,GL_FLOAT,0,colors);
 glEnableClientState(GL_VERTEX_ARRAY);glEnableClientState(GL_COLOR_ARRAY);glShadeModel(GL_FLAT);
 FN(PROVOKINGVERTEX,ProvokingVertex)(GL_LAST_VERTEX_CONVENTION);zero4();draw5();pixel(41,32,0,0,255);
 FN(PROVOKINGVERTEX,ProvokingVertex)(GL_FIRST_VERTEX_CONVENTION);zero4();draw5();pixel(41,32,255,0,0);
 GLushort values[]={0,1,2,99,1,2,0};
 U b=0;FN(GENBUFFERS,GenBuffers)(1,&b);FN(BINDBUFFER,BindBuffer)(GL_ELEMENT_ARRAY_BUFFER,b);
 FN(BUFFERDATA,BufferData)(GL_ELEMENT_ARRAY_BUFFER,sizeof values,values,GL_STATIC_DRAW);
 FN(PRIMITIVERESTARTINDEX,PrimitiveRestartIndex)(99);glEnable(GL_PRIMITIVE_RESTART);
 zero4();glDrawElements(GL_TRIANGLES,7,GL_UNSIGNED_SHORT,nullptr);ok("restart");pixel(41,32,0,255,0);
 glDisable(GL_PRIMITIVE_RESTART);FN(DELETEBUFFERS,DeleteBuffers)(1,&b);
 glDisableClientState(GL_VERTEX_ARRAY);glDisableClientState(GL_COLOR_ARRAY);
}
static void logTest(){
 auto id=FN(CREATESHADER,CreateShader)(GL_FRAGMENT_SHADER);
 const char* s="#version 150\nout vec4 result;\nvoid main(){result=bad_symbol;}";
 FN(SHADERSOURCE,ShaderSource)(id,1,&s,nullptr);FN(COMPILESHADER,CompileShader)(id);
 I status=1;FN(GETSHADERIV,GetShaderiv)(id,GL_COMPILE_STATUS,&status);require(!status,"bad shader rejected");
 I n=0;FN(GETSHADERIV,GetShaderiv)(id,GL_INFO_LOG_LENGTH,&n);require(n>1&&n<4096,"log length");char buf[4096]={};
 FN(GETSHADERINFOLOG,GetShaderInfoLog)(id,4096,nullptr,buf);puts(buf);
 require(strstr(buf,"Original 3: void main")&&strstr(buf,"Generated 3: void main")&&strstr(buf,"bad_symbol"),"mapped shader log");
 FN(DELETESHADER,DeleteShader)(id);
}
