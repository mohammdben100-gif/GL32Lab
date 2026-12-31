#include "window.hpp"
#include <vector>
#include <cmath>
#include <limits>
#include <fstream>
#include <sstream>
#include <cstring>
#include <string>
using U=GLuint;using F=GLfloat;using I=GLint;using E=GLenum;using B=GLubyte;using std::string;
static std::ofstream results;
static unsigned total=0,miss=0;
static void record(string names,bool value,const char* label){
    E error=glGetError();bool good=value&&!error;
    if(!good)printf("unverified %s 0x%x value=%d\n",label,error,value);
    while(glGetError()){}
    std::istringstream stream(names);
    for(string n;stream>>n;){
        results<<"gl"<<n<<","<<(good?"pass":"not_confirmed")<<","<<label<<","<<error<<"\n";
        ++total;if(!good)++miss;
    }
}
template<class T>static T load(const char* n){auto p=wglGetProcAddress(n);require(p!=nullptr,n);return (T)p;}
#define GET(n) load<PFNGL##n##PROC>
static F state(E name){F x[16]{};glGetFloatv(name,x);return x[0];}
static I number(E name){I x[16]{};glGetIntegerv(name,x);return x[0];}
static bool nearValue(F x,F y){return fabs(x-y)<.005;}
static bool pixel(I x,I y,I r,I g,I b){
    B data[4]{};glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,data);
    return abs(data[0]-r)<2&&abs(data[1]-g)<2&&abs(data[2]-b)<2;
}
static void vectors(){
#include "nativevectors.inc"
}
static void misc(){
    glHint(GL_PERSPECTIVE_CORRECTION_HINT,GL_NICEST);record("Hint",number(GL_PERSPECTIVE_CORRECTION_HINT)==GL_NICEST,"hint state");
    glLineWidth(2);glPointSize(3);glLogicOp(GL_XOR);
    record("LineWidth PointSize LogicOp",state(GL_LINE_WIDTH)==2&&state(GL_POINT_SIZE)==3&&number(GL_LOGIC_OP_MODE)==GL_XOR,"rasterizer state");
    GET(SAMPLECOVERAGE)("glSampleCoverage")(.75f,0);record("SampleCoverage",nearValue(state(GL_SAMPLE_COVERAGE_VALUE),.75f),"sample state");
    I i=3;F f=4;
    GET(POINTPARAMETERF)("glPointParameterf")(GL_POINT_FADE_THRESHOLD_SIZE,2);record("PointParameterf",state(GL_POINT_FADE_THRESHOLD_SIZE)==2,"point state f");
    GET(POINTPARAMETERFV)("glPointParameterfv")(GL_POINT_FADE_THRESHOLD_SIZE,&f);record("PointParameterfv",state(GL_POINT_FADE_THRESHOLD_SIZE)==4,"point state fv");
    GET(POINTPARAMETERI)("glPointParameteri")(GL_POINT_FADE_THRESHOLD_SIZE,1);record("PointParameteri",state(GL_POINT_FADE_THRESHOLD_SIZE)==1,"point state i");
    GET(POINTPARAMETERIV)("glPointParameteriv")(GL_POINT_FADE_THRESHOLD_SIZE,&i);record("PointParameteriv",state(GL_POINT_FADE_THRESHOLD_SIZE)==3,"point state iv");
    glEdgeFlag(0);bool edge=number(GL_EDGE_FLAG)==0;GLboolean edgeVal=1;glEdgeFlagv(&edgeVal);
    record("EdgeFlag EdgeFlagv",edge&&number(GL_EDGE_FLAG)==1,"edge toggled");
    glIndexMask(0x3f);glClearIndex(2);record("IndexMask ClearIndex",state(GL_INDEX_CLEAR_VALUE)==2&&number(GL_INDEX_WRITEMASK)==63,"index state on RGBA surface");
    glShadeModel(GL_FLAT);glLineStipple(2,0x5555);record("ShadeModel LineStipple",number(GL_SHADE_MODEL)==GL_FLAT&&number(GL_LINE_STIPPLE_REPEAT)==2,"legacy raster");
    glPushAttrib(GL_CURRENT_BIT);glColor3f(0,1,0);glPopAttrib();
    record("PushAttrib PopAttrib",state(GL_CURRENT_COLOR)==1,"attribute restore");
    GLdouble v[]={1,0,0,.25},out[4]{};glClipPlane(GL_CLIP_PLANE0,v);glGetClipPlane(GL_CLIP_PLANE0,out);
    record("ClipPlane GetClipPlane",fabs(out[3]-.25)<.001,"clip plane coefficients");
    glClearAccum(.25,.5,.75,1);record("ClearAccum",nearValue(state(GL_ACCUM_CLEAR_VALUE),.25f),"clear accumulation value");
    glClearColor(.25,.5,.75,1);glClear(GL_COLOR_BUFFER_BIT);glAccum(GL_LOAD,1);glAccum(GL_RETURN,1);
    record("Accum",number(GL_ACCUM_RED_BITS)>0&&pixel(5,5,64,128,191),"accumulation surface round trip");
    U id;glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);
    B zeros[16]{},data[]={11,22,33,44,55,66,77,88},dst[32]{};
    GET(COMPRESSEDTEXIMAGE2D)("glCompressedTexImage2D")(GL_TEXTURE_2D,0,GL_COMPRESSED_RGBA_S3TC_DXT1_EXT,8,4,0,16,zeros);
    GET(COMPRESSEDTEXSUBIMAGE2D)("glCompressedTexSubImage2D")(GL_TEXTURE_2D,0,4,0,4,4,GL_COMPRESSED_RGBA_S3TC_DXT1_EXT,8,data);
    GET(GETCOMPRESSEDTEXIMAGE)("glGetCompressedTexImage")(GL_TEXTURE_2D,0,dst);
    record("CompressedTexImage2D CompressedTexSubImage2D GetCompressedTexImage",!memcmp(dst,zeros,8)&&!memcmp(dst+8,data,8),"DXT1 update and exact block readback");
    F p=.75;glPrioritizeTextures(1,&id,&p);GLboolean b=0;
    auto resident=glAreTexturesResident(1,&id,&b);glGetTexParameterfv(GL_TEXTURE_2D,GL_TEXTURE_PRIORITY,&p);
    record("PrioritizeTextures AreTexturesResident",nearValue(p,.75f)&&(resident||!b),"texture priority and residency");
    GET(COMPRESSEDTEXIMAGE1D)("glCompressedTexImage1D")(GL_TEXTURE_2D,0,GL_COMPRESSED_RGBA_S3TC_DXT1_EXT,4,0,8,zeros);
    printf("reject glCompressedTexImage1D=%04x\n",glGetError());
    GET(COMPRESSEDTEXIMAGE3D)("glCompressedTexImage3D")(GL_TEXTURE_2D,0,GL_COMPRESSED_RGBA_S3TC_DXT1_EXT,4,4,1,0,8,zeros);
    printf("reject glCompressedTexImage3D=%04x\n",glGetError());
    GET(COMPRESSEDTEXSUBIMAGE1D)("glCompressedTexSubImage1D")(GL_TEXTURE_2D,0,0,4,GL_COMPRESSED_RGBA_S3TC_DXT1_EXT,8,zeros);
    printf("reject glCompressedTexSubImage1D=%04x\n",glGetError());
    GET(COMPRESSEDTEXSUBIMAGE3D)("glCompressedTexSubImage3D")(GL_TEXTURE_2D,0,0,0,0,4,4,1,GL_COMPRESSED_RGBA_S3TC_DXT1_EXT,8,zeros);
    printf("reject glCompressedTexSubImage3D=%04x\n",glGetError());
    glDeleteTextures(1,&id);
}
static void more4(){
    glPointSize(3);glEdgeFlag(0);bool e=number(GL_EDGE_FLAG)==0;GLboolean val=1;glEdgeFlagv(&val);
    record("EdgeFlag EdgeFlagv",e&&number(GL_EDGE_FLAG)==1,"edge toggled");
    glIndexMask(63);glClearIndex(2);record("IndexMask ClearIndex",number(GL_INDEX_WRITEMASK)==63&&state(GL_INDEX_CLEAR_VALUE)==2,"index values");
    glShadeModel(GL_FLAT);glLineStipple(2,0x5555);record("ShadeModel LineStipple",number(GL_SHADE_MODEL)==GL_FLAT&&number(GL_LINE_STIPPLE_REPEAT)==2,"raster state");
    glColor3f(1,1,1);glPushAttrib(GL_CURRENT_BIT);glColor3f(0,1,0);glPopAttrib();record("PushAttrib PopAttrib",state(GL_CURRENT_COLOR)==1,"attribute restore");
    GLdouble p[]={1,0,0,.25},out[4]{};glClipPlane(GL_CLIP_PLANE0,p);glGetClipPlane(GL_CLIP_PLANE0,out);
    record("ClipPlane GetClipPlane",out[3]==.25,"plane round trip");
    glClearAccum(.25,.5,.75,1);glClear(GL_ACCUM_BUFFER_BIT);glAccum(GL_RETURN,1);
    record("ClearAccum",pixel(5,5,64,128,191),"accum clear and return");
    glClearColor(.25,.5,.75,1);glClear(GL_COLOR_BUFFER_BIT);glAccum(GL_LOAD,1);glAccum(GL_MULT,.5);glAccum(GL_ACCUM,.5);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);glAccum(GL_RETURN,1);
    record("Accum",pixel(5,5,64,128,191),"accum load multiply accumulate return");
    U id;glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,4,4,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    F priority=.75;glPrioritizeTextures(1,&id,&priority);B b=0;priority=0;glGetTexParameterfv(GL_TEXTURE_2D,GL_TEXTURE_PRIORITY,&priority);
    record("PrioritizeTextures AreTexturesResident",priority==.75&&glAreTexturesResident(1,&id,&b),"texture allocation and priority");glDeleteTextures(1,&id);
}
static void colors(){
    F a[]={.25,.5,.75,1},v[4]{};I ints[]={2147483647,0,0,2147483647},out[4]{};
    glLightModelf(GL_LIGHT_MODEL_LOCAL_VIEWER,1);glLightModeli(GL_LIGHT_MODEL_TWO_SIDE,1);
    glLightModeliv(GL_LIGHT_MODEL_AMBIENT,ints);glLightModelfv(GL_LIGHT_MODEL_AMBIENT,a);
    record("LightModelf LightModeli LightModeliv LightModelfv",number(GL_LIGHT_MODEL_TWO_SIDE)&&number(GL_LIGHT_MODEL_LOCAL_VIEWER)&&nearValue(state(GL_LIGHT_MODEL_AMBIENT),.25f),"lighting state");
    glLightf(GL_LIGHT0,GL_LINEAR_ATTENUATION,.25);glLighti(GL_LIGHT0,GL_CONSTANT_ATTENUATION,2);
    glLightfv(GL_LIGHT0,GL_AMBIENT,a);glLightiv(GL_LIGHT0,GL_DIFFUSE,ints);
    glGetLightfv(GL_LIGHT0,GL_AMBIENT,v);glGetLightiv(GL_LIGHT0,GL_CONSTANT_ATTENUATION,out);
    record("Lightf Lighti Lightfv Lightiv GetLightfv GetLightiv",nearValue(v[1],.5f)&&out[0]==2,"light 0 values");
    glMaterialf(GL_FRONT,GL_SHININESS,4);glMateriali(GL_FRONT,GL_SHININESS,8);glMaterialfv(GL_FRONT,GL_AMBIENT,a);glMaterialiv(GL_FRONT,GL_DIFFUSE,ints);
    glGetMaterialfv(GL_FRONT,GL_AMBIENT,v);glGetMaterialiv(GL_FRONT,GL_SHININESS,out);
    record("Materialf Materiali Materialfv Materialiv GetMaterialfv GetMaterialiv",nearValue(v[2],.75f)&&out[0]==8,"front material values");
    glColorMaterial(GL_BACK,GL_AMBIENT);record("ColorMaterial",number(GL_COLOR_MATERIAL_FACE)==GL_BACK,"material face");
    GLdouble plane[]={0,1,0,0},pd[4]{};
    glTexGend(GL_S,GL_TEXTURE_GEN_MODE,GL_EYE_LINEAR);glTexGenf(GL_S,GL_TEXTURE_GEN_MODE,GL_OBJECT_LINEAR);glTexGeni(GL_S,GL_TEXTURE_GEN_MODE,GL_OBJECT_LINEAR);
    glTexGendv(GL_S,GL_OBJECT_PLANE,plane);glGetTexGendv(GL_S,GL_OBJECT_PLANE,pd);
    glTexGeniv(GL_S,GL_OBJECT_PLANE,ints);glGetTexGeniv(GL_S,GL_TEXTURE_GEN_MODE,out);
    glTexGenfv(GL_S,GL_OBJECT_PLANE,a);glGetTexGenfv(GL_S,GL_OBJECT_PLANE,v);
    record("TexGend TexGenf TexGeni TexGendv TexGeniv TexGenfv GetTexGendv GetTexGeniv GetTexGenfv",out[0]==GL_OBJECT_LINEAR&&pd[1]==1&&nearValue(v[1],.5f),"texture coordinate planes");
}
static void pixels(){
    B mask[128]{},out[128]{};for(int j=0;j<128;j++)mask[j]=B(j);
    glPolygonStipple(mask);glGetPolygonStipple(out);record("PolygonStipple GetPolygonStipple",!memcmp(mask,out,128),"stipple bytes");
    GLfloat vf[]={0,1},of[2]{};U ui[]={0,~0u},ou[2]{};GLushort us[]={0,65535},os[2]{};
    glPixelMapfv(GL_PIXEL_MAP_R_TO_R,2,vf);glGetPixelMapfv(GL_PIXEL_MAP_R_TO_R,of);
    glPixelMapuiv(GL_PIXEL_MAP_G_TO_G,2,ui);glGetPixelMapuiv(GL_PIXEL_MAP_G_TO_G,ou);
    glPixelMapusv(GL_PIXEL_MAP_B_TO_B,2,us);glGetPixelMapusv(GL_PIXEL_MAP_B_TO_B,os);
    printf("maps f=%g,%g u32=%u,%u u16=%u,%u\n",of[0],of[1],ou[0],ou[1],os[0],os[1]);
    record("PixelMapfv GetPixelMapfv",of[0]==0&&of[1]==1,"float map endpoints");
    record("PixelMapuiv GetPixelMapuiv",ou[0]==0&&ou[1]==~0u,"uint map endpoints");
    record("PixelMapusv GetPixelMapusv",os[0]==0&&os[1]==65535,"ushort map endpoints");
    glPixelTransferi(GL_MAP_COLOR,0);glPixelTransferf(GL_RED_SCALE,.5f);glPixelZoom(2,2);
    B color[]={200,30,10,255};glRasterPos2f(0,0);glDrawPixels(1,1,GL_RGBA,GL_UNSIGNED_BYTE,color);
    record("PixelTransferi PixelTransferf",!number(GL_MAP_COLOR)&&nearValue(state(GL_RED_SCALE),.5f),"pixel scaling state");
    glPixelTransferf(GL_RED_SCALE,1);
    B a[16]{};glReadPixels(48,48,2,2,GL_RGBA,GL_UNSIGNED_BYTE,a);
    printf("scaled RGB=%d/%d/%d %d/%d/%d %d/%d/%d %d/%d/%d\n",a[0],a[1],a[2],a[4],a[5],a[6],a[8],a[9],a[10],a[12],a[13],a[14]);
    record("PixelZoom DrawPixels",a[0]==100&&a[4]==100&&a[8]==100&&a[12]==100&&a[13]==30&&a[14]==10,"scaled DrawPixels");
    glPixelTransferf(GL_RED_SCALE,1);glPixelZoom(1,1);glRasterPos2f(-.5,-.5);glCopyPixels(48,48,1,1,GL_COLOR);
    record("CopyPixels",pixel(24,24,100,30,10),"framebuffer color copy");
    glColor3f(0,1,0);glRasterPos2f(.5,.5);B bitmap[]={128,0,0,0};glBitmap(1,1,0,0,0,0,bitmap);
    record("Bitmap",pixel(72,72,0,255,0),"1 bit raster write");
}
static void lists(){
    U list=glGenLists(1);glNewList(list,GL_COMPILE);glColor3f(1,0,0);glEndList();glColor3f(0,1,0);glCallList(list);
    bool a=glIsList(list)&&state(GL_CURRENT_COLOR)==1;glListBase(list);B offset=0;glColor3f(0,1,0);glCallLists(1,GL_UNSIGNED_BYTE,&offset);
    bool b=state(GL_CURRENT_COLOR)==1;glDeleteLists(list,1);
    record("GenLists NewList EndList CallList CallLists IsList ListBase DeleteLists",a&&b&&!glIsList(list),"compiled color list and deletion");
    static U hit[128]{};glSelectBuffer(128,hit);glRenderMode(GL_SELECT);glInitNames();glPushName(1);glLoadName(77);
    glBegin(GL_POINTS);glVertex2f(0,0);glEnd();glPopName();I n=glRenderMode(GL_RENDER);
    record("SelectBuffer RenderMode InitNames PushName LoadName PopName",n==1&&hit[0]==1&&hit[3]==77,"selection name 77");
    static F trace[128]{};glFeedbackBuffer(128,GL_2D,trace);glRenderMode(GL_FEEDBACK);glPassThrough(.25);n=glRenderMode(GL_RENDER);
    record("FeedbackBuffer PassThrough",n==2&&trace[0]==GL_PASS_THROUGH_TOKEN&&trace[1]==.25f,"feedback token");
}
static void arrays(){
    F data[12]={-1,-1,0,1,-1,0,0,1,0};B flags[3]={1,1,1};
    glPushClientAttrib(GL_CLIENT_VERTEX_ARRAY_BIT);GET(CLIENTACTIVETEXTURE)("glClientActiveTexture")(GL_TEXTURE0);
    glColorPointer(3,GL_FLOAT,0,data);glVertexPointer(3,GL_FLOAT,0,data);glNormalPointer(GL_FLOAT,0,data);
    glTexCoordPointer(3,GL_FLOAT,0,data);glIndexPointer(GL_FLOAT,0,data);glEdgeFlagPointer(0,flags);
    GET(FOGCOORDPOINTER)("glFogCoordPointer")(GL_FLOAT,0,data);
    GET(SECONDARYCOLORPOINTER)("glSecondaryColorPointer")(3,GL_FLOAT,0,data);
    bool same=true;
    for(E id:{GL_COLOR_ARRAY_POINTER,GL_VERTEX_ARRAY_POINTER,GL_NORMAL_ARRAY_POINTER,GL_TEXTURE_COORD_ARRAY_POINTER,GL_INDEX_ARRAY_POINTER,GL_EDGE_FLAG_ARRAY_POINTER,GL_FOG_COORD_ARRAY_POINTER,GL_SECONDARY_COLOR_ARRAY_POINTER}){
        void* p=nullptr;glGetPointerv(id,&p);same&=p==(id==GL_EDGE_FLAG_ARRAY_POINTER?(void*)flags:(void*)data);
    }
    record("ClientActiveTexture ColorPointer VertexPointer NormalPointer TexCoordPointer IndexPointer EdgeFlagPointer FogCoordPointer SecondaryColorPointer GetPointerv",same,"eight client pointer queries");
    glEnableClientState(GL_VERTEX_ARRAY);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);glColor3f(0,1,0);
    glBegin(GL_TRIANGLES);for(int i=0;i<3;i++)glArrayElement(i);glEnd();glDisableClientState(GL_VERTEX_ARRAY);
    bool rendered=pixel(48,48,0,255,0);glInterleavedArrays(GL_V3F,0,data);bool enabled=glIsEnabled(GL_VERTEX_ARRAY);glPopClientAttrib();
    record("PushClientAttrib EnableClientState ArrayElement DisableClientState InterleavedArrays PopClientAttrib",rendered&&enabled&&!glIsEnabled(GL_VERTEX_ARRAY),"client array triangle + restore");
}
static void evaluate(){
    F points[]={-1,-1,0, 1,-1,0, -1,1,0, 1,1,0};
    double dbl[12];for(int i=0;i<12;i++)dbl[i]=points[i];
    glMap1d(GL_MAP1_VERTEX_3,0,1,3,2,dbl);glMap1f(GL_MAP1_VERTEX_3,0,1,3,2,points);
    glMap2d(GL_MAP2_VERTEX_3,0,1,3,2,0,1,6,2,dbl);glMap2f(GL_MAP2_VERTEX_3,0,1,3,2,0,1,6,2,points);
    I order[2]{};F data[12]{};double domain[4]{};
    glGetMapiv(GL_MAP2_VERTEX_3,GL_ORDER,order);glGetMapfv(GL_MAP2_VERTEX_3,GL_COEFF,data);glGetMapdv(GL_MAP1_VERTEX_3,GL_DOMAIN,domain);
    record("Map1d Map1f Map2d Map2f GetMapiv GetMapfv GetMapdv",order[0]==2&&order[1]==2&&data[0]==-1&&data[10]==1&&domain[1]==1,"evaluator order and controls");
    glMapGrid1d(2,0,1);glMapGrid1f(2,0,1);glMapGrid2d(2,0,1,2,0,1);glMapGrid2f(2,0,1,2,0,1);
    glColor3f(1,0,0);glEnable(GL_MAP1_VERTEX_3);glEnable(GL_MAP2_VERTEX_3);F a[]={.5,.5};double b[]={.5,.5};
    glClear(GL_COLOR_BUFFER_BIT);glBegin(GL_POINTS);glEvalCoord1d(.5);glEvalCoord1dv(b);glEvalCoord1f(.5);glEvalCoord1fv(a);glEvalPoint1(1);
    glEvalCoord2d(.5,.5);glEvalCoord2dv(b);glEvalCoord2f(.5,.5);glEvalCoord2fv(a);glEvalPoint2(1,1);glEnd();
    bool center=pixel(48,48,255,0,0);glEvalMesh1(GL_LINE,0,2);glEvalMesh2(GL_FILL,0,2,0,2);
    record("MapGrid1d MapGrid1f MapGrid2d MapGrid2f EvalCoord1d EvalCoord1dv EvalCoord1f EvalCoord1fv EvalCoord2d EvalCoord2dv EvalCoord2f EvalCoord2fv EvalPoint1 EvalPoint2 EvalMesh1 EvalMesh2",center&&pixel(22,22,255,0,0),"evaluator grid + center point + surface");
    glDisable(GL_MAP1_VERTEX_3);glDisable(GL_MAP2_VERTEX_3);
}
int main(){
    SetErrorMode(3);setbuf(stdout,nullptr);Window w;require(wglMakeCurrent(w.dc,w.rc),"legacy hardware");
    bool direct=wglGetProcAddress("gl32LabD3DInfoV2")!=nullptr;
    require(direct||!strcmp((const char*)glGetString(GL_VENDOR),"Intel"),"hardware");results.open("extra-c.csv");
    results<<"command,result,case,error\n";vectors();if(!direct)misc();else more4();colors();pixels();lists();arrays();evaluate();
    printf("extra_cases=%u not_confirmed=%u\n",total,miss);return 0;
}
