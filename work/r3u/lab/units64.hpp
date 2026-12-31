static void units64(){
 I limit=0;glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS,&limit);printf("max_fragment=%d\n",limit);require(limit>=16,"16 available");
 U t[16]{};glGenTextures(16,t);
 string src="#version 150 core\n";string body="out vec4 result;void main(){vec4 c=vec4(0.0);";
 auto active=FN(ACTIVETEXTURE,ActiveTexture);
 for(int i=0;i<16;i++){
   active(GL_TEXTURE0+i);glBindTexture(GL_TEXTURE_2D,t[i]);
   GLubyte px[4]={0,0,0,255};glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,px);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
   string name="image"+std::to_string(i);
   src+="uniform sampler2D "+name+";\n";body+="c+=texture("+name+",vec2(0.5));\n";
 }
 ok("setup units");auto p=program(v4,src+body+"result=vec4(c.rgb,1.0);}");
 for(int i=0;i<16;i++)FN(UNIFORM1I,Uniform1i)(location5(p,("image"+std::to_string(i)).c_str()),i);
 for(int i=0;i<16;i++){
   active(GL_TEXTURE0+i);GLubyte px[]={GLubyte(i+1),5,9,255};
   glTexSubImage2D(GL_TEXTURE_2D,0,0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);
   ok("upload unit");zero4();draw5();printf("unit=%d ",i);pixel(30,41,(i+1)*(i+2)/2,5*(i+1),9*(i+1));
 }
 drop(p);glDeleteTextures(16,t);active(GL_TEXTURE0);
}
