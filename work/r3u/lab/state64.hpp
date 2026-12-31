#pragma once

struct Grid64 {
 int w=0,h=0,n=0,d=1;
 GLenum format=0;
 GLboolean fixed=1;
 int x()const{return n==8?4:n>=2?2:1;}
 int y()const{return n>=4?2:1;}
};
struct Image64:Grid64{
 GLuint buffer=0,stamp=0,atlas=0;bool dirty=true;
 GLint texels=0; GLenum storageFormat=0;
 GLenum target=0;
 std::vector<GLuint> layers;
};
struct Attach64 {GLuint name=0;bool rb=false;int layer=0;GLuint copy=0;int level=0;};
namespace bridge{struct Packed65;}
struct Extra64{
 struct StencilArgs {GLint ref=0; GLuint read=~0u,write=~0u;} stencilArgs[2];
 std::unordered_map<GLuint,std::shared_ptr<bridge::Packed65>> packed;
 std::shared_ptr<bridge::Packed65> idleD24S8;
 struct FreePlane65 {GLuint id;GLint w,h;};
 std::vector<FreePlane65> freeStencil;
 std::unordered_map<GLuint,GLuint> packedFrames;
 std::vector<GLfloat> vertexIDs;
 struct Variant{std::string vertex,source;GLuint id=0;};
 std::unordered_map<GLuint,Variant> secondary;
 struct Slot {GLint location,info;int type;GLenum integerFormat=0;};
 std::unordered_map<GLuint,std::vector<Slot>> slots;
 GLuint values[16][4]{},restartIndex=0;
 bool integerValues[16]{},restart=false;
 GLenum provoking=GL_LAST_VERTEX_CONVENTION;
 std::array<GLboolean,4> colors[16];bool blend[16]{},independent=false;
 std::unordered_map<GLuint,std::array<GLuint,4>> borders;
 Extra64(){for(auto& row:colors)row.fill(1);}
 struct Range{GLuint id=0;GLintptr offset=0;GLsizeiptr size=0;bool base=false;};
 Range indexed[2][36];GLuint generic[3]{};
 unsigned generation=1;GLuint capturing=0;GLenum mode=0;uint64_t written=0;bool discard=false;
 std::unordered_map<GLuint,glsl::Meta64> programs,pending;
 GLuint read=0,draw=0,resolve=0,pass=0;
 int unit=0,limit=0;
 GLint viewport[4]{},scissor[4]{};
 bool initialized=false,maskEnabled=false;
 GLuint mask=~0u,ms[4][64]{};
 Grid64 grid;
 std::unordered_map<GLuint,Grid64> rb;
 std::unordered_map<GLuint,GLuint> stencil;
 bool incompleteSamples=false;
 std::unordered_map<GLuint,Image64> tex;
 std::unordered_map<GLuint,std::unordered_map<GLenum,Attach64>> fb;
};
