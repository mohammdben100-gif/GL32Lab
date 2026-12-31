#pragma once
// guard protects the binding table and the set of logically dead handles.
// Keep the producer RC alive while a peer still has one of its textures bound.
static bool using68(const State& s,GLuint n){
    for(auto& binding:s.bound2D68)if(binding.second==n)return true;
    return false;
}
static bool peer68(const Shared* g,HGLRC skip,GLuint n){
    for(auto& p:states)if(!p.second->retired68&&p.first!=skip&&p.second->group.get()==g&&using68(*p.second,n))return true;
    return false;
}
static bool pending68(const Shared* g,HGLRC owner){
    for(auto& entry:g->deleted68)if(entry.second==owner)return true;
    return false;
}
static void collect68(State& s){
    auto& g=*s.group;
    for(auto it=g.deleted68.begin();it!=g.deleted68.end();){
        auto owner=it->second;GLuint name=it->first;
        if(peer68(&g,owner,name)){++it;continue;}
        auto st=states.find(owner);
        if(st==states.end()){++it;continue;}
        auto& producer=*st->second;
        bool change=s.rc!=owner;
        if(change&&!producer.retired68){++it;continue;}
        auto d=change?REAL(wglGetCurrentDC)():nullptr;
        if(change&&!REAL(wglMakeCurrent)(producer.surface68.home,owner)){++it;continue;}
        REAL(glDeleteTextures)(1,&name);
        it=g.deleted68.erase(it);
        if(change&&!REAL(wglMakeCurrent)(d,s.rc)){current=nullptr;return;}
        if(change&&producer.retired68&&!pending68(&g,owner)&&REAL(wglDeleteContext)(owner)){
            labProfiles.erase(owner);groups.erase(owner);states.erase(st);
        }
    }
}
static bool bind68(GLenum target,GLuint id){
    if(!current||!current->surface68.enabled||target!=GL_TEXTURE_2D)return false;
    auto& s=*current;GLint unit=GL_TEXTURE0;
    REAL(glGetIntegerv)(GL_ACTIVE_TEXTURE,&unit);
    Lock lock(guard);
    if(id&&s.group->deleted68.count(id)){s.err(GL_INVALID_OPERATION);return true;}
    REAL(glBindTexture)(target,id);
    GLint bound=0;REAL(glGetIntegerv)(GL_TEXTURE_BINDING_2D,&bound);
    s.bound2D68[unit]=GLuint(bound);
    if(!s.group->deleted68.empty())collect68(s);
    return true;
}
static bool delete68(GLsizei count,const GLuint* ids){
    if(!current||!current->surface68.enabled||count<=0||!ids)return false;
    auto& s=*current;Lock lock(guard);
    for(GLsizei i=0;i<count;i++){
        auto n=ids[i];if(!n||s.group->deleted68.count(n))continue;
        if(!peer68(s.group.get(),s.rc,n)){
            REAL(glDeleteTextures)(1,&n);
            for(auto& b:s.bound2D68)if(b.second==n)b.second=0;
            continue;
        }
        auto active=(PFNGLACTIVETEXTUREPROC)raw("glActiveTexture");
        GLint saved=GL_TEXTURE0;REAL(glGetIntegerv)(GL_ACTIVE_TEXTURE,&saved);
        for(auto& b:s.bound2D68)if(b.second==n){
            if(active)active(b.first);
            REAL(glBindTexture)(GL_TEXTURE_2D,0);b.second=0;
        }
        if(active)active(saved);
        s.group->deleted68[n]=s.rc;
    }
    return true;
}
extern "C" GLboolean APIENTRY hook_glIsTexture(GLuint id){
    if(current&&current->surface68.enabled){
        Lock lock(guard);if(current->group->deleted68.count(id))return GL_FALSE;
    }
    return REAL(glIsTexture)(id);
}
extern "C" HDC WINAPI hook_wglGetCurrentDC(){
    if(current&&current->surface68.enabled)return current->surface68.logical;
    return REAL(wglGetCurrentDC)();
}
static BOOL WINAPI invokeSwapBuffers127(HDC d);
extern "C" BOOL WINAPI hook_wglSwapBuffers(HDC d){
    auto value=invokeSwapBuffers127(d);
    if(traceOn65)trace65("wgl-result","wglSwapBuffers",int(value),value?0:int(GetLastError()));
    return value;
}
static BOOL WINAPI invokeSwapBuffers127(HDC d){
    using Swap=BOOL(WINAPI*)(HDC);
    auto swap=reinterpret_cast<Swap>(glSlots[id_wglSwapBuffers]?glSlots[id_wglSwapBuffers]:warm(id_wglSwapBuffers));
    if(!current||!current->surface68.enabled)return swap(d);
    auto& a=current->surface68;
    if(d!=a.logical||WindowFromDC(d)==a.origin)return swap(d);
    auto& img=a.saved[WindowFromDC(d)];
    if(!img.resize(d)||!pixels68(img,false,false))return FALSE;
    HGLRC present=REAL(wglCreateContext)(d);if(!present)return FALSE;
    bool ok=!!REAL(wglMakeCurrent)(d,present);
    if(ok)ok=pixels68(img,true,false)&&swap(d);
    if(!REAL(wglMakeCurrent)(a.home,current->rc)){current=nullptr;ok=false;}
    return REAL(wglDeleteContext)(present)&&ok;
}
