#pragma once
// Use only legacy state known to fit the destination and do not invent 3.x limits.
static void APIENTRY intelInteger64(GLenum name,GLint64* values){
    if(!current)return;GLint v[4]={};int n=1;
    switch(name){
    case GL_MAX_SERVER_WAIT_TIMEOUT:*values=0;return;
    case GL_VIEWPORT:case GL_SCISSOR_BOX:n=4;break;
    case GL_VERTEX_ARRAY_BINDING:case GL_NUM_EXTENSIONS:case GL_MAX_VERTEX_ATTRIBS:
    case GL_ARRAY_BUFFER_BINDING:case GL_ELEMENT_ARRAY_BUFFER_BINDING:case GL_MAX_TEXTURE_SIZE:
    case GL_MAX_TEXTURE_IMAGE_UNITS:case GL_CURRENT_PROGRAM:case GL_ACTIVE_TEXTURE:
    case GL_TEXTURE_BINDING_2D:case GL_MAX_DRAW_BUFFERS:case GL_MAX_3D_TEXTURE_SIZE:
    case GL_MAX_VARYING_FLOATS:case GL_MAX_VERTEX_UNIFORM_COMPONENTS:case GL_MAX_FRAGMENT_UNIFORM_COMPONENTS:
    case GL_PACK_ALIGNMENT:case GL_UNPACK_ALIGNMENT:break;
    default:current->err(GL_INVALID_ENUM);return;
    }
    hook_glGetIntegerv(name,v);for(int i=0;i<n;i++)values[i]=v[i];
}
static void APIENTRY intelBuffer64(GLenum t,GLenum name,GLint64* values){
    auto s=current;if(!s)return;
    auto get=s->nativeRange?s->parameterFn:rangeParam;
    if(!get){s->err(GL_INVALID_OPERATION);return;}
    switch(name){
    case GL_BUFFER_SIZE:case GL_BUFFER_USAGE:case GL_BUFFER_ACCESS:case GL_BUFFER_MAPPED:case GL_BUFFER_MAP_OFFSET:case GL_BUFFER_MAP_LENGTH:case GL_BUFFER_ACCESS_FLAGS:break;
    default:s->err(GL_INVALID_ENUM);return;}
    GLint v=0;get(t,name,&v);*values=v;
}
static void APIENTRY intelClearF(GLenum t,GLint i,const GLfloat* v){
    auto s=current;if(!s)return;
    if(t!=GL_DEPTH&&t!=GL_COLOR){s->err(GL_INVALID_ENUM);return;}
    if(i!=0){s->err(GL_INVALID_VALUE);return;}
    if(t==GL_COLOR){
        GLint max=0;REAL(glGetIntegerv)(GL_MAX_DRAW_BUFFERS,&max);
        for(int j=1;j<max;j++){GLint b=0;REAL(glGetIntegerv)(GL_DRAW_BUFFER0+j,&b);if(b!=GL_NONE){s->err(GL_INVALID_OPERATION);return;}}
        GLfloat old[4]{};REAL(glGetFloatv)(GL_COLOR_CLEAR_VALUE,old);
        REAL(glClearColor)(v[0],v[1],v[2],v[3]);REAL(glClear)(GL_COLOR_BUFFER_BIT);REAL(glClearColor)(old[0],old[1],old[2],old[3]);
    }else{
        GLdouble old;REAL(glGetDoublev)(GL_DEPTH_CLEAR_VALUE,&old);REAL(glClearDepth)(*v);REAL(glClear)(GL_DEPTH_BUFFER_BIT);REAL(glClearDepth)(old);
    }
}
static void APIENTRY intelClearI(GLenum t,GLint i,const GLint* v){
    auto s=current;if(!s)return;
    if(t!=GL_STENCIL){s->err(GL_INVALID_ENUM);return;}if(i){s->err(GL_INVALID_VALUE);return;}
    GLint old=0;REAL(glGetIntegerv)(GL_STENCIL_CLEAR_VALUE,&old);
    REAL(glClearStencil)(*v);REAL(glClear)(GL_STENCIL_BUFFER_BIT);REAL(glClearStencil)(old);
}
static void APIENTRY intelClearFI(GLenum t,GLint i,GLfloat z,GLint v){
    auto s=current;if(!s)return;
    if(t!=GL_DEPTH_STENCIL){s->err(GL_INVALID_ENUM);return;}if(i){s->err(GL_INVALID_VALUE);return;}
    GLint old=0;GLdouble previous=0;REAL(glGetIntegerv)(GL_STENCIL_CLEAR_VALUE,&old);REAL(glGetDoublev)(GL_DEPTH_CLEAR_VALUE,&previous);
    REAL(glClearStencil)(v);REAL(glClearDepth)(z);REAL(glClear)(GL_STENCIL_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    REAL(glClearStencil)(old);REAL(glClearDepth)(previous);
}
static void APIENTRY intelCopy(GLenum read,GLenum write,GLintptr a,GLintptr b,GLsizeiptr n){
    auto s=current;if(!s)return;
    auto get=(PFNGLGETBUFFERPARAMETERIVPROC)s->lookup("glGetBufferParameteriv");
    auto download=(PFNGLGETBUFFERSUBDATAPROC)s->lookup("glGetBufferSubData");
    auto upload=(PFNGLBUFFERSUBDATAPROC)s->lookup("glBufferSubData");
    if(!get||!download||!upload){s->err(GL_INVALID_OPERATION);return;}
    if((read!=GL_ARRAY_BUFFER&&read!=GL_ELEMENT_ARRAY_BUFFER)||(write!=GL_ARRAY_BUFFER&&write!=GL_ELEMENT_ARRAY_BUFFER)){s->err(GL_INVALID_ENUM);return;}
    GLuint src=read==GL_ARRAY_BUFFER?s->array:s->bound->element,dst=write==GL_ARRAY_BUFFER?s->array:s->bound->element;
    if(!src||!dst){s->err(GL_INVALID_OPERATION);return;}
    GLint xs=0,ys=0,m1=0,m2=0;
    get(read,GL_BUFFER_SIZE,&xs);get(write,GL_BUFFER_SIZE,&ys);get(read,GL_BUFFER_MAPPED,&m1);get(write,GL_BUFFER_MAPPED,&m2);
    if(m1||m2){s->err(GL_INVALID_OPERATION);return;}
    if(a<0||b<0||n<0||a>xs||b>ys||n>xs-a||n>ys-b||(src==dst&&a<b+n&&b<a+n)){s->err(GL_INVALID_VALUE);return;}
    if(!n)return;
    constexpr GLsizeiptr block=65536;
    std::vector<GLubyte> scratch(std::min(block,n));
    while(n){auto size=std::min(block,n);download(read,a,size,scratch.data());upload(write,b,size,scratch.data());n-=size;a+=size;b+=size;}
}
