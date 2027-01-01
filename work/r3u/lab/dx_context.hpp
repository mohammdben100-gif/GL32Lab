#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <gl/gl.h>
#include <gl/glext.h>
#include <d3d11.h>
#include <d3d11_1.h>
#include <dxgi1_2.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <array>
#include <limits>
#include <functional>
#include <vector>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <map>
#include <unordered_map>
#include <unordered_set>
#include <memory>
#include <sstream>
#include <cmath>
#include <type_traits>
#include <deque>
#include "dxstats.h"
#include "trace65.hpp"

namespace gpu {
static bool ssaa=false;
static bool extra(const char* n){
    for(auto a:{"glRenderbufferStorageMultisample","glTexImage2DMultisample","glTexImage3DMultisample","glGetMultisamplefv","glSampleMaski"})
        if(!strcmp(a,n))return true;
    return false;
}
using Microsoft::WRL::ComPtr;
using std::string;
using std::vector;
using U=GLuint;using I=GLint;using E=GLenum;using B=GLboolean;using F=GLfloat;
template<class T>using Ptr=ComPtr<T>;
using Device=ID3D11Device;using DC=ID3D11DeviceContext;using Buf=ID3D11Buffer;
using Tex=ID3D11Texture2D;using View=ID3D11RenderTargetView;using Blob=ID3DBlob;
using GS=ID3D11GeometryShader;
struct Buffer{
    struct Gather168 {
        Ptr<Buf> order,packed;
        U off=0,stride=0,width=0,rows=0,begin=0,end=0;
    };
    vector<Gather168> gathers168;
    std::map<DXGI_FORMAT,Ptr<ID3D11ShaderResourceView>> attributes165;
    // Byte range in the GL store, expanded for the D3D input assembler.
    struct Expanded163 {
        Ptr<Buf> mem;
        U begin=0,end=0,width=0,cut=~0u,capacity=0;
        E shape=0;U produced=0;bool split=false,rotate=false;
    } indices163;
    vector<BYTE> constants,constantMap;
    struct UniformView {Ptr<Buf> memory;bool stale=true;};
    std::map<std::pair<UINT,UINT>,UniformView> windows;
    Ptr<Buf> mem,staging;
    bool alive=false;UINT bytes=0,tail98=0;UINT flags=0;E usage=GL_STATIC_DRAW;
    UINT offset=0,len=0;E access=0;void* mapped=nullptr;
};
struct Vtx { U buffer=0;U size=4;E type=GL_FLOAT;UINT stride=0;uintptr_t off=0;bool integer=false,enabled=false,normalized=false;U requestedStride=0;};
struct Vao {bool alive=false;U element=0;Vtx a[16];};
struct Indexed {U id=0;UINT start=0,len=0;bool range=false;};
// The buffer allocator caps byte width independently of the available VRAM.
// Both supported buffer formats use exactly four bytes per texel.
constexpr U maxBytes66=134217728u, maxVolume66=2048u, maxOutputs66=16, maxSlots66=4;
// D3D10 feature-level limits, in 32-bit scalar components.
constexpr U gsIn67=16*4,gsOut67=32*4,gsTotal67=1024;
// Physical texture grid for a logical OpenGL pixel. A zero count means ordinary storage.
static U gridX(U n){return n>=8?4:n>=2?2:1;}
static U gridY(U n){return n>=4?2:1;}
struct Image {
    E storage86=0;U texel146=0;
    // Before a layered render attachment is requested, keep D24S8 slices
    // as single-subresource textures. A sampled array is a lazy snapshot.
    vector<Ptr<Tex>> planes75;
    E depthFormat72=0,compareMode72=GL_NONE,compareFunc72=GL_LEQUAL;
    E target=0; UINT w=0,h=0,depth=0;DXGI_FORMAT fmt=DXGI_FORMAT_UNKNOWN;
    Ptr<ID3D11Resource> mem;Ptr<ID3D11ShaderResourceView> srv;
    Ptr<ID3D11Resource> cubeSample108;U cubeDirty108=0;
    Ptr<ID3D11ShaderResourceView> cubeArray161;
    U border[4]{};U buf=0,scaled=0,cubeFaces=0;bool fixed=true;
    F minLod173=-1000,maxLod173=1000,bias173=0;
    I base173=0,last173=1000;
    Ptr<ID3D11ShaderResourceView> baseView173;
    U blockLevels160=0;
    BYTE blockFaces161[13]={};
    E compressed=0;UINT levels=1;E min=GL_NEAREST_MIPMAP_LINEAR,mag=GL_LINEAR,wrap[3]={GL_REPEAT,GL_REPEAT,GL_REPEAT};
    Ptr<ID3D11SamplerState> sampler;
};
struct FB {
    U level76=0;
    bool readable=true,writable=true;
    std::array<std::shared_ptr<FB>,7> extra{};
    std::array<int,8> routes{0,-1,-1,-1,-1,-1,-1,-1};U readIndex=0;
    FB* slot(U i){return !i?this:i<=7?extra[i-1].get():nullptr;}
    FB* output(int i){return i<0||i>=8||routes[i]<0||(!i&&!writable)?nullptr:slot(routes[i]);}
    bool uses(U id) const {
        if(tex==id||dsId==id)return true;
        for(auto& target:extra)if(target&&target->tex==id)return true;return false;
    }
    U tex=0,layer=0,scaled=0,dsId=0,dsLayer=0;bool layered=false,dsLayered=false,cube108=false;
    Ptr<ID3D11ShaderResourceView> source;
    Ptr<View> view;Ptr<ID3D11DepthStencilView> depth;
    U width=0,height=0;
};
struct Input {string type,name;int slot=-1,length=0;bool flat=false,linear=false;
    bool row=false;int span=0;vector<Input> children{};
    string group77,element77,expression77;
    std::map<int,string> accessed87;
    E token77=0;
    U columns77=1,count77=1,active126=255;
};
struct Uniform {string name,type;E token=0;int width=0,slot=0,block=-1,length=0;
    bool row=false;
    int samplers68[3]={-1,-1,-1};
    vector<std::array<int,3>> units85;
    int binding85(int stage,int index=0) const {
        return units85.empty()?samplers68[stage]:units85[index][stage];
    }
    int elements()const{return length?length:1;}
    string active()const{return length?name+"[0]":name;}
};
struct Block5 {
    string packing;
    string name,instance;vector<Input> fields,roots;int size140=0;
    U binding=0;bool stages[3]{};
    string external(const Input& f)const{return instance.empty()?f.name:name+"."+f.name;}
    string hlsl(const string& field)const{return instance.empty()?field:"lab_field_"+name+"_"+field;}
};
struct Shader {
    struct Sampler85 {string base;int index,declared;};
    std::map<string,Sampler85> elements85;
    std::map<string,std::pair<string,int>> declared85;
    string outputLocals77;
    std::map<string,string> inputBlocks,outputBlocks;
    string typeDeclarations;
    bool pointOut79=false,pointIn79=false,layer=false,primitiveID=false,derivatives=false,readsPosition=false,readsClip68=false;int clip68=0,declClip68=0;
    bool upper100=false,integer100=false,pointHelper101=false;
    string helperState101,helperInit101;
    E type=0;string src,log,body,helpers;bool coord=false,depth=false,front=false;bool compiled=false,deleted=false;
    vector<Input> in,out,uniforms;vector<Block5> blocks;bool flat=false;
    int limit=0;E primitive=GL_TRIANGLES,emitted=GL_TRIANGLE_STRIP;
};
struct Program {
    // Render target component class by fragment output location.
    std::array<char,8> outputClass{};
    std::map<E,U> stages;std::map<string,U> bindings,colors;
    vector<Input> attrs;string output,log;vector<Block5> blocks;
    struct Captured {string name;U semantic,width;E type;U size=1,entries=1;};
    vector<string> capture;
    vector<Captured> linkedCapture;
    U nextMode=GL_INTERLEAVED_ATTRIBS;
    vector<Uniform> uniforms;std::map<string,U> locations;
    E primitive=GL_TRIANGLES,emitted=GL_TRIANGLE_STRIP;int maxEmit=0;bool vertexTexture=false,wideVertex=false,vertexId163=false;
    U streamMode=GL_INTERLEAVED_ATTRIBS;
    // Locations name array elements, whereas HLSL addresses 16-byte registers.
    // Matrices occupy as many registers as their scalar count requires.
    struct UniformStorage68{
        vector<U> offsets,words;
        Ptr<Buf> buffer;
        bool dirty=true;
        U* operator[](U i){return words.data()+offsets[i];}
        void append(int count,int width){
            U step=U((width+3)/4)*4;
            for(int i=0;i<count;i++){offsets.push_back(U(words.size()));words.resize(words.size()+step);}
        }
    } values;
    bool deleted=false,validated=false;int images=0;
    bool linked=false,flat=false,usesBuffer=false;
    Ptr<Blob> signature;Ptr<ID3D11VertexShader> vs;Ptr<ID3D11PixelShader> ps,simplePS;
    U flatMask109=0;string flatIO109;Ptr<GS> lastLine109;
    Ptr<GS> gs,first,last,point,line;size_t varyings=0;bool writesDepth104=false,pointCoord=false,pointSize79=false,gsPoint79=false;
    struct PointPass88 {
        Ptr<GS> emit,upper;
        Ptr<Blob> original;
        Ptr<GS> unexpanded;
        Ptr<ID3D11VertexShader> pass;
        Ptr<ID3D11InputLayout> layout;
        UINT stride=0,upperStride=0;
    } points88;
    struct CaptureStage68 {
        Ptr<GS> stream;
        std::array<Ptr<GS>,maxSlots66> splitStream{};
    };
    std::array<CaptureStage68,3> captureStages{};
    string logicSource;std::unordered_map<E,Ptr<ID3D11PixelShader>> logicVariants;
    struct Binding98 {Ptr<ID3D11VertexShader> vs;Ptr<ID3D11InputLayout> layout;U pull165=0;};
    std::unordered_map<string,Binding98> layouts;
    string vertexSource98;
};
struct Sync {Ptr<ID3D11Query> q;bool ready=false;};
struct alignas(16) Globals {
    U a[16][4]{},mask[4]{};F screen[4]{0,0,0,1};U mip[3][16]{},imageFlags[3][4]{},clipMask68[4]{};
    U draw163[4]{};
    U fetch165[16][2]{};
    struct Sampling173 { U border[4]; F low,high,bias,pad; } sampling173[3][16]{};
};
constexpr U textureUnits68=48;
struct Stencil{E func=GL_ALWAYS,a=GL_KEEP,b=GL_KEEP,d=GL_KEEP;U ref=0,read=255,write=255;};
using Matrix=std::array<F,16>;
static constexpr Matrix Identity={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
using Four=std::array<F,4>;
struct LegacyVertex {Four pos,color,uv,aux;bool edge=true;};
struct LegacyConstants {Matrix model,projection,texture;Four flags,fog,params,fogColor;U pattern[32]{},samples[4]{};};
struct Fixed{
    Ptr<GS> point,line;
    E mode=GL_MODELVIEW,primitive=GL_TRIANGLES;bool inside=false,valid=false;
    vector<Matrix> stack[3]={{Identity},{Identity},{Identity}};
    vector<LegacyVertex> list;std::array<F,4> color={1,1,1,1};LegacyConstants previous{};
    Four uv[16]{},aux{},envColor{},fogColor{};bool textured=false,sum=false,alpha=false,fog=false;
    E env=GL_MODULATE,alphaFunc=GL_ALWAYS,fogMode=GL_EXP,source=GL_FRAGMENT_DEPTH;
    F alphaRef=0,fogStart=0,fogEnd=1,density=1;
    Fixed(){for(auto& v:uv)v[3]=1;}
    Ptr<ID3D11VertexShader> vs;Ptr<ID3D11PixelShader> ps;Ptr<ID3D11InputLayout> layout;Ptr<Buf> matrices,vbo;UINT capacity=0;
};
#include "compat4.h"
struct Context;
// Three different lifetimes: D3D device, GL share group and window.
// A device can serve unrelated share groups via SwapDeviceContextState.
// Resource names stay private unless sharing was explicitly requested.
struct Drawable118 {
    U width=0,height=0;
    Ptr<View> color;
    Ptr<ID3D11DepthStencilView> depth;
    Ptr<IDXGISwapChain> chain;
    uintptr_t token=0;
};
struct Hardware118 {
    SRWLOCK mutex=SRWLOCK_INIT;
    Ptr<Device> dev;Ptr<DC> io;Ptr<ID3D11DeviceContext1> io1;
    Context* active=nullptr;
    std::unordered_map<HWND,std::shared_ptr<Drawable118>> windows;
};
static std::shared_ptr<Hardware118> hardware118(){
    // Context creation holds Exclusive. Do not keep the device alive after
    // the last group is gone. Older runtimes can still use private devices.
    static std::weak_ptr<Hardware118> last;
    auto hw=last.lock();
    if(!hw||(hw->dev&&!hw->io1)){hw=std::make_shared<Hardware118>();last=hw;}
    return hw;
}
struct DeviceGroup67 {
    std::shared_ptr<Hardware118> hw=hardware118();
    SRWLOCK& mutex=hw->mutex;
    Ptr<Device>& dev=hw->dev;
    Ptr<DC>& io=hw->io;
    Ptr<ID3D11DeviceContext1>& io1=hw->io1;
    Context*& active=hw->active;
    std::unordered_set<Context*> members;
    U id=1;
    std::unordered_map<U,Buffer> buffers;
    std::unordered_map<U,Image> textures;
    std::unordered_map<U,Shader> shaders;
    std::unordered_map<U,Program> programs;
    std::unordered_set<U> renderbuffers;
    std::unordered_map<GLsync,std::shared_ptr<Sync>> fences;
    std::unordered_set<U> deletedTextures,deletedBuffers;
    void collect();
};
struct GroupLock67 {
    DeviceGroup67& g;
    explicit GroupLock67(DeviceGroup67& group):g(group){AcquireSRWLockExclusive(&g.mutex);}
    GroupLock67(const GroupLock67&)=delete;
    ~GroupLock67(){ReleaseSRWLockExclusive(&g.mutex);}
};
struct Context {
    // Each HGLRC can block independently while another submits to the
    // shared immediate device. Never share completion events across waiters.
    Ptr<IDXGIDevice2> finishQueue138;
    HANDLE finishEvent138=nullptr;
    bool finishChecked138=false;
#ifdef GL32_TIMING138
    struct Timing138 {
        Ptr<ID3D11Query> disjoint,first,last;
        U phase=0,sleeps=0,events=0;LONGLONG ticks=0;
    } time138;
#endif
    Program::Binding98 inputs98;
    Ptr<Buf> gathered168[16];U gatheredMask168=0;
    struct IndexPass163 {
        Ptr<ID3D11VertexShader> vs;
        Ptr<ID3D11InputLayout> layout[3];
        Ptr<GS> gs;
        Ptr<Buf> params;
        U cut=~0u;
    } indexPass163;
    struct Order164 {Ptr<Buf> mem;U count=0;} orders164[3];
    Ptr<Buf> pointStream88;
    UINT pointCapacity88=0;
    Ptr<Buf> pointUpper89;
    Ptr<ID3D11ShaderResourceView> pointView89;
    UINT upperCapacity89=0;
    Ptr<ID3D11Query> pointWritten89;
    bool retained91=false;
    bool pendingPoint89=false;
    UINT64 pointOffset89=0;
    Ptr<ID3D11PixelShader> clearInt86[2];
    Ptr<ID3D11BlendState> writeInt86[16];
    Ptr<Buf> clearValue86;
    U lastInt86[4]{};
    std::unique_ptr<BYTE> handle=std::make_unique<BYTE>();
    std::shared_ptr<DeviceGroup67> group;
    Ptr<ID3DDeviceContextState> saved;
    int pixel=0;
    std::shared_ptr<Drawable118> drawable118;
    void refresh118(){
        if(!drawable118)return;
        auto& f=fb.at(0);auto& d=*drawable118;
        if(f.view.Get()==d.color.Get()&&f.depth.Get()==d.depth.Get())return;
        // Only the images belong to the window. Preserve READ_BUFFER,
        // DRAW_BUFFERi, viewport, masks and all named FBO bindings.
        f.view=d.color;f.depth=d.depth;f.width=d.width;f.height=d.height;
        dirty=targetDirty=params=true;
    }
    explicit Context(std::shared_ptr<DeviceGroup67> shared=std::make_shared<DeviceGroup67>()):group(std::move(shared)){
        group->members.insert(this);
    }
    void select(){
        if(group->active==this)return;
        auto old=group->active;
        if(saved){
            group->io1->SwapDeviceContextState(saved.Get(),old?old->saved.ReleaseAndGetAddressOf():nullptr);
            saved.Reset();
        }
        group->active=this;refresh118();
        // Rebind the per-context constant buffer. Switching the D3D state
        // cannot alter its contents. Preserve pending writes (including
        // first use and drawable changes) until draw uploads them.
        dirty=targetDirty=true;
    }
    Compat4 compat;std::deque<string> shaderOrder;
    Fixed fixed;
    E origin=GL_UPPER_LEFT,logicOp=GL_COPY;bool logic=false;
    bool polygons176=true;
    F fade=1,pointSize=1,lineWidth=1,lastPrimitive[4]{};
    Ptr<Buf> primitiveParams;Ptr<Tex> snapshot;Ptr<ID3D11ShaderResourceView> snapshotView;
    bool cull=false,writeDepth=true,scissor=false,stencil=false,offset=false,alphaBlend=false;
    E cullFace=GL_BACK,front=GL_CCW,poly=GL_FILL,cmp=GL_LESS; F slope=0,bias=0,nearZ=0,farZ=1,blendColor[4]{};
    std::array<E,4> factors{GL_ONE,GL_ZERO,GL_ONE,GL_ZERO};std::array<E,2> equations{GL_FUNC_ADD,GL_FUNC_ADD};
    std::array<I,4> box{};Stencil st[2];
    std::unordered_map<string,Ptr<ID3D11RasterizerState>> rs;
    std::unordered_map<string,Ptr<ID3D11DepthStencilState>> ds;
    std::unordered_map<string,Ptr<ID3D11BlendState>> bs;
    std::unordered_map<U,Ptr<ID3D11Query>> countQueries;
    enum class Counter91 { Input,Geometry,Generated,Written };
    struct Piece91 {Ptr<ID3D11Query> object;Counter91 counter;};
    struct Primitive91 {UINT64 value=0;std::deque<Piece91> pieces;};
    U generated91=0,written91=0;
    std::unordered_map<U,E> queryTypes91;
    std::unordered_map<U,Primitive91> results91;
    HWND window=nullptr;HDC dc=nullptr;DWORD owner=0;E error=0;
    // Proxy levels are context state, even when texture objects are shared.
    struct SampleLevel153 { I w=0,h=0,depth=0,samples=0;E internal=0;bool fixed=false; };
    SampleLevel153 proxy153[2]{};
    U testProfile=0; // Diagnostic input restrictions, never a reported GL version or profile.
    U requestedFlags125=0; // WGL bit order is different from GL_CONTEXT_FLAGS.
    bool forward125()const{return testProfile==1&&(requestedFlags125&2);}
    UINT presents=0,resizes=0;
    Ptr<Device> dev;Ptr<DC> io;
    Ptr<ID3D11VertexShader> resolveVS;Ptr<ID3D11PixelShader> resolvePS[3][2][9];Ptr<ID3D11SamplerState> downsample;
    Ptr<ID3D11PixelShader> volumePS[2];Ptr<Buf> volumeData;
    Ptr<Buf> resolveData;std::array<I,4> resolveLast{};
    bool programPoint79=false,alphaCoverage=false,alphaOne=false,multi=true;
    bool coverage=false,invertCoverage=false;F coverageValue=1;E derivative=GL_DONT_CARE;
    bool sampleMask=false;U sampleBits=~0u;U rb=0;
    E clampFragment=GL_FIXED_ONLY,clampRead=GL_FIXED_ONLY;
    std::unordered_map<U,Ptr<ID3D11Predicate>> predicates;U query=0,conditional=0;
    std::unordered_set<U> submitted;
    std::unordered_set<U>& renderbuffers=group->renderbuffers;
    std::unordered_set<U> initializedFbo;
    Ptr<ID3D11RasterizerState> raster;Ptr<Buf> cbuf;
    Ptr<ID3D11DepthStencilState> depthState;
    std::unordered_map<U,Ptr<ID3D11BlendState>> blends;
    U& id=group->id;DXStats stat{};
    std::unordered_map<U,Buffer>& buffers=group->buffers;std::unordered_map<E,U> binding;
    std::unordered_map<U,Vao> arrays;
    std::unordered_map<U,Image>& textures=group->textures;std::unordered_map<E,U> texture,units[textureUnits68];U unit=0,pack=4,unpack=4;
    Pack116 pack116,unpack140;
    std::unordered_map<U,FB> fb;U read=0,draw=0;
    std::unordered_map<U,Shader>& shaders=group->shaders;std::unordered_map<U,Program>& programs=group->programs;
    std::unordered_map<GLsync,std::shared_ptr<Sync>>& fences=group->fences;
    std::unordered_map<string,Ptr<Blob>> compiled;
    // Cache the validated front end separately from device-specific bytecode.
    // A link still checks both interfaces, locations, blocks and feedback.
    std::unordered_map<string,Shader> translated;
    size_t translatedBytes=0;
    U array=0,program=0;Vao* vao=nullptr;Program* p=nullptr;
    Globals globals;E attrKind[16]{};
    Indexed ubo[36]{},so[maxSlots66]{};
    Ptr<Buf> uniformScratch131;UINT uniformBytes131=0;
    Ptr<Buf> streamRange[maxSlots66];
    U activeSlots=0;
    U streamStarts[maxSlots66]{};
    bool streamStarted=false;
    E feedbackMode68=GL_TRIANGLES;
    U captureSlot68=2;
    U streamStride66=0;uint64_t streamUsed66=0;
    uint64_t streamVertices66=0;
    Ptr<ID3D11PixelShader> maskedClear;
    Ptr<Buf> clearData;
    Ptr<ID3D11BlendState> clearMasks[16];
    std::map<U,Ptr<ID3D11DepthStencilState>> depthClearStates70;
    bool vsSampled=false,feedback=false,restart=false,discard=false,blend=false,depth=false,clampZ105=false,dirty=true,params=true,targetDirty=false;
    E flatMode109=GL_TRIANGLES;
    U restartAt=0;E provoking=GL_LAST_VERTEX_CONVENTION;
    std::array<bool,8> blendTargets{};
    std::array<UINT,8> colorMasks{15,15,15,15,15,15,15,15};
    UINT colorMask=15;F color[4]{};F clearDepth=1;int clearStencil=0;
    I x=0,y=0,w=0,h=0;
    string renderer;
    bool start();
    ~Context(){
        if(finishEvent138)CloseHandle(finishEvent138);
        if(group->active==this){if(io)io->ClearState();group->active=nullptr;}
        group->members.erase(this);
        if(!group->members.empty())group->collect();
    }
};
#include "dx_shared67.hpp"
static thread_local Context* c=nullptr;
static thread_local E noContext=0;
static thread_local unsigned fault127=0;
static void fail(E error=GL_INVALID_OPERATION,const char* file=__builtin_FILE(),
                 const char* fn=__builtin_FUNCTION(),int line=__builtin_LINE()){
    E& target=c?c->error:noContext;
    bool debug=c&&(c->requestedFlags125&1);
    if(traceOn65)++fault127;
    if(traceOn65||debug)site125("gl-reject",file,fn,line,error,target,debug);
    if(!target)target=error;
}
static bool valid(HRESULT h,const char* file=__builtin_FILE(),const char* fn=__builtin_FUNCTION(),int line=__builtin_LINE()){
    if(FAILED(h)){
        if(c)c->stat.lastHR=h;
        if(traceOn65)site125("d3d-reject",file,fn,line,int(h),0);
        fail(h==E_OUTOFMEMORY?GL_OUT_OF_MEMORY:GL_INVALID_OPERATION,file,fn,line);return false;
    }
    return true;
}
static void textOut(const string& s,I cap,I* len,char* out){
    if(cap<0){fail(GL_INVALID_VALUE);return;}
    I n=cap?std::min(cap-1,(int)s.size()):0;
    if(out&&cap){memcpy(out,s.data(),n);out[n]=0;}
    if(len)*len=n;
}
static Ptr<Buf> makeBuffer(U bytes,UINT flags,const void* data=nullptr,bool staging=false){
    D3D11_BUFFER_DESC d={};d.ByteWidth=bytes;d.BindFlags=flags;
    if(staging){d.Usage=D3D11_USAGE_STAGING;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ|D3D11_CPU_ACCESS_WRITE;}
    D3D11_SUBRESOURCE_DATA initial={data,0,0};
    Ptr<Buf> b;valid(c->dev->CreateBuffer(&d,data?&initial:nullptr,&b));return b;
}
static bool depthTarget(FB& f){
    D3D11_TEXTURE2D_DESC t={f.width,f.height,1,1,DXGI_FORMAT_D24_UNORM_S8_UINT,{1,0},D3D11_USAGE_DEFAULT,D3D11_BIND_DEPTH_STENCIL,0,0};
    Ptr<Tex> ds;
    return valid(c->dev->CreateTexture2D(&t,nullptr,&ds))&&valid(c->dev->CreateDepthStencilView(ds.Get(),nullptr,&f.depth));
}
bool Context::start(){
    D3D_FEATURE_LEVEL levels[]={D3D_FEATURE_LEVEL_10_0},selected;
    if(group->dev){
        dev=group->dev;io=group->io;
        Ptr<ID3D11Device1> d1;
        if(!group->io1||!valid(dev.As(&d1))||
           !valid(d1->CreateDeviceContextState(0,levels,1,D3D11_SDK_VERSION,__uuidof(ID3D11Device),&selected,&saved)))return false;
    }else{
#ifdef GL32_WARP_TEST68
        constexpr auto driver68=D3D_DRIVER_TYPE_WARP;
#else
        constexpr auto driver68=D3D_DRIVER_TYPE_HARDWARE;
#endif
        if(!valid(D3D11CreateDevice(nullptr,driver68,nullptr,0,levels,1,D3D11_SDK_VERSION,&dev,&selected,&io)))return false;
        group->dev=dev;group->io=io;io.As(&group->io1);
    }
    select();
    Ptr<IDXGIDevice> dx;Ptr<IDXGIAdapter> adapter;DXGI_ADAPTER_DESC desc={};
    if(!valid(dev.As(&dx))||!valid(dx->GetAdapter(&adapter))||!valid(adapter->GetDesc(&desc)))return false;
    if(selected<D3D_FEATURE_LEVEL_10_0)return false;
#ifndef GL32_WARP_TEST68
    if(desc.VendorId==0x1414&&desc.DeviceId==0x8c)return false;
#endif
    stat.vendor=desc.VendorId;stat.device=desc.DeviceId;stat.level=selected;stat.ssaa=ssaa?4:0;
    char str[240]={};WideCharToMultiByte(CP_UTF8,0,desc.Description,-1,str,sizeof str,nullptr,nullptr);
#ifdef GL32_WARP_TEST68
    renderer=string("GL32Lab D3D11 software test WARP / ")+str;
    printf("isolated WARP software %04x:%04x level %04x\n",desc.VendorId,desc.DeviceId,selected);fflush(stdout);
#else
    renderer=string("GL32Lab D3D11 hardware / ")+str;
#endif
    UINT q=0;for(U n:{2u,4u,8u,16u})if(SUCCEEDED(dev->CheckMultisampleQualityLevels(DXGI_FORMAT_R8G8B8A8_UNORM,n,&q))&&q)stat.msaa=n;
    RECT r={};if(!window||!GetClientRect(window,&r))return false;
    w=std::max(1L,r.right);h=std::max(1L,r.bottom);
    box={0,0,w,h};
    fb.try_emplace(0); // Allocate or reuse the drawable in syncDrawable.
    D3D11_RASTERIZER_DESC rd={};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;rd.DepthClipEnable=TRUE;
    if(!valid(dev->CreateRasterizerState(&rd,&raster)))return false;
    io->RSSetState(raster.Get());
    D3D11_DEPTH_STENCIL_DESC dd={};dd.DepthEnable=FALSE;dd.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;dd.DepthFunc=D3D11_COMPARISON_ALWAYS;
    if(!valid(dev->CreateDepthStencilState(&dd,&depthState)))return false;
    cbuf=makeBuffer(sizeof(Globals),D3D11_BIND_CONSTANT_BUFFER);if(!cbuf)return false;
    vao=&arrays[0];vao->alive=true;
    for(auto& a:globals.a)a[3]=0x3f800000;
    return true;
}
static BOOL WINAPI info(DXStats* out){
    if(!out||!c||out->size!=sizeof(DXStats))return FALSE;
    *out=c->stat;return TRUE;
}
static BOOL WINAPI frameInfo(UINT* values){
    if(!c||!values)return FALSE;
    values[0]=c->fb.at(0).width;values[1]=c->fb.at(0).height;
    values[2]=c->resizes;values[3]=c->presents;
    return TRUE;
}
// Keep all application FBOs and the explicit viewport/scissor state intact.
// Back-buffer references exist only inside swapBuffers, never in the GL FBO.
static constexpr wchar_t windowKey118[]=L"GL32Lab.Drawable.49D79A14-CB76-4C75-B58F-FE3F2AB126A4";
static uintptr_t windowToken118(HWND h){return reinterpret_cast<uintptr_t>(GetPropW(h,windowKey118));}
static bool syncDrawable(){
    RECT rc{};
    if(!GetClientRect(c->window,&rc))return false;
    auto target=c->drawable118;
    auto& windows=c->group->hw->windows;
    const auto token=windowToken118(c->window);
    bool create=false;
    if(!target||target->token!=token){
        auto it=windows.find(c->window);
        if(it!=windows.end()&&it->second->token==token)target=it->second;
        else{
            // A destroyed HWND may be reused. Do not inherit a stale swap
            // chain or pixels. Prune on a new drawable, never per draw.
            for(auto i=windows.begin();i!=windows.end();)
                if(windowToken118(i->first)!=i->second->token)i=windows.erase(i);
                else ++i;
            target=std::make_shared<Drawable118>();
            static uintptr_t nextToken=0;
            target->token=++nextToken;
            if(!SetPropW(c->window,windowKey118,reinterpret_cast<HANDLE>(target->token)))return false;
            create=true;
        }
    }
    bool minimized=rc.right<1||rc.bottom<1;
    U width=std::max(1L,rc.right),height=std::max(1L,rc.bottom);
    if(!target->color||(!minimized&&(target->width!=width||target->height!=height))){
        FB next;next.width=width;next.height=height;
        D3D11_TEXTURE2D_DESC d={width,height,1,1,DXGI_FORMAT_R8G8B8A8_UNORM,{1,0},D3D11_USAGE_DEFAULT,D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE,0,0};
        Ptr<Tex> tex;
        if(!valid(c->dev->CreateTexture2D(&d,nullptr,&tex))||
           !valid(c->dev->CreateRenderTargetView(tex.Get(),nullptr,&next.view))||!depthTarget(next))return false;
        if(target->chain&&!valid(target->chain->ResizeBuffers(0,width,height,DXGI_FORMAT_UNKNOWN,0)))return false;
        if(target->color)++c->resizes;
        target->width=width;target->height=height;
        target->color=std::move(next.view);target->depth=std::move(next.depth);
    }
    if(create)windows[c->window]=target;
    if(!c->draw&&c->fb.at(0).view.Get()!=target->color.Get())c->io->OMSetRenderTargets(0,nullptr,nullptr);
    c->drawable118=std::move(target);c->refresh118();
    return true;
}
// WGL_EXT_swap_control follows the HWND, including across HGLRC changes.
// Store interval+1 to distinguish an explicit zero from a new window. HWND
// destruction releases the property list, no global handle registry is kept.
static constexpr wchar_t intervalKey110[]=L"GL32Lab.SwapInterval.63873862-2D86-493B-8E0C-69B1D273BD30";
static UINT interval110(HWND window){
    auto value=reinterpret_cast<UINT_PTR>(GetPropW(window,intervalKey110));
    return value>=1&&value<=5?UINT(value-1):1u;
}
static BOOL WINAPI swapBuffers(HDC dc){
    if(!c||c->dc!=dc||WindowFromDC(dc)!=c->window){SetLastError(ERROR_INVALID_HANDLE);return FALSE;}
    GroupLock67 access(*c->group);c->select();
    auto& f=c->fb[0];
    if(!c->drawable118->chain){
        Ptr<IDXGIDevice> dx;Ptr<IDXGIAdapter> a;Ptr<IDXGIFactory> factory;
        if(!valid(c->dev.As(&dx))||!valid(dx->GetAdapter(&a))||!valid(a->GetParent(IID_PPV_ARGS(&factory))))return FALSE;
        DXGI_SWAP_CHAIN_DESC sc={};sc.BufferDesc.Width=f.width;sc.BufferDesc.Height=f.height;
        sc.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;sc.SampleDesc.Count=1;sc.BufferCount=1;
        sc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sc.OutputWindow=c->window;sc.Windowed=TRUE;
        if(!valid(factory->CreateSwapChain(c->dev.Get(),&sc,&c->drawable118->chain)))return FALSE;
    }
    Ptr<Tex> output;Ptr<ID3D11Resource> src;
    if(!valid(c->drawable118->chain->GetBuffer(0,IID_PPV_ARGS(&output))))return FALSE;
    f.view->GetResource(&src);c->io->CopyResource(output.Get(),src.Get());
    if(!valid(c->drawable118->chain->Present(interval110(c->window),0)))return FALSE;
    ++c->presents;output.Reset();
    return syncDrawable();
}
}
