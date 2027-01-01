#pragma once
namespace gpu {
static Program* prog(U id,bool linked=true){
    auto it=c->programs.find(id);
    if(it==c->programs.end()){fail(c->shaders.count(id)?GL_INVALID_OPERATION:GL_INVALID_VALUE);return nullptr;}
    auto& p=it->second;if(linked&&!p.linked){fail();return nullptr;}return &p;
}
static Shader* shader(U id){
    auto it=c->shaders.find(id);
    if(it==c->shaders.end()){fail(c->programs.count(id)?GL_INVALID_OPERATION:GL_INVALID_VALUE);return nullptr;}
    return &it->second;
}
static I textLength170(const string& s){return s.empty()?0:I(s.size()+1);}
static U APIENTRY dCreateShader(E type){
    if(type!=GL_VERTEX_SHADER&&type!=GL_FRAGMENT_SHADER&&type!=GL_GEOMETRY_SHADER){fail(GL_INVALID_ENUM);return 0;}
    U id=c->id++;c->shaders[id].type=type;return id;
}
static void APIENTRY dShaderSource(U id,I count,const char*const* src,const I* len){
    auto sh=shader(id);if(!sh||!seq(count))return;
    string text;for(int j=0;j<count;++j){
        if(!src||!src[j]){fail(GL_INVALID_VALUE);return;}
        auto size=len&&len[j]>=0?size_t(len[j]):strlen(src[j]);if(size>262144-text.size()){fail(GL_INVALID_VALUE);return;}
        text.append(src[j],size);
    }
    sh->src=std::move(text);sh->compiled=false;
}
static void APIENTRY dCompileShader(U id){
    auto sh=shader(id);if(!sh)return;
    string key;
    if(sh->src.size()<=32768){
        key=std::to_string(sh->type)+"\n"+sh->src;
        auto hit=c->translated.find(key);
        if(hit!=c->translated.end()){
            const bool deleted=sh->deleted;
            *sh=hit->second;sh->deleted=deleted;
            return;
        }
    }
    if(!parse(*sh))return;
    // Construct only the adjacent stage interfaces. Compile the requested stage now,
    // cache its bytecode and rebuild the linked interface if locations change.
    U v=0,f=~0u;while(c->shaders.count(f))--f;
    auto& vs=c->shaders[v];auto& fs=c->shaders[f];
    vs.type=GL_VERTEX_SHADER;fs.type=GL_FRAGMENT_SHADER;vs.compiled=fs.compiled=true;
    vs.out=sh->in;fs.out.push_back({"vec4","lab_result"});vs.flat=fs.flat=sh->flat;
    vs.outputBlocks=sh->inputBlocks;
    Program p;p.stages[GL_VERTEX_SHADER]=v;p.stages[GL_FRAGMENT_SHADER]=f;p.stages[sh->type]=id;
    sh->compiled=link(p,sh->type);if(!sh->compiled)sh->log=p.log;
    c->shaders.erase(v);c->shaders.erase(f);
    if(sh->compiled&&!key.empty()){
        size_t cost=key.size()+sh->src.size()+sh->body.size()+sh->helpers.size()+sizeof(Shader);
        if(cost<=131072){
            if(c->translated.size()>=48||c->translatedBytes+cost>2*1024*1024){
                c->translated.clear();c->translatedBytes=0;
            }
            c->translated.emplace(std::move(key),*sh);
            c->translatedBytes+=cost;
        }
    }
}
static void APIENTRY dGetShaderiv(U id,E name,I* v){auto s=shader(id);if(!s)return;switch(name){
    case GL_SHADER_TYPE:*v=s->type;break;case GL_COMPILE_STATUS:*v=s->compiled;if(traceOn65)trace65("gl-value","GL_COMPILE_STATUS",int(id),int(*v));break;
    case GL_INFO_LOG_LENGTH:*v=textLength170(s->log);break;case GL_SHADER_SOURCE_LENGTH:*v=textLength170(s->src);break;
    case GL_DELETE_STATUS:*v=s->deleted;break;default:fail(GL_INVALID_ENUM);}}
static void APIENTRY dGetShaderInfoLog(U id,I n,I* len,char* dst){if(auto s=shader(id))textOut(s->log,n,len,dst);}
static void APIENTRY dGetShaderSource(U id,I n,I* len,char* dst){if(auto s=shader(id))textOut(s->src,n,len,dst);}
static U APIENTRY dCreateProgram(){U id=c->id++;c->programs[id];return id;}
static void APIENTRY dAttachShader(U id,U s){
    auto p=prog(id,false);auto sh=shader(s);if(!p||!sh)return;
    if(p->stages.count(sh->type)){fail();return;}p->stages[sh->type]=s;
}
static void APIENTRY dDeleteShader(U id){
    if(!id)return;
    auto sh=shader(id);if(!sh)return;sh->deleted=true;
    for(auto& [k,p]:c->programs)for(auto& a:p.stages)if(a.second==id)return;
    c->shaders.erase(id);
}
static void APIENTRY dDeleteProgram(U id){
    if(!id)return;
    auto p=prog(id,false);if(!p)return;
    for(auto k:c->group->members)if(k->program==id){p->deleted=true;return;}
    auto stages=p->stages;c->programs.erase(id);
    for(auto& [k,s]:stages)if(c->shaders[s].deleted)dDeleteShader(s);
}
static void APIENTRY dBindAttribLocation(U id,U slot,const char* name){
    if(!name||!strncmp(name,"gl_",3)){fail(GL_INVALID_OPERATION);return;}
    if(auto p=prog(id,false);p&&attrOK(slot))p->bindings[name]=slot;
}
static void APIENTRY dBindFragDataLocation(U id,U color,const char* name){
    if(!name||!strncmp(name,"gl_",3)){fail(GL_INVALID_OPERATION);return;}
    if(color>=8){fail(GL_INVALID_VALUE);return;}if(auto p=prog(id,false))p->colors[name]=color;
}
static I APIENTRY dGetFragDataLocation(U id,const char* name){
    auto p=prog(id);
    if(!p||!name||!strncmp(name,"gl_",3))return -1;
    auto i=p->locations.find(name);
    if(i==p->locations.end())i=p->locations.find(string(name)+"[0]");
    return i==p->locations.end()?-1:I(i->second);
}
static void APIENTRY dLinkProgram(U id){
    if(auto p=prog(id,false)){if(c->program==id){fail();return;}link(*p);}
}
static void APIENTRY dGetProgramInfoLog(U id,I n,I* len,char* dst){if(auto p=prog(id,false))textOut(p->log,n,len,dst);}
static void APIENTRY dGetProgramiv(U id,E name,I* v){
    auto p=prog(id,false);if(!p)return;
    switch(name){
    case GL_VALIDATE_STATUS:*v=p->validated;break;
    case GL_DELETE_STATUS:*v=p->deleted;break;
    case GL_ATTACHED_SHADERS:*v=p->stages.size();break;
    case GL_GEOMETRY_VERTICES_OUT:case GL_GEOMETRY_INPUT_TYPE:case GL_GEOMETRY_OUTPUT_TYPE:
        if(!p->maxEmit){fail();return;}
        *v=name==GL_GEOMETRY_VERTICES_OUT?U(p->maxEmit):name==GL_GEOMETRY_INPUT_TYPE?p->primitive:p->emitted;break;
    case GL_ACTIVE_ATTRIBUTE_MAX_LENGTH:*v=0;for(auto& a:p->attrs)*v=std::max(*v,I(a.name.size()+1));break;
    case GL_ACTIVE_UNIFORM_MAX_LENGTH:*v=0;for(auto& a:p->uniforms)*v=std::max(*v,I(a.active().size()+1));break;
    case GL_ACTIVE_UNIFORM_BLOCK_MAX_NAME_LENGTH:*v=0;for(auto& b:p->blocks)*v=std::max(*v,I(b.name.size()+1));break;
    case GL_LINK_STATUS:*v=p->linked;if(traceOn65)trace65("gl-value","GL_LINK_STATUS",int(id),int(*v));break;case GL_INFO_LOG_LENGTH:*v=textLength170(p->log);break;
    case GL_ACTIVE_UNIFORMS:*v=p->uniforms.size();break;case GL_ACTIVE_ATTRIBUTES:*v=p->attrs.size();break;
    case GL_ACTIVE_UNIFORM_BLOCKS:*v=p->blocks.size();break;
    case GL_TRANSFORM_FEEDBACK_VARYINGS:*v=I(p->linkedCapture.size());break;
    case GL_TRANSFORM_FEEDBACK_BUFFER_MODE:*v=p->streamMode;break;
    case GL_TRANSFORM_FEEDBACK_VARYING_MAX_LENGTH:*v=0;for(auto& field:p->linkedCapture)*v=std::max(*v,I(field.name.size()+1));break;
    default:fail(GL_INVALID_ENUM);}
}
static void APIENTRY dUseProgram(U id){
    if(c->feedback){fail();return;}
    auto p=id?prog(id):nullptr;if(id&&!p)return;
    if(id==c->program)return;
    U old=c->program;bool dispose=c->p&&c->p->deleted;
    c->program=id;c->p=p;c->dirty=c->params=true;
    if(dispose)dDeleteProgram(old);
}
static I APIENTRY dGetAttribLocation(U id,const char* name){
    if(auto p=prog(id))for(auto& a:p->attrs)if(a.name==name)return a.slot;return -1;
}
static I APIENTRY dGetUniformLocation(U id,const char* name){
    if(!name)return -1;
    if(auto p=prog(id))for(auto& u:p->uniforms)if(u.block<0){
        if(u.name==name)return u.slot;
        if(u.length)for(I j=0;j<u.length;j++)if(u.name+"["+std::to_string(j)+"]"==name)return u.slot+j;
    }return -1;
}
static B APIENTRY dIsProgram(U id){return c->programs.count(id)!=0;}
static B APIENTRY dIsShader(U id){return c->shaders.count(id)!=0;}
static void APIENTRY dDetachShader(U id,U sid){
    auto p=prog(id,false);auto sh=shader(sid);if(!p||!sh)return;
    auto it=p->stages.find(sh->type);
    if(it==p->stages.end()||it->second!=sid){fail();return;}
    p->stages.erase(it);if(sh->deleted)dDeleteShader(sid);
}
static void APIENTRY dGetAttachedShaders(U id,I max,I* n,U* list){
    auto p=prog(id,false);if(!p||!seq(max))return;I count=0;
    for(auto& item:p->stages)if(count<max)list[count++]=item.second;
    if(n)*n=count;
}
static void APIENTRY dValidateProgram(U id){
    auto p=prog(id,false);if(!p)return;
    p->validated=p->linked&&p->vs&&p->ps;
    if(!p->linked)return;
    p->log.clear();
    E assigned[textureUnits68]{};
    for(auto& u:p->uniforms)if(textureSampler(u.type)||bufferSampler65(u.type)){
        for(int j=0;j<u.elements();++j){
            if(!u.units85.empty()&&u.units85[j]==std::array<int,3>{-1,-1,-1})continue;
            auto unit=p->values[u.slot+j][0];
            if(unit>=textureUnits68||(assigned[unit]&&assigned[unit]!=u.token)){
                p->validated=false;p->log="Invalid or conflicting sampler binding";return;
            }
            assigned[unit]=u.token;
        }
    }
}
static void APIENTRY dGetActiveAttrib(U id,U i,I cap,I* length,I* size,E* type,char* out){
    auto p=prog(id);if(!p||!seq(cap))return;
    if(i>=p->attrs.size()){fail(GL_INVALID_VALUE);return;}
    auto& a=p->attrs[i];if(size)*size=1;if(type)*type=utype(a.type);textOut(a.name,cap,length,out);
}
static void APIENTRY dGetActiveUniform(U id,U i,I cap,I* length,I* size,E* type,char* out){
    auto p=prog(id);if(!p||!seq(cap))return;
    if(i>=p->uniforms.size()){fail(GL_INVALID_VALUE);return;}
    auto& a=p->uniforms[i];if(size)*size=a.elements();if(type)*type=a.token;textOut(a.active(),cap,length,out);
}
static bool isSampler(const string& t){return textureSampler(t)||bufferSampler65(t);}
static E family(const string& t){
    if(isSampler(t)||t[0]=='i')return GL_INT;
    if(t[0]=='b')return GL_BOOL;
    if(t[0]=='u')return GL_UNSIGNED_INT;
    return GL_FLOAT;
}
static Uniform* atLocation(Program* p,I i){
    if(i>=0&&size_t(i)<p->values.offsets.size())for(auto& u:p->uniforms)if(u.block<0&&i>=u.slot&&i<u.slot+u.elements())return &u;
    return nullptr;
}
static void uniform(I location,int width,I n,const void* value,E kind=GL_UNSIGNED_INT,string matrix={},bool transpose=false){
    if(!seq(n))return;
    auto p=c->p;if(!p){fail();return;}if(location==-1||!n)return;
    auto found=atLocation(p,location);if(!found||!value){fail();return;}
    auto& u=*found;E type=family(u.type);
    if((!u.length&&n!=1)||u.width!=width||(type!=GL_BOOL&&kind!=type)||
       (matrix.empty()?u.type.find("mat")==0:u.type!=matrix)){fail();return;}
    int limit=std::min(n,u.slot+u.elements()-location);
    if(isSampler(u.type))for(int j=0;j<limit;j++){
        U unit;memcpy(&unit,(const BYTE*)value+size_t(j)*4,4);
        if(unit>=textureUnits68){fail(GL_INVALID_VALUE);return;}
    }
    for(int j=0;j<limit;j++){
        U bits[16]{};auto raw=(const BYTE*)value+size_t(j)*width*4;
        if(transpose&&!matrix.empty()){
            int cols=matrix[3]-'0',rows=matrix.back()-'0';
            for(int x=0;x<cols;x++)for(int y=0;y<rows;y++)memcpy(bits+x*rows+y,raw+(y*cols+x)*4,4);
        }else memcpy(bits,raw,width*4);
        if(type==GL_BOOL)for(int i=0;i<width;i++)bits[i]=kind==GL_FLOAT?(bits[i]&0x7fffffff)!=0:bits[i]!=0;
        if(memcmp(p->values[location+j],bits,width*4)){
            memcpy(p->values[location+j],bits,width*4);
            if(isSampler(u.type))c->dirty=true;else p->values.dirty=true;
        }
    }
}
template<class T>static void uniformRead(U id,I slot,T* data){
    auto p=prog(id);if(!p)return;auto found=atLocation(p,slot);if(!found){fail();return;}
    auto& u=*found;
    for(int j=0;j<u.width;j++){
        U raw=p->values[slot][j];F f;memcpy(&f,&raw,4);
        if(family(u.type)==GL_FLOAT){
            if constexpr(std::is_integral_v<T>)data[j]=T(std::clamp<double>(std::isnan(f)?0:std::round(f),std::numeric_limits<T>::lowest(),std::numeric_limits<T>::max()));
            else data[j]=f;
        }else if(family(u.type)==GL_INT)data[j]=T(I(raw));else data[j]=T(raw);
    }
}
static void APIENTRY dGetUniformuiv(U id,I slot,U* data){uniformRead(id,slot,data);}
static void APIENTRY dGetUniformiv(U id,I slot,I* data){uniformRead(id,slot,data);}
static void APIENTRY dGetUniformfv(U id,I slot,F* data){uniformRead(id,slot,data);}
static void uniformMatrix(I loc,I count,B transpose,const F* m,int cols,int rows,const char* type){
    uniform(loc,cols*rows,count,m,GL_FLOAT,type,transpose!=0);
}
static void APIENTRY dGetUniformIndices(U id,I count,const char*const* names,U* indices){
    auto p=prog(id);if(!p||!seq(count))return;
    for(I j=0;j<count;j++){
        indices[j]=GL_INVALID_INDEX;
        for(U i=0;i<p->uniforms.size();i++)if(p->uniforms[i].name==names[j]||p->uniforms[i].active()==names[j]){indices[j]=i;break;}
    }
}
static void APIENTRY dGetActiveUniformsiv(U id,I count,const U* indices,E name,I* values){
    auto p=prog(id);if(!p||!seq(count))return;
    // A bad index anywhere invalidates the entire query. Validate the
    // property even for an empty batch, before touching client storage.
    switch(name){
    case GL_UNIFORM_TYPE:case GL_UNIFORM_SIZE:case GL_UNIFORM_NAME_LENGTH:case GL_UNIFORM_BLOCK_INDEX:
    case GL_UNIFORM_OFFSET:case GL_UNIFORM_ARRAY_STRIDE:case GL_UNIFORM_MATRIX_STRIDE:case GL_UNIFORM_IS_ROW_MAJOR:break;
    default:fail(GL_INVALID_ENUM);return;
    }
    for(I i=0;i<count;i++)if(indices[i]>=p->uniforms.size()){fail(GL_INVALID_VALUE);return;}
    for(I i=0;i<count;i++){
        auto& u=p->uniforms[indices[i]];
        switch(name){
        case GL_UNIFORM_TYPE:values[i]=u.token;break;
        case GL_UNIFORM_SIZE:values[i]=u.elements();break;
        case GL_UNIFORM_NAME_LENGTH:values[i]=u.active().size()+1;break;
        case GL_UNIFORM_BLOCK_INDEX:values[i]=u.block;break;
        case GL_UNIFORM_OFFSET:values[i]=u.block<0?-1:u.slot;break;
        case GL_UNIFORM_ARRAY_STRIDE:values[i]=u.block<0?-1:!u.length?0:matrixType(u.type)?16*((u.row?u.type.back():u.type[3])-'0'):16;break;
        case GL_UNIFORM_MATRIX_STRIDE:values[i]=u.block<0?-1:matrixType(u.type)?16:0;break;
        case GL_UNIFORM_IS_ROW_MAJOR:values[i]=u.block>=0&&matrixType(u.type)&&u.row;break;}
    }
}
static void APIENTRY dGetActiveUniformName(U id,U idx,I n,I* len,char* out){
    auto p=prog(id);if(!p)return;if(idx>=p->uniforms.size()){fail(GL_INVALID_VALUE);return;}
    textOut(p->uniforms[idx].active(),n,len,out);
}
static U APIENTRY dGetUniformBlockIndex(U id,const char* name){
    if(auto p=prog(id))for(U i=0;i<p->blocks.size();i++)if(p->blocks[i].name==name)return i;return GL_INVALID_INDEX;
}
static Program* block(U id,U i){
    auto p=prog(id);if(!p)return nullptr;if(i>=p->blocks.size()){fail(GL_INVALID_VALUE);return nullptr;}return p;
}
static void APIENTRY dGetActiveUniformBlockiv(U id,U i,E name,I* ret){
    if(auto p=block(id,i))switch(name){
    case GL_UNIFORM_BLOCK_DATA_SIZE:*ret=p->blocks[i].size140;break;
    case GL_UNIFORM_BLOCK_NAME_LENGTH:*ret=p->blocks[i].name.size()+1;break;
    case GL_UNIFORM_BLOCK_BINDING:*ret=p->blocks[i].binding;break;
    case GL_UNIFORM_BLOCK_ACTIVE_UNIFORMS:*ret=p->blocks[i].fields.size();break;
    case GL_UNIFORM_BLOCK_ACTIVE_UNIFORM_INDICES:for(U j=0;j<p->uniforms.size();j++)if(p->uniforms[j].block==I(i))*ret++=j;break;
    case GL_UNIFORM_BLOCK_REFERENCED_BY_VERTEX_SHADER:*ret=p->blocks[i].stages[0];break;
    case GL_UNIFORM_BLOCK_REFERENCED_BY_FRAGMENT_SHADER:*ret=p->blocks[i].stages[1];break;
    case GL_UNIFORM_BLOCK_REFERENCED_BY_GEOMETRY_SHADER:*ret=p->blocks[i].stages[2];break;
    default:fail(GL_INVALID_ENUM);}
}
static void APIENTRY dGetActiveUniformBlockName(U id,U i,I n,I* len,char* out){if(auto p=block(id,i))textOut(p->blocks[i].name,n,len,out);}
static void APIENTRY dUniformBlockBinding(U id,U i,U slot){
    if(slot>=36){fail(GL_INVALID_VALUE);return;}
    if(auto p=block(id,i)){p->blocks[i].binding=slot;c->dirty=true;}
}
static void APIENTRY dTransformFeedbackVaryings(U id,I n,const char*const* names,E mode){
    auto p=prog(id,false);if(!p)return;
    if(mode!=GL_INTERLEAVED_ATTRIBS&&mode!=GL_SEPARATE_ATTRIBS){fail(GL_INVALID_ENUM);return;}
    if(n<0||(mode==GL_SEPARATE_ATTRIBS&&U(n)>maxSlots66)){fail(GL_INVALID_VALUE);return;}
    if(n&&!names){fail(GL_INVALID_VALUE);return;}
    vector<string> fields;
    for(I i=0;i<n;++i){if(!names[i]){fail(GL_INVALID_VALUE);return;}fields.emplace_back(names[i]);}
    p->capture=std::move(fields);p->nextMode=mode;
}
static void APIENTRY dGetTransformFeedbackVarying(U id,U i,I cap,I* len,I* size,E* type,char* out){
    auto p=prog(id);if(!p)return;
    if(i>=p->linkedCapture.size()||cap<0){fail(GL_INVALID_VALUE);return;}
    auto& field=p->linkedCapture[i];
    textOut(field.name,cap,len,out);if(size)*size=I(field.size);if(type)*type=field.type;
}
// Legacy FL10 copies can permute 16-byte groups when a long stream-output
// region starts four bytes into a cache line. Keep both ends identically
// aligned and copy edge fragments separately, without touching neighbours.
static void copyFeedbackRange(Buf* dst,U to,Buf* src,U from,U bytes){
    auto part=[&](U n){
        D3D11_BOX box={from,0,0,from+n,1,1};
        c->io->CopySubresourceRegion(dst,0,to,0,0,src,0,&box);
        ++c->stat.copies;from+=n;to+=n;bytes-=n;
    };
    if(bytes>64&&(from&63))part(64-(from&63));
    if(bytes>64&&(bytes&63))part(bytes&~63u);
    if(bytes)part(bytes);
}
static void APIENTRY dBeginTransformFeedback(E mode){
    if(mode!=GL_TRIANGLES&&mode!=GL_POINTS&&mode!=GL_LINES){fail(GL_INVALID_ENUM);return;}
    if(c->feedback||!c->p){fail();return;}
    U variant=c->p->maxEmit?2u:mode==GL_POINTS?0u:mode==GL_LINES?1u:2u;
    auto& stage=c->p->captureStages[variant];
    if(!stage.stream){fail();return;}
    U slots=c->p->streamMode==GL_SEPARATE_ATTRIBS?U(c->p->linkedCapture.size()):1u;
    if(!slots||slots>maxSlots66){fail();return;}
    Buf* targets[maxSlots66]{};U offsets[maxSlots66]{};
    Ptr<Buf> ranges[maxSlots66];
    // A triangle-list pass-through geometry shader emits three vertices per
    // primitive. Write directly at the requested offset when the byte count
    // is deterministic, avoiding both copies and a temporary allocation.
    c->streamStride66=0;c->streamUsed66=0;c->streamVertices66=0;
    if(!c->p->maxEmit&&slots==1&&c->p->linkedCapture.size()>1)
        for(auto& x:c->p->linkedCapture)c->streamStride66+=4*x.width;
    // Validate all destinations before binding any of them. Use temporary
    // GPU buffers for bounded subranges and aliasing slots on one resource.
    for(U i=0;i<slots;++i){
        auto& s=c->so[i];auto it=c->buffers.find(s.id);
        if(!s.id||it==c->buffers.end()){fail();return;}
        auto& b=it->second;
        if(b.mapped||s.start>b.bytes||
           (s.range&&s.len>b.bytes-s.start)){fail();return;}
        if(!bufferRole134(b,s.id,D3D11_BIND_STREAM_OUTPUT))return;
        bool alias=false;
        for(U j=0;j<slots;++j)if(i!=j&&c->so[j].id==s.id)alias=true;
        if(alias||(!c->streamStride66&&(!stage.splitStream[0]||c->p->maxEmit)&&s.range&&s.len<b.bytes-s.start)){
            // Match the low address bits for copies on the legacy Intel GPU.
            // Its driver corrupts larger SO copies shifted by four bytes.
            offsets[i]=s.start&63u;
            ranges[i]=makeBuffer(s.range?s.len+offsets[i]:b.bytes,D3D11_BIND_STREAM_OUTPUT);
            if(!ranges[i])return;
            targets[i]=ranges[i].Get();
        }else{targets[i]=b.mem.Get();offsets[i]=s.start;}
    }
    for(U i=0;i<slots;++i)if(ranges[i]){
        auto& s=c->so[i];auto& b=c->buffers.at(s.id);
        copyFeedbackRange(targets[i],offsets[i],b.mem.Get(),s.start,s.range?s.len:b.bytes);
        c->streamRange[i]=std::move(ranges[i]);
    }
    for(U i=0;i<slots;++i)c->streamStarts[i]=offsets[i];
    c->streamStarted=false;c->pointOffset89=0;c->pendingPoint89=false;
    if(!stage.splitStream[0])c->io->SOSetTargets(slots,targets,offsets);
    c->feedbackMode68=mode;c->captureSlot68=variant;
    c->activeSlots=slots;c->feedback=true;c->dirty=true;
}
static void APIENTRY dEndTransformFeedback(){
    if(!c->feedback){fail();return;}
    c->io->SOSetTargets(0,nullptr,nullptr);c->feedback=false;c->dirty=true;
    for(U i=0;i<c->activeSlots;++i)if(c->streamRange[i]){
        auto it=c->buffers.find(c->so[i].id);
        if(it!=c->buffers.end()){
            auto& s=c->so[i];U pad=c->streamStarts[i];
            copyFeedbackRange(it->second.mem.Get(),s.start,c->streamRange[i].Get(),pad,s.range?s.len:it->second.bytes);
        }else fail();
        c->streamRange[i].Reset();
    }
    for(U i=0;i<c->activeSlots;++i){
        auto& s=c->so[i];auto it=c->buffers.find(s.id);
        if(it!=c->buffers.end())changedRange131(it->second,s.start,s.range?s.len:it->second.bytes);
    }
    c->activeSlots=0;c->streamStride66=0;c->streamUsed66=0;c->pendingPoint89=false;
}
}
