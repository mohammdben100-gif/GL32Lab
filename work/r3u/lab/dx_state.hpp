#pragma once
#include "profile92.hpp"
namespace gpu {
#include "dx_attachment107.hpp"
static void APIENTRY dViewport(I x,I y,I w,I h){
    if(x<0||y<0||w<0||h<0||w>4096||h>4096){fail(GL_INVALID_VALUE);return;}
    if(!c->draw&&!syncDrawable())return;
    c->x=x;c->y=y;c->w=w;c->h=h;c->dirty=true;
}
static void APIENTRY dColorMaski(U i,B r,B g,B b,B a){
    if(i>=8){fail(GL_INVALID_VALUE);return;}
    c->colorMasks[i]=U(r!=0)|(U(g!=0)<<1)|(U(b!=0)<<2)|(U(a!=0)<<3);
    if(!i)c->colorMask=c->colorMasks[0];c->dirty=true;
}
static void APIENTRY dColorMask(B r,B g,B b,B a){dColorMaski(0,r,g,b,a);c->colorMasks.fill(c->colorMask);}
// The compatibility clip plane tokens alias the Core clip distances.
static bool clip96(E key){return key>=GL_CLIP_DISTANCE0&&key<=GL_CLIP_DISTANCE7;}
static bool legacyCap96(E key){
    return !clip96(key)&&(oldEnable(key)||clientSlot(key)>=0||key==GL_TEXTURE_2D||
        key==GL_COLOR_SUM||key==GL_FOG||key==GL_ALPHA_TEST);
}
static void enable(E p,bool v){
    if(c->testProfile==1&&legacyCap96(p)){fail(GL_INVALID_ENUM);return;}
    if(oldEnable(p)){if(v)c->compat.old.enabled.insert(p);else c->compat.old.enabled.erase(p);c->dirty=true;return;}
    switch(p){
    case GL_TEXTURE_2D:if(c->unit!=0){fail();return;}c->fixed.textured=v;break;
    case GL_COLOR_SUM:c->fixed.sum=v;break;
    case GL_FOG:c->fixed.fog=v;break;
    case GL_ALPHA_TEST:c->fixed.alpha=v;break;
    case GL_SCISSOR_TEST:c->scissor=v;break;case GL_CULL_FACE:c->cull=v;break;
    case GL_STENCIL_TEST:c->stencil=v;break;case GL_POLYGON_OFFSET_FILL:c->offset=v;break;
    case GL_BLEND:c->blend=v;c->blendTargets.fill(v);break;case GL_DEPTH_TEST:c->depth=v;break;
    case GL_DEPTH_CLAMP:
        if(c->clampZ105==v)return;
        c->clampZ105=v;c->globals.imageFlags[1][2]=v;c->params=true;break;
    case GL_COLOR_LOGIC_OP:c->logic=v;break;
    case GL_SAMPLE_COVERAGE:c->coverage=v;break;
    case GL_SAMPLE_ALPHA_TO_COVERAGE:c->alphaCoverage=v;break;
    case GL_SAMPLE_ALPHA_TO_ONE:c->alphaOne=v;break;
    case 0x8642:c->programPoint79=v;break;
    case GL_MULTISAMPLE:c->multi=v;break;
    case GL_SAMPLE_MASK:if(!ssaa){fail(GL_INVALID_ENUM);return;}c->sampleMask=v;break;
    case GL_RASTERIZER_DISCARD:c->discard=v;break;case GL_PRIMITIVE_RESTART:c->restart=v;break;
    case GL_DITHER:if(v)fail();return;default:fail(GL_INVALID_ENUM);return;}c->dirty=true;
}
static void APIENTRY dEnable(E p){enable(p,true);}
static void APIENTRY dDisable(E p){enable(p,false);}
static void APIENTRY dEnablei(E p,U i){if(p!=GL_BLEND)fail(GL_INVALID_ENUM);else if(i>=8)fail(GL_INVALID_VALUE);else{c->blendTargets[i]=true;if(!i)c->blend=true;c->dirty=true;}}
static void APIENTRY dDisablei(E p,U i){if(p!=GL_BLEND)fail(GL_INVALID_ENUM);else if(i>=8)fail(GL_INVALID_VALUE);else{c->blendTargets[i]=false;if(!i)c->blend=false;c->dirty=true;}}
static B APIENTRY dIsEnabledi(E p,U i){if(p!=GL_BLEND)fail(GL_INVALID_ENUM);else if(i>=8)fail(GL_INVALID_VALUE);else return c->blendTargets[i];return false;}
static void APIENTRY dPrimitiveRestartIndex(U idx){c->restartAt=idx;}
static void APIENTRY dProvokingVertex(E m){
    if(m!=GL_FIRST_VERTEX_CONVENTION&&m!=GL_LAST_VERTEX_CONVENTION){fail(GL_INVALID_ENUM);return;}
    c->provoking=m;c->globals.imageFlags[2][3]=m==GL_FIRST_VERTEX_CONVENTION;c->params=c->dirty=true;
}
template<class T>static void getIndex(E t,U i,T* out){
    if(t==GL_SAMPLE_MASK_VALUE&&ssaa){
        if(i)fail(GL_INVALID_VALUE);
        else if constexpr(std::is_same_v<T,GLboolean>)*out=c->sampleBits?GL_TRUE:GL_FALSE;
        else *out=T(c->sampleBits);
        return;
    }
    if(t==GL_COLOR_WRITEMASK||t==GL_BLEND){
        if(i>=8){fail(GL_INVALID_VALUE);return;}
        if(t==GL_BLEND)*out=c->blendTargets[i];else for(int j=0;j<4;j++)out[j]=(c->colorMasks[i]>>j)&1;
        return;
    }
    bool u=t==GL_UNIFORM_BUFFER_START||t==GL_UNIFORM_BUFFER_SIZE||t==GL_UNIFORM_BUFFER_BINDING;
    if(!u&&t!=GL_TRANSFORM_FEEDBACK_BUFFER_START&&t!=GL_TRANSFORM_FEEDBACK_BUFFER_SIZE&&t!=GL_TRANSFORM_FEEDBACK_BUFFER_BINDING){fail(GL_INVALID_ENUM);return;}
    if(i>=(u?36u:maxSlots66)){fail(GL_INVALID_VALUE);return;}
    auto& b=u?c->ubo[i]:c->so[i];
    U value=(t==GL_UNIFORM_BUFFER_START||t==GL_TRANSFORM_FEEDBACK_BUFFER_START)?b.start:
        (t==GL_UNIFORM_BUFFER_SIZE||t==GL_TRANSFORM_FEEDBACK_BUFFER_SIZE)?(b.range?b.len:0):b.id;
    if constexpr(std::is_same_v<T,GLboolean>)*out=value?GL_TRUE:GL_FALSE;
    else *out=T(value);
}
static void APIENTRY dGetBooleani_v(E t,U i,B* out){
    getIndex(t,i,out);
}
static void APIENTRY dGetIntegeri_v(E t,U i,I* out){getIndex(t,i,out);}
static void APIENTRY dGetInteger64i_v(E t,U i,GLint64* out){getIndex(t,i,out);}
static const GLubyte* APIENTRY dGetStringi(E p,U n){
    if(p!=GL_EXTENSIONS){fail(GL_INVALID_ENUM);return nullptr;}
    if(n==0)return (const GLubyte*)"GL_LAB_d3d11_backend";
    if(ssaa&&n==1)return (const GLubyte*)"GL_LAB_ordered_grid_1_2_4_8";
    fail(GL_INVALID_VALUE);return nullptr;
}
static const GLubyte* APIENTRY dGetString(E p){
    auto profile=gl32profile::select(3,2,c->testProfile);
    switch(p){case GL_VENDOR:return (const GLubyte*)"GL32Lab";
    case GL_RENDERER:return (const GLubyte*)c->renderer.c_str();
    case GL_VERSION:return (const GLubyte*)(profile?profile->version:gl32profile::experimental);
    case GL_SHADING_LANGUAGE_VERSION:return (const GLubyte*)(profile?profile->shading:gl32profile::partialGLSL);
    case GL_EXTENSIONS:if(c->testProfile==1){fail(GL_INVALID_ENUM);return nullptr;}return (const GLubyte*)(ssaa?"GL_LAB_d3d11_backend GL_LAB_ordered_grid_1_2_4_8":"GL_LAB_d3d11_backend");
    default:fail(GL_INVALID_ENUM);return nullptr;}
}
static unsigned rawState96(E p,GLdouble* out){
    if(clip96(p)){*out=on4(p);return 1;}
    if(p==GL_MAX_CLIP_DISTANCES){*out=8;return 1;}
    if(c->testProfile!=1){
        if(p>=GL_RED_BITS&&p<=GL_STENCIL_BITS){*out=compatBits107(p-GL_RED_BITS);return 1;}
        if(oldRead(p,out))return p==GL_CURRENT_NORMAL?3:p==GL_CURRENT_RASTER_POSITION||p==GL_CURRENT_RASTER_COLOR||
            p==GL_LIGHT_MODEL_AMBIENT||p==GL_ACCUM_CLEAR_VALUE?4:1;
        switch(p){
        case GL_TEXTURE_2D:*out=!c->unit&&c->fixed.textured;return 1;
        case GL_COLOR_SUM:*out=c->fixed.sum;return 1;
        case GL_FOG:*out=c->fixed.fog;return 1;
        case GL_ALPHA_TEST:*out=c->fixed.alpha;return 1;
        default:break;
        }
    }else switch(p){
    case GL_MATRIX_MODE:case GL_MODELVIEW_STACK_DEPTH:case GL_PROJECTION_STACK_DEPTH:case GL_TEXTURE_STACK_DEPTH:
    case GL_CLAMP_FRAGMENT_COLOR:fail(GL_INVALID_ENUM);return 0;
    default:break;
    }
    switch(p){
    // GL 3.2 exposes only the forward-compatible flag. Debug validation
    // does not advertise KHR_debug or change the reported version.
    case GL_CONTEXT_FLAGS:*out=c->forward125()?1:0;return 1;
    case GL_MAX_VIEWPORT_DIMS:out[0]=out[1]=4096;return 2;
    case GL_MAX_RENDERBUFFER_SIZE:*out=4096;return 1;
    case GL_DOUBLEBUFFER:*out=c->draw==0;return 1;
    case GL_STEREO:*out=0;return 1;
    case GL_POLYGON_OFFSET_FILL:*out=c->offset;return 1;
    case GL_RASTERIZER_DISCARD:*out=c->discard;return 1;
    case GL_PRIMITIVE_RESTART:*out=c->restart;return 1;
    case GL_LOGIC_OP_MODE:*out=c->logicOp;return 1;
    case GL_COLOR_LOGIC_OP:*out=c->logic;return 1;
    case GL_POINT_SPRITE_COORD_ORIGIN:*out=c->origin;return 1;
    case GL_SAMPLE_COVERAGE_INVERT:*out=c->invertCoverage;return 1;
    case GL_FRAGMENT_SHADER_DERIVATIVE_HINT:*out=c->derivative;return 1;
    case GL_MATRIX_MODE:*out=c->fixed.mode;return 1;
    case GL_MODELVIEW_STACK_DEPTH:case GL_PROJECTION_STACK_DEPTH:case GL_TEXTURE_STACK_DEPTH:*out=c->fixed.stack[p-GL_MODELVIEW_STACK_DEPTH].size();return 1;
    case GL_SCISSOR_BOX:for(int i=0;i<4;i++)out[i]=c->box[i];return 4;
    case GL_FRONT_FACE:*out=c->front;return 1;
    case GL_CULL_FACE_MODE:*out=c->cullFace;return 1;
    case GL_BLEND:*out=c->blend;return 1;
    case GL_CULL_FACE:*out=c->cull;return 1;
    case GL_DEPTH_TEST:*out=c->depth;return 1;
    case GL_DEPTH_CLAMP:*out=c->clampZ105;return 1;
    case GL_STENCIL_TEST:*out=c->stencil;return 1;
    case GL_SCISSOR_TEST:*out=c->scissor;return 1;
    case GL_POLYGON_MODE:out[0]=out[1]=c->poly;return 2;
    case GL_BLEND_SRC_RGB:*out=c->factors[0];return 1;
    case GL_BLEND_DST_RGB:*out=c->factors[1];return 1;
    case GL_BLEND_SRC_ALPHA:*out=c->factors[2];return 1;
    case GL_BLEND_DST_ALPHA:*out=c->factors[3];return 1;
    case GL_BLEND_EQUATION_RGB:*out=c->equations[0];return 1;
    case GL_BLEND_EQUATION_ALPHA:*out=c->equations[1];return 1;
    case GL_DEPTH_FUNC:*out=c->cmp;return 1;
    case GL_DEPTH_WRITEMASK:*out=c->writeDepth;return 1;
    case GL_COLOR_WRITEMASK:for(int i=0;i<4;i++)out[i]=(c->colorMask>>i)&1;return 4;
    case GL_STENCIL_FUNC:*out=c->st[0].func;return 1;
    case GL_STENCIL_CLEAR_VALUE:*out=c->clearStencil;return 1;
    case GL_STENCIL_VALUE_MASK:*out=c->st[0].read;return 1;
    case GL_STENCIL_FAIL:*out=c->st[0].a;return 1;
    case GL_STENCIL_PASS_DEPTH_FAIL:*out=c->st[0].b;return 1;
    case GL_STENCIL_PASS_DEPTH_PASS:*out=c->st[0].d;return 1;
    case GL_STENCIL_BACK_FUNC:*out=c->st[1].func;return 1;
    case GL_STENCIL_BACK_REF:*out=c->st[1].ref;return 1;
    case GL_STENCIL_BACK_VALUE_MASK:*out=c->st[1].read;return 1;
    case GL_STENCIL_BACK_FAIL:*out=c->st[1].a;return 1;
    case GL_STENCIL_BACK_PASS_DEPTH_FAIL:*out=c->st[1].b;return 1;
    case GL_STENCIL_BACK_PASS_DEPTH_PASS:*out=c->st[1].d;return 1;
    case GL_STENCIL_REF:*out=c->st[0].ref;return 1;
    case GL_STENCIL_WRITEMASK:*out=c->st[0].write;return 1;
    case GL_STENCIL_BACK_WRITEMASK:*out=c->st[1].write;return 1;
    case GL_DRAW_BUFFER:case GL_DRAW_BUFFER0:case GL_DRAW_BUFFER1:case GL_DRAW_BUFFER2:case GL_DRAW_BUFFER3:case GL_DRAW_BUFFER4:case GL_DRAW_BUFFER5:case GL_DRAW_BUFFER6:case GL_DRAW_BUFFER7:{
        int slot=c->fb[c->draw].routes[p==GL_DRAW_BUFFER?0:p-GL_DRAW_BUFFER0];
        *out=slot<0?GL_NONE:c->draw?GL_COLOR_ATTACHMENT0+slot:GL_BACK;return 1;}
    case GL_READ_BUFFER:*out=c->fb[c->read].readable?(c->read?GL_COLOR_ATTACHMENT0+c->fb[c->read].readIndex:GL_BACK):GL_NONE;return 1;
    case GL_VIEWPORT:out[0]=c->x;out[1]=c->y;out[2]=c->w;out[3]=c->h;return 4;
    case GL_NUM_EXTENSIONS:*out=ssaa?2:1;return 1;
    case GL_CLAMP_READ_COLOR:*out=c->clampRead;return 1;
    case GL_CLAMP_FRAGMENT_COLOR:*out=c->clampFragment;return 1;
    case GL_ACTIVE_TEXTURE:*out=GL_TEXTURE0+c->unit;return 1;
    case GL_TEXTURE_BINDING_2D:*out=c->texture[GL_TEXTURE_2D];return 1;
    case GL_TEXTURE_BINDING_1D:*out=c->texture[GL_TEXTURE_1D];return 1;
    case GL_TEXTURE_BINDING_1D_ARRAY:*out=c->texture[GL_TEXTURE_1D_ARRAY];return 1;
    case GL_TEXTURE_BINDING_2D_ARRAY:*out=c->texture[GL_TEXTURE_2D_ARRAY];return 1;
    case GL_TEXTURE_BINDING_3D:*out=c->texture[GL_TEXTURE_3D];return 1;
    case GL_TEXTURE_BINDING_RECTANGLE:*out=c->texture[GL_TEXTURE_RECTANGLE];return 1;
    case GL_MAX_RECTANGLE_TEXTURE_SIZE:*out=4096;return 1;
    case GL_TEXTURE_BINDING_CUBE_MAP:*out=c->texture[GL_TEXTURE_CUBE_MAP];return 1;
    case GL_MAX_CUBE_MAP_TEXTURE_SIZE:case GL_MAX_TEXTURE_SIZE:*out=4096;return 1;
    case GL_MAX_TEXTURE_LOD_BIAS:*out=15;return 1;
    case GL_MAX_ARRAY_TEXTURE_LAYERS:*out=512;return 1;
    case GL_MAX_3D_TEXTURE_SIZE:*out=maxVolume66;return 1;
    case GL_MAX_TEXTURE_BUFFER_SIZE:*out=maxBytes66/4;return 1;
    case GL_MAX_TRANSFORM_FEEDBACK_INTERLEAVED_COMPONENTS:*out=maxOutputs66*4;return 1;
    case GL_MAX_TRANSFORM_FEEDBACK_SEPARATE_ATTRIBS:*out=maxSlots66;return 1;
    case GL_MAX_TRANSFORM_FEEDBACK_SEPARATE_COMPONENTS:*out=4;return 1;
    case GL_MAX_VERTEX_TEXTURE_IMAGE_UNITS:case GL_MAX_TEXTURE_IMAGE_UNITS:case GL_MAX_GEOMETRY_TEXTURE_IMAGE_UNITS:*out=16;return 1;
    case GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS:*out=textureUnits68;return 1;
    case GL_MAX_VERTEX_UNIFORM_COMPONENTS:case GL_MAX_GEOMETRY_UNIFORM_COMPONENTS:case GL_MAX_FRAGMENT_UNIFORM_COMPONENTS:*out=1024;return 1;
    case GL_PIXEL_PACK_BUFFER_BINDING:*out=bound(GL_PIXEL_PACK_BUFFER);return 1;
    case GL_PIXEL_UNPACK_BUFFER_BINDING:*out=bound(GL_PIXEL_UNPACK_BUFFER);return 1;
    case GL_UNPACK_ROW_LENGTH:case GL_UNPACK_IMAGE_HEIGHT:case GL_UNPACK_SKIP_ROWS:case GL_UNPACK_SKIP_PIXELS:
    case GL_UNPACK_SKIP_IMAGES:case GL_UNPACK_SWAP_BYTES:case GL_UNPACK_LSB_FIRST:
    case GL_PACK_ROW_LENGTH:case GL_PACK_IMAGE_HEIGHT:case GL_PACK_SKIP_ROWS:case GL_PACK_SKIP_PIXELS:
    case GL_PACK_SKIP_IMAGES:case GL_PACK_SWAP_BYTES:case GL_PACK_LSB_FIRST:*out=*packParam116(p);return 1;
    case GL_PACK_ALIGNMENT:*out=c->pack;return 1;
    case GL_UNPACK_ALIGNMENT:*out=c->unpack;return 1;
    case GL_MAX_VERTEX_ATTRIBS:*out=16;return 1;
    case GL_MAX_VERTEX_OUTPUT_COMPONENTS:*out=maxOutputs66*4;return 1;
    case GL_MAX_FRAGMENT_INPUT_COMPONENTS:*out=gsOut67;return 1;
    case GL_MAX_VARYING_COMPONENTS:
        if(c->forward125()){fail(GL_INVALID_ENUM);return 0;}
        *out=maxOutputs66*4-4;return 1;
    case GL_MIN_PROGRAM_TEXEL_OFFSET:*out=-8;return 1;
    case GL_MAX_PROGRAM_TEXEL_OFFSET:*out=7;return 1;
    case GL_MAX_COMBINED_VERTEX_UNIFORM_COMPONENTS:
    case GL_MAX_COMBINED_GEOMETRY_UNIFORM_COMPONENTS:
    case GL_MAX_COMBINED_FRAGMENT_UNIFORM_COMPONENTS:
        *out=12*(65536/4)+1024;return 1;
    case GL_MAX_GEOMETRY_OUTPUT_VERTICES:*out=256;return 1;
    case GL_MAX_GEOMETRY_INPUT_COMPONENTS:*out=gsIn67;return 1;
    case GL_MAX_GEOMETRY_OUTPUT_COMPONENTS:*out=gsOut67;return 1;
    case GL_MAX_GEOMETRY_TOTAL_OUTPUT_COMPONENTS:*out=gsTotal67;return 1;
    case GL_MAX_VERTEX_UNIFORM_BLOCKS:case GL_MAX_FRAGMENT_UNIFORM_BLOCKS:case GL_MAX_GEOMETRY_UNIFORM_BLOCKS:*out=12;return 1;
    case GL_MAX_COMBINED_UNIFORM_BLOCKS:case GL_MAX_UNIFORM_BUFFER_BINDINGS:*out=36;return 1;
    case GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT:*out=16;return 1;
    case GL_MAX_UNIFORM_BLOCK_SIZE:*out=65536;return 1;
    case GL_MAX_SERVER_WAIT_TIMEOUT:*out=0;return 1;
    case GL_TEXTURE_BINDING_2D_MULTISAMPLE:*out=c->texture[GL_TEXTURE_2D_MULTISAMPLE];return 1;
    case GL_TEXTURE_BINDING_2D_MULTISAMPLE_ARRAY:*out=c->texture[GL_TEXTURE_2D_MULTISAMPLE_ARRAY];return 1;
    case GL_RENDERBUFFER_BINDING:*out=c->rb;return 1;
    case GL_SAMPLE_ALPHA_TO_COVERAGE:*out=c->alphaCoverage;return 1;
    case GL_SAMPLE_ALPHA_TO_ONE:*out=c->alphaOne;return 1;
    case 0x8642:*out=c->programPoint79;return 1;
    case GL_MULTISAMPLE:*out=c->multi;return 1;
    case GL_SAMPLE_MASK:*out=c->sampleMask;return 1;
    case GL_SAMPLE_COVERAGE:*out=c->coverage;return 1;
    case GL_MAX_SAMPLE_MASK_WORDS:*out=ssaa?1:0;return 1;
    case GL_MAX_DEPTH_TEXTURE_SAMPLES:*out=ssaa?8:0;return 1;
    case GL_MAX_INTEGER_SAMPLES:*out=ssaa?8:0;return 1;
    case GL_MAX_COLOR_TEXTURE_SAMPLES:case GL_MAX_SAMPLES:*out=ssaa?8:0;return 1;
    case GL_SAMPLE_BUFFERS:*out=c->fb[c->draw].scaled!=0;return 1;
    case GL_SAMPLES:*out=c->fb[c->draw].scaled;return 1;
    case GL_MAX_DRAW_BUFFERS:case GL_MAX_COLOR_ATTACHMENTS:*out=8;return 1;
    case GL_CURRENT_PROGRAM:*out=c->program;return 1;
    case GL_VERTEX_ARRAY_BINDING:*out=c->array;return 1;
    case GL_ARRAY_BUFFER_BINDING:*out=bound(GL_ARRAY_BUFFER);return 1;
    case GL_COPY_READ_BUFFER:case GL_COPY_WRITE_BUFFER:*out=bound(p);return 1;
    case GL_UNIFORM_BUFFER_BINDING:*out=bound(GL_UNIFORM_BUFFER);return 1;
    case GL_TRANSFORM_FEEDBACK_BUFFER_BINDING:*out=bound(GL_TRANSFORM_FEEDBACK_BUFFER);return 1;
    case GL_TEXTURE_BINDING_BUFFER:*out=c->texture[GL_TEXTURE_BUFFER];return 1;
    case GL_TEXTURE_BUFFER_BINDING:*out=bound(GL_TEXTURE_BUFFER);return 1;
    case GL_ELEMENT_ARRAY_BUFFER_BINDING:*out=c->vao->element;return 1;
    case GL_DRAW_FRAMEBUFFER_BINDING:*out=c->draw;return 1;
    case GL_READ_FRAMEBUFFER_BINDING:*out=c->read;return 1;
    case GL_PRIMITIVE_RESTART_INDEX:*out=c->restartAt;return 1;
    case GL_PROVOKING_VERTEX:*out=c->provoking;return 1;
    default:fail(GL_INVALID_ENUM);return 0;
    }
}
static void APIENTRY dFlush(){c->io->Flush();}
static GLsync APIENTRY dFenceSync(E cond,GLbitfield flags){
    if(cond!=GL_SYNC_GPU_COMMANDS_COMPLETE){fail(GL_INVALID_ENUM);return nullptr;}
    if(flags){fail(GL_INVALID_VALUE);return nullptr;}
    auto s=std::make_shared<Sync>();D3D11_QUERY_DESC q={D3D11_QUERY_EVENT,0};
    if(!valid(c->dev->CreateQuery(&q,&s->q)))return nullptr;
    c->io->End(s->q.Get());GLsync handle=reinterpret_cast<GLsync>(s.get());c->fences[handle]=std::move(s);return handle;
}
static B APIENTRY dIsSync(GLsync s){return c->fences.count(s)!=0;}
static void APIENTRY dDeleteSync(GLsync s){if(s&&!c->fences.erase(s))fail(GL_INVALID_VALUE);}
static HRESULT poll106(Sync& s){
    if(s.ready)return S_OK;
    HRESULT hr=c->io->GetData(s.q.Get(),nullptr,0,D3D11_ASYNC_GETDATA_DONOTFLUSH);
    if(hr==S_OK)s.ready=true;
    else if(FAILED(hr))valid(hr);
    return hr;
}
static E APIENTRY dClientWaitSync(GLsync h,GLbitfield flags,GLuint64 timeout){
    auto it=c->fences.find(h);
    if(it==c->fences.end()||(flags&~GL_SYNC_FLUSH_COMMANDS_BIT)){fail(GL_INVALID_VALUE);return GL_WAIT_FAILED;}
    HRESULT state=poll106(*it->second);
    if(state==S_OK)return GL_ALREADY_SIGNALED;
    if(FAILED(state))return GL_WAIT_FAILED;
    if(flags)c->io->Flush();
    if(!timeout)return GL_TIMEOUT_EXPIRED;
    // DeleteSync invalidates the public name immediately. A pending wait
    // retains the query, even across table erasure or a peer's rehash.
    auto fence=it->second;
    LARGE_INTEGER now,begin,freq;QueryPerformanceFrequency(&freq);QueryPerformanceCounter(&begin);
    for(;;){
        state=poll106(*fence);
        if(state==S_OK)return GL_CONDITION_SATISFIED;
        if(FAILED(state))return GL_WAIT_FAILED;
        QueryPerformanceCounter(&now);
        double left=double(timeout)-(now.QuadPart-begin.QuadPart)*1e9/freq.QuadPart;
        if(left<=0)return GL_TIMEOUT_EXPIRED;
        // Both the exported call and Finish hold GroupLock67. Let another
        // current context submit its Flush while this thread is suspended.
        // The immediate queue's GetData does not require a pipeline swap.
        auto& mutex=c->group->mutex;
        ReleaseSRWLockExclusive(&mutex);
#ifdef GL32_TIMING138
        LARGE_INTEGER sleepStart,sleepEnd;QueryPerformanceCounter(&sleepStart);
#endif
        Sleep(left<1000000.?0:1);
#ifdef GL32_TIMING138
        QueryPerformanceCounter(&sleepEnd);
        ++c->time138.sleeps;c->time138.ticks+=sleepEnd.QuadPart-sleepStart.QuadPart;
#endif
        AcquireSRWLockExclusive(&mutex);
    }
}
static void APIENTRY dWaitSync(GLsync h,GLbitfield flags,GLuint64 timeout){
    // In this backend a sync belongs to the same immediate queue. Later commands already follow End(query).
    if(!dIsSync(h)||flags||timeout!=GL_TIMEOUT_IGNORED)fail(GL_INVALID_VALUE);
}
static void APIENTRY dGetSynciv(GLsync h,E p,I cap,I* length,I* values){
    if(!dIsSync(h)||cap<0){fail(GL_INVALID_VALUE);return;}
    I v;switch(p){case GL_SYNC_STATUS:{
        HRESULT state=poll106(*c->fences[h]);
        if(FAILED(state))return;
        v=state==S_OK?GL_SIGNALED:GL_UNSIGNALED;break;}
    case GL_SYNC_CONDITION:v=GL_SYNC_GPU_COMMANDS_COMPLETE;break;case GL_SYNC_FLAGS:v=0;break;
    case GL_OBJECT_TYPE:v=GL_SYNC_FENCE;break;default:fail(GL_INVALID_ENUM);return;}
    if(length)*length=cap?1:0;if(cap)*values=v;
}
static void APIENTRY dFinish(){
    // EnqueueSetEvent flushes the outstanding queue and signals on completion
    // or device removal. Retain the query implementation on older runtimes.
    if(!c->finishChecked138){
        c->finishChecked138=true;
        if(SUCCEEDED(c->dev.As(&c->finishQueue138)))
            c->finishEvent138=CreateEventW(nullptr,FALSE,FALSE,nullptr);
    }
    if(c->finishEvent138){
        if(SUCCEEDED(c->finishQueue138->EnqueueSetEvent(c->finishEvent138))){
            auto& mutex=c->group->mutex;
            HANDLE event=c->finishEvent138;
            ReleaseSRWLockExclusive(&mutex);
            DWORD result=WaitForSingleObject(event,15000);
            AcquireSRWLockExclusive(&mutex);
            if(result!=WAIT_OBJECT_0){
                // Never allow a late signal to satisfy a subsequent finish.
                CloseHandle(event);c->finishEvent138=nullptr;
                fail();return;
            }
            if(!valid(c->dev->GetDeviceRemovedReason()))return;
#ifdef GL32_TIMING138
            ++c->time138.events;
#endif
            return;
        }
        CloseHandle(c->finishEvent138);c->finishEvent138=nullptr;
        if(!valid(c->dev->GetDeviceRemovedReason()))return;
    }
    auto s=dFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);if(!s)return;
    auto r=dClientWaitSync(s,GL_SYNC_FLUSH_COMMANDS_BIT,15000000000ull);
    if(r==GL_TIMEOUT_EXPIRED||r==GL_WAIT_FAILED)fail();dDeleteSync(s);
}
}
