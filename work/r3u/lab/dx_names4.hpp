#pragma once
namespace gpu {
static U APIENTRY dGenLists(I n){
    if(!seq(n)||n==0)return 0;auto& d=c->compat;
    if(n>1048576||d.next>~0u-U(n)){fail(GL_OUT_OF_MEMORY);return 0;}
    U start=d.next;d.next+=n;return start;
}
static void APIENTRY dNewList(U id,E mode){
    auto& d=c->compat;if(!id){fail(GL_INVALID_VALUE);return;}if(d.writing||!outside()){fail();return;}
    if(mode!=GL_COMPILE&&mode!=GL_COMPILE_AND_EXECUTE){fail(GL_INVALID_ENUM);return;}
    d.writing=id;d.execute=mode==GL_COMPILE_AND_EXECUTE;d.pending.clear();
    if(id>=d.next&&id!=~0u)d.next=id+1;
}
static void APIENTRY dEndList(){
    auto& d=c->compat;if(!d.writing||!outside()){fail();return;}
    d.lists[d.writing]=std::move(d.pending);d.writing=0;d.execute=false;
}
static void APIENTRY dCallList(U id){
    if(record4([id](){dCallList(id);}))return;
    auto& d=c->compat;auto it=d.lists.find(id);if(it==d.lists.end())return;
    if(d.nesting>=32){fail(GL_STACK_OVERFLOW);return;}++d.nesting;
    for(auto& op:it->second)op();--d.nesting;
}
static void APIENTRY dListBase(U id){c->compat.base=id;}
static void APIENTRY dCallLists(I count,E type,const void* ptr){
    if(!seq(count))return;int n=typeBytes4(type);
    if(!n||type==GL_DOUBLE){fail(GL_INVALID_ENUM);return;}
    if(count&&!ptr){fail(GL_INVALID_VALUE);return;}
    for(int i=0;i<count;i++){
        const BYTE* b=(const BYTE*)ptr+size_t(i)*n;U index=0;
        if(type==GL_FLOAT){F x;memcpy(&x,b,4);if(!std::isfinite(x)||x<0||x>4294967040.f){fail(GL_INVALID_VALUE);return;}index=U(x);}
        else{memcpy(&index,b,n);if(type==GL_BYTE)index=U(GLbyte(index));else if(type==GL_SHORT)index=U(GLshort(index));}
        dCallList(c->compat.base+index);
    }
}
static B APIENTRY dIsList(U id){return c->compat.lists.count(id)!=0;}
static void APIENTRY dDeleteLists(U first,I count){
    if(!seq(count))return;auto& lists=c->compat.lists;
    auto it=lists.lower_bound(first);while(it!=lists.end()&&uint64_t(it->first)<uint64_t(first)+U(count))it=lists.erase(it);
}
static void APIENTRY dSelectBuffer(I n,U* ptr){
    auto& q=c->compat.capture;if(!seq(n))return;if(q.mode==GL_SELECT){fail();return;}
    q.selectN=n;q.select=ptr;
}
static void APIENTRY dFeedbackBuffer(I n,E type,F* ptr){
    auto& q=c->compat.capture;if(!seq(n))return;if(q.mode==GL_FEEDBACK){fail();return;}
    if(type<GL_2D||type>GL_4D_COLOR_TEXTURE){fail(GL_INVALID_ENUM);return;}
    q.feedN=n;q.type=type;q.feedback=ptr;
}
static I APIENTRY dRenderMode(E mode){
    if(!outside())return 0;auto& q=c->compat.capture;
    if(mode!=GL_RENDER&&mode!=GL_SELECT&&mode!=GL_FEEDBACK){fail(GL_INVALID_ENUM);return 0;}
    if((mode==GL_SELECT&&!q.select)||(mode==GL_FEEDBACK&&!q.feedback)){fail();return 0;}
    I old=q.overflow?-1:q.mode==GL_SELECT?q.hits:q.mode==GL_FEEDBACK?q.n:0;
    q.limit=mode==GL_SELECT?q.selectN:q.feedN;q.mode=mode;q.n=q.hits=0;q.names.clear();q.overflow=false;return old;
}
static void APIENTRY dInitNames(){c->compat.capture.names.clear();}
static void APIENTRY dPushName(U name){auto& a=c->compat.capture.names;if(a.size()>=64){fail(GL_STACK_OVERFLOW);return;}a.push_back(name);}
static void APIENTRY dPopName(){auto& a=c->compat.capture.names;if(a.empty()){fail(GL_STACK_UNDERFLOW);return;}a.pop_back();}
static void APIENTRY dLoadName(U name){auto& a=c->compat.capture.names;if(a.empty()){fail();return;}a.back()=name;}
static void token4(F v){
    auto& q=c->compat.capture;if(q.n<q.limit)q.feedback[q.n++]=v;else q.overflow=true;
}
static void APIENTRY dPassThrough(F v){if(c->compat.capture.mode==GL_FEEDBACK){token4(GL_PASS_THROUGH_TOKEN);token4(v);}}
static void capture4(){
    auto& q=c->compat.capture;auto& f=c->fixed;
    int step=f.primitive==GL_POINTS?1:f.primitive==GL_LINES?2:f.primitive==GL_TRIANGLES?3:f.primitive==GL_QUADS?4:0;
    if(!step){fail();return;}Four window[4];F zlo=1,zhi=0;bool hit=false;
    for(size_t k=0;k+step<=f.list.size();k+=step){
        int visible=0;for(int j=0;j<step;j++)visible+=projected(f.list[k+j].pos,window[j]);
        if(!visible)continue;if(visible!=step){fail();return;}hit=true;
        if(q.mode==GL_SELECT){for(int j=0;j<step;j++){zlo=std::min(zlo,window[j][2]);zhi=std::max(zhi,window[j][2]);}continue;}
        token4(step==1?GL_POINT_TOKEN:step==2?GL_LINE_RESET_TOKEN:GL_POLYGON_TOKEN);if(step>2)token4(F(step));
        for(int j=0;j<step;j++){
            auto& v=f.list[k+j];token4(window[j][0]);token4(window[j][1]);if(q.type!=GL_2D)token4(window[j][2]);
            if(q.type==GL_4D_COLOR_TEXTURE)token4(window[j][3]);
            if(q.type>=GL_3D_COLOR)for(F x:v.color)token4(x);
            if(q.type>=GL_3D_COLOR_TEXTURE)for(F x:v.uv)token4(x);
        }
    }
    if(q.mode==GL_SELECT&&hit){
        auto push=[&](U x){if(q.n<q.limit)q.select[q.n++]=x;else q.overflow=true;};
        push(U(q.names.size()));push(U(double(zlo)*4294967295.));push(U(double(zhi)*4294967295.));
        for(auto name:q.names)push(name);++q.hits;
    }
}
}
