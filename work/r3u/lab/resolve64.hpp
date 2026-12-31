// Resolve using GPU texture copies and exact texel centre taps.
static U makePass(){
 const char* src[]={"#version 120\nvoid main(){gl_Position=gl_Vertex;gl_TexCoord[0]=gl_MultiTexCoord0;}",
 "#version 120\nuniform sampler2D source;uniform vec2 delta,offset65;void main(){vec2 p=gl_TexCoord[0].xy+offset65;gl_FragColor=(texture2D(source,p-delta)+texture2D(source,p+delta))*0.5;}"};
 U prog=ICD64(CREATEPROGRAM,CreateProgram)();
 for(int i=0;i<2;i++){
 U sh=current->createShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);current->shaderSource(sh,1,&src[i],nullptr);current->compileFn(sh);
 ICD64(ATTACHSHADER,AttachShader)(prog,sh);current->deleteShader(sh);}
 current->linkFn(prog);I status=0;current->programFn(prog,GL_LINK_STATUS,&status);
 if(!status){char buf[1024]{};ICD64(GETPROGRAMINFOLOG,GetProgramInfoLog)(prog,1024,nullptr,buf);OutputDebugStringA(buf);current->deleteProgram(prog);return 0;}return prog;
}
static E colorFormat65(U f,E point){
 auto it=ex().fb.find(f);if(it==ex().fb.end())return 0;
 auto att=it->second.find(point);return att==it->second.end()?0:image(att->second).format;
}
static bool integer8(E f){return f==GL_RGBA8UI||f==GL_RGBA8I;}
static void APIENTRY BlitFramebuffer(I a,I b,I c,I d,I x,I y,I r,I h,U bits,E filter){
 if(filter!=GL_NEAREST&&filter!=GL_LINEAR)return error(GL_INVALID_ENUM);
 if(bits&~(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT))return error(GL_INVALID_VALUE);
 if(!bits||a==c||b==d||r==x||y==h)return;
 auto& s=ex();Grid64 g=grid(s.read),dst=s.grid;
 E from=0;{Select tmp(GL_READ_FRAMEBUFFER);from=colorFormat65(s.read,get(GL_READ_BUFFER));}
 E to=colorFormat65(s.draw,get(GL_DRAW_BUFFER0));
 bool integral=integer8(from)||integer8(to);
 if(integral&&(from!=to||filter!=GL_NEAREST))return error();
 if(bits!=GL_COLOR_BUFFER_BIT||dst.n||(g.n&&(std::abs((long long)c-a)!=std::abs((long long)r-x)||std::abs((long long)d-b)!=std::abs((long long)h-y))))return error();
 if(CheckFramebufferStatus(GL_READ_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE||CheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)return error(GL_INVALID_FRAMEBUFFER_OPERATION);
 if(!s.pass)s.pass=makePass();if(!s.pass)return error();
 if(!s.resolve)REAL(glGenTextures)(1,&s.resolve);
 if(std::abs((long long)c-a)>s.limit/g.x()||std::abs((long long)d-b)>s.limit/g.y()||std::abs((long long)r-x)>s.limit||std::abs((long long)h-y)>s.limit)return error();
 I w=std::abs(c-a)*g.x(),height=std::abs(d-b)*g.y();
 I p=get(GL_CURRENT_PROGRAM),unit=get(GL_ACTIVE_TEXTURE);
 auto active=ICD64(ACTIVETEXTURE,ActiveTexture);auto use=ICD64(USEPROGRAM,UseProgram);
 active(GL_TEXTURE0);I old=get(GL_TEXTURE_BINDING_2D);
 REAL(glBindTexture)(GL_TEXTURE_2D,s.resolve);params();
 if(!integral&&(g.n>1||filter==GL_LINEAR))for(E n:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})REAL(glTexParameteri)(GL_TEXTURE_2D,n,GL_LINEAR);
 {Select tmp(GL_READ_FRAMEBUFFER);REAL(glCopyTexImage2D)(GL_TEXTURE_2D,0,GL_RGBA8,std::min(a,c)*g.x(),std::min(b,d)*g.y(),w,height,0);}
 REAL(glPushAttrib)(GL_ENABLE_BIT|GL_POLYGON_BIT|GL_COLOR_BUFFER_BIT|GL_VIEWPORT_BIT|GL_CURRENT_BIT);
 for(E cap:{GL_CULL_FACE,GL_DEPTH_TEST,GL_BLEND,GL_ALPHA_TEST,GL_STENCIL_TEST,GL_POLYGON_STIPPLE,GL_COLOR_LOGIC_OP,GL_DITHER})REAL(glDisable)(cap);
 REAL(glPolygonMode)(GL_FRONT_AND_BACK,GL_FILL);REAL(glColorMask)(1,1,1,1);REAL(glViewport)(std::min(x,r),std::min(y,h),std::abs(x-r),std::abs(y-h));
 use(s.pass);ICD64(UNIFORM2F,Uniform2f)(ICD64(GETUNIFORMLOCATION,GetUniformLocation)(s.pass,"delta"),!integral&&g.x()==4?1.f/w:0.f,0.f);
 ICD64(UNIFORM2F,Uniform2f)(ICD64(GETUNIFORMLOCATION,GetUniformLocation)(s.pass,"offset65"),integral?(1-g.x())*.5f/w:0.f,integral?(1-g.y())*.5f/height:0.f);
 F u=(a>c)!=(x>r),v=(b>d)!=(y>h);
 REAL(glBegin)(GL_QUADS);
 REAL(glTexCoord2f)(u,v);REAL(glVertex2f)(-1,-1);REAL(glTexCoord2f)(1-u,v);REAL(glVertex2f)(1,-1);
 REAL(glTexCoord2f)(1-u,1-v);REAL(glVertex2f)(1,1);REAL(glTexCoord2f)(u,1-v);REAL(glVertex2f)(-1,1);REAL(glEnd)();
 use(p);REAL(glPopAttrib)();REAL(glBindTexture)(GL_TEXTURE_2D,old);active(unit);
}
