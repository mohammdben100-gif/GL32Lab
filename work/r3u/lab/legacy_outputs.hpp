#pragma once
// A program's requested output bindings apply to its next link. A shader
// can be shared by programs with entirely different output locations.
static bool programOK(State* s,GLuint id){
    if(s->isProgram(id))return true;
    s->err(s->isShader(id)?GL_INVALID_OPERATION:GL_INVALID_VALUE);return false;
}
static void APIENTRY bindOutput(GLuint program,GLuint color,const char* name){
    auto s=current;if(!s||!programOK(s,program))return;
    if(color>=GLuint(s->maxDraw)){s->err(GL_INVALID_VALUE);return;}
    if(!name||!strncmp(name,"gl_",3)){s->err(GL_INVALID_OPERATION);return;}
    Lock lock(s->group->lock);s->group->outputs[program].requested[name]=color;
}
static GLint APIENTRY outputLocation(GLuint program,const char* name){
    auto s=current;if(!s||!programOK(s,program))return -1;
    GLint good=0;s->programFn(program,GL_LINK_STATUS,&good);
    if(!good){s->err(GL_INVALID_OPERATION);return -1;}
    if(!name||!strncmp(name,"gl_",3))return -1;
    Lock lock(s->group->lock);
    auto hit=s->group->outputs.find(program);
    if(hit==s->group->outputs.end())return -1;
    auto& slots=hit->second.linked;auto f=slots.find(name);
    return f==slots.end()?-1:f->second;
}
static void APIENTRY linkOutputs(GLuint program){
    if(traceOn65)trace65("program","link",program);
    auto s=current;if(!s||!programOK(s,program))return;
    auto& secondary=s->ex.secondary;
    if(secondary.count(program)){if(secondary[program].id)s->deleteProgram(secondary[program].id);secondary.erase(program);}
    auto& g=*s->group;
    Lock lock(g.lock);
    if(g.shaders.empty()){auto p=g.outputs.find(program);if(p!=g.outputs.end())p->second.linked.clear();s->linkFn(program);return;}
    GLint count=0;s->programFn(program,GL_ATTACHED_SHADERS,&count);
    std::vector<GLuint> list(count);
    if(count)s->attachedFn(program,count,nullptr,list.data());
    auto& state=g.outputs[program];state.linked.clear();
    s->ex.slots.erase(program);s->ex.programs.erase(program);
    glsl::Meta64 linked64;
    if(s->ex.pending.count(program))linked64=s->ex.pending.at(program);
    std::vector<bool> used(s->maxDraw);
    bool conflict=false;
    for(auto sh:list){
        auto hit=g.shaders.find(sh);if(hit==g.shaders.end())continue;
        for(auto& x:hit->second.meta.inputs)((PFNGLBINDATTRIBLOCATIONPROC)raw("glBindAttribLocation"))(program,x.second,x.first.c_str());
        for(auto& x:hit->second.meta.outputs)state.requested[x.first]=x.second;
        for(auto& name:hit->second.outputs){
            auto binding=state.requested.find(name);
            if(binding==state.requested.end()||state.linked.count(name))continue;
            auto i=binding->second;
            if(i>=used.size()||used[i]){conflict=true;continue;}
            used[i]=true;state.linked[name]=GLint(i);
        }
    }
    std::vector<std::pair<GLuint,GLuint>> replacements;
    auto create=(PFNGLCREATEPROGRAMPROC)raw("glCreateProgram");
    auto attach=(PFNGLATTACHSHADERPROC)raw("glAttachShader");
    GLuint holder=0;
    for(auto sh:list){
        auto hit=g.shaders.find(sh);if(hit==g.shaders.end()||hit->second.outputs.empty())continue;
        auto& info=hit->second;
        std::vector<GLint> slots;
        bool remap=false;
        for(auto& name:info.outputs){
            if(!state.linked.count(name)){
                auto it=std::find(used.begin(),used.end(),false);
                if(it==used.end()){conflict=true;break;}
                *it=true;state.linked[name]=GLint(it-used.begin());
            }
            int index=state.linked.at(name);if(index!=int(slots.size()))remap=true;
            slots.push_back(index);
        }
        if(!remap&&!conflict)continue;
        GLint compiled=0;s->getShaderiv(sh,GL_COMPILE_STATUS,&compiled);if(!compiled)continue;
        // Recompile a private variant only when a link actually changes a slot.
        // Hold the original alive even when the application has flagged it for deletion.
        std::string text;
        if(conflict)text="#version 110\n#error GL32Lab_conflicting_outputs\n";
        else {
            size_t at=0,found;
            const std::string prefix="gl_FragData[";
            while((found=info.lowered.find(prefix,at))!=std::string::npos){
                auto begin=found+prefix.size();
                auto end=info.lowered.find(']',begin);
                unsigned index=unsigned(strtoul(info.lowered.c_str()+begin,nullptr,10));
                if(end==std::string::npos||index>=slots.size()){conflict=true;break;}
                text.append(info.lowered,at,begin-at);text+=std::to_string(slots[index]);at=end;
            }
            text.append(info.lowered,at,std::string::npos);
        }
        if(!holder)holder=create();
        if(!holder)break;
        auto copy=s->createShader(GL_FRAGMENT_SHADER);
        if(!copy)break;
        auto src=text.c_str();s->shaderSource(copy,1,&src,nullptr);s->compileFn(copy);
        attach(holder,sh);s->detachShader(program,sh);attach(program,copy);
        replacements.emplace_back(sh,copy);
    }
    bool geometry=false;
    for(auto id:list)geometry|=g.geometry.count(id)!=0;
    if(geometry){
      linked64.geometry=true;
      for(auto id:list){
        if(g.geometry.count(id))continue;
        GLint type=0;s->getShaderiv(id,GL_SHADER_TYPE,&type);if(type!=GL_VERTEX_SHADER)continue;
        auto it=g.shaders.find(id);if(it==g.shaders.end())continue;
        auto source=it->second.lowered;auto at=source.find("void main");
        if(at==std::string::npos)continue;
        source.replace(at,9,"void g32lab_vertex");
        source+="\nvoid g32lab_geometry();\nvoid main(){g32lab_vertex();g32lab_geometry();}\n";
        if(!holder)holder=create();auto copy=s->createShader(GL_VERTEX_SHADER);
        if(!holder||!copy){s->err(GL_OUT_OF_MEMORY);break;}
        const char* code=source.c_str();s->shaderSource(copy,1,&code,nullptr);s->compileFn(copy);
        attach(holder,id);s->detachShader(program,id);attach(program,copy);replacements.emplace_back(id,copy);
      }
    }
    s->linkFn(program);
    for(auto pair:replacements){
        s->detachShader(program,pair.second);s->deleteShader(pair.second);
        attach(program,pair.first);
    }
    if(holder)s->deleteProgram(holder);
    GLint linked=0;s->programFn(program,GL_LINK_STATUS,&linked);
    if(!linked)state.linked.clear();
    if(linked&&!geometry&&state.linked.size()==2){
        Extra64::Variant alt;
        for(auto id:list){
            auto it=g.shaders.find(id);if(it==g.shaders.end())continue;
            GLint type=0;s->getShaderiv(id,GL_SHADER_TYPE,&type);
            if(type==GL_VERTEX_SHADER)alt.vertex=it->second.lowered;
            if(type==GL_FRAGMENT_SHADER){
              auto& info=it->second;
              if(info.outputs.size()==2&&state.linked[info.outputs[1]]==1)alt.source=info.lowered;
            }
        }
        if(!alt.vertex.empty()&&!alt.source.empty())secondary.emplace(program,std::move(alt));
    }
    if(linked)for(auto sh:list){
        auto it=g.shaders.find(sh);if(it==g.shaders.end())continue;
        auto loc=(PFNGLGETUNIFORMLOCATIONPROC)raw("glGetUniformLocation");
        if(it->second.meta.usesID)
            linked64.vertexSlot=((PFNGLGETATTRIBLOCATIONPROC)raw("glGetAttribLocation"))(program,"g32lab_vertex_index");
        for(auto& pair:it->second.meta.copies){
            auto copy=pair.second;
            copy.location=((PFNGLGETATTRIBLOCATIONPROC)raw("glGetAttribLocation"))(program,copy.input.c_str());
            if(copy.location<s->count)linked64.copies[pair.first]=copy;
        }
        for(auto block:it->second.meta.blocks){
            auto prev=std::find_if(linked64.blocks.begin(),linked64.blocks.end(),[&](auto& v){return v.name==block.name;});
            if(prev!=linked64.blocks.end()){prev->vs|=block.vs;prev->fs|=block.fs;continue;}
            GLint n=0;s->programFn(program,GL_ACTIVE_UNIFORMS,&n);
            for(auto& f:block.fields){
                f.location=loc(program,f.name.c_str());if(f.location<0)continue;
                for(GLint k=0;k<n;k++){
                    char buf[1024]{};GLint sz=0;GLenum type=0;
                    ((PFNGLGETACTIVEUNIFORMPROC)raw("glGetActiveUniform"))(program,k,1024,nullptr,&sz,&type,buf);
                    if(f.matches(buf)){block.active.push_back(k);break;}
                }
            }
            if(!block.active.empty())linked64.blocks.push_back(block);
        }
        for(auto& x:it->second.meta.samplers){
            GLint a=loc(program,x.first.c_str()),b=loc(program,("g32lab_s_"+x.first).c_str());
            auto& fm=it->second.meta.integerSampler;
            if(a>=0&&b>=0)s->ex.slots[program].push_back({a,b,x.second,fm.count(x.first)?fm.at(x.first):0});
        }
    }
    if(linked&&(linked64.vertexSlot>=0||linked64.geometry||!linked64.capture.empty()||!linked64.blocks.empty()))s->ex.programs[program]=std::move(linked64);
}
