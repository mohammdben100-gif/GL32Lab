#pragma once
// Included inside gpu after dx_targets. Component indices are RGBA, depth, stencil.
// Use the logical format (in particular RGB integer, backed by four DXGI lanes).
struct Attachment107 {
    I bits[6]={};
    E component=GL_UNSIGNED_NORMALIZED;
};
static Attachment107 describe107(const Image& im){
    Attachment107 r;
    if(im.fmt==DXGI_FORMAT_D24_UNORM_S8_UINT||im.fmt==DXGI_FORMAT_R24G8_TYPELESS){
        r.bits[4]=24;r.bits[5]=8;
    }else if(auto f=logical86(im)){
        for(U i=0;i<f->channels;i++)r.bits[i]=I(f->size*8);
        r.component=f->sign?GL_INT:GL_UNSIGNED_INT;
    }else if(im.fmt==DXGI_FORMAT_R8G8B8A8_UNORM||im.fmt==DXGI_FORMAT_R32G32B32A32_FLOAT){
        bool fp=im.fmt==DXGI_FORMAT_R32G32B32A32_FLOAT;
        if(fp)r.component=GL_FLOAT;
        for(U i=0;i<4;i++)r.bits[i]=fp?32:8;
    }
    return r;
}
// Context::init and syncDrawable create a non-stereo RGBA8 pair and D24S8 view.
static Attachment107 window107(const FB& f,bool color){
    Attachment107 r;
    if(color&&f.view)for(U i=0;i<4;i++)r.bits[i]=8;
    if(!color&&f.depth){r.bits[4]=24;r.bits[5]=8;}
    return r;
}
static I compatBits107(U lane){
    auto& f=c->fb.at(c->draw);
    if(!c->draw)return window107(f,lane<4).bits[lane];
    auto it=c->textures.find(lane<4?f.tex:f.dsId);
    return it==c->textures.end()?0:describe107(it->second).bits[lane];
}
static void APIENTRY dGetFramebufferAttachmentParameteriv(E t,E a,E p,I* v){
    if(t!=GL_READ_FRAMEBUFFER&&t!=GL_DRAW_FRAMEBUFFER&&t!=GL_FRAMEBUFFER){fail(GL_INVALID_ENUM);return;}
    U fb=t==GL_READ_FRAMEBUFFER?c->read:c->draw;
    auto& parent=c->fb.at(fb);
    FB* slot=&parent;
    U id=0;E kind=GL_NONE;
    const Image* im=nullptr;
    bool ds=false;
    Attachment107 info;
    if(!fb){
        ds=a==GL_DEPTH||a==GL_STENCIL;
        if(a==GL_FRONT_LEFT||a==GL_BACK_LEFT||ds){
            if(ds?bool(parent.depth):bool(parent.view)){
                kind=GL_FRAMEBUFFER_DEFAULT;
                info=window107(parent,!ds);
                if(ds)info.bits[a==GL_DEPTH?5:4]=0;
            }
        }else if(a!=GL_FRONT_RIGHT&&a!=GL_BACK_RIGHT){fail(GL_INVALID_ENUM);return;}
    }else{
        ds=a==GL_DEPTH_ATTACHMENT||a==GL_STENCIL_ATTACHMENT||a==GL_DEPTH_STENCIL_ATTACHMENT;
        if(ds)id=parent.dsId;
        else if(a>=GL_COLOR_ATTACHMENT0&&a<=GL_COLOR_ATTACHMENT7){
            slot=parent.slot(a-GL_COLOR_ATTACHMENT0);
            if(slot)id=slot->tex;
        }else{fail(GL_INVALID_ENUM);return;}
        if(id){
            auto it=c->textures.find(id);
            if(it==c->textures.end()){fail();return;}
            im=&it->second;
            kind=im->target==GL_RENDERBUFFER?GL_RENDERBUFFER:GL_TEXTURE;
            info=describe107(*im);
        }
    }
    if(p==GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE){*v=kind;return;}
    if(p==GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME&&kind!=GL_FRAMEBUFFER_DEFAULT){*v=id;return;}
    if(kind==GL_NONE){fail(GL_INVALID_OPERATION);return;}
    if(p>=GL_FRAMEBUFFER_ATTACHMENT_RED_SIZE&&p<=GL_FRAMEBUFFER_ATTACHMENT_STENCIL_SIZE){
        *v=info.bits[p-GL_FRAMEBUFFER_ATTACHMENT_RED_SIZE];return;
    }
    if(p==GL_FRAMEBUFFER_ATTACHMENT_COLOR_ENCODING){*v=GL_LINEAR;return;}
    if(p==GL_FRAMEBUFFER_ATTACHMENT_COMPONENT_TYPE){
        if(a==GL_DEPTH_STENCIL_ATTACHMENT){fail(GL_INVALID_OPERATION);return;}
        *v=(a==GL_STENCIL||a==GL_STENCIL_ATTACHMENT)?GL_UNSIGNED_INT:info.component;return;
    }
    if(kind==GL_TEXTURE){
        bool cube=im->target==GL_TEXTURE_CUBE_MAP;
        switch(p){
        case GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL:*v=ds?0:slot->level76;return;
        case GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_CUBE_MAP_FACE:
            *v=cube&&!slot->layered?GL_TEXTURE_CUBE_MAP_POSITIVE_X+slot->layer:0;return;
        case GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LAYER:*v=ds?slot->dsLayer:cube?0:slot->layer;return;
        case GL_FRAMEBUFFER_ATTACHMENT_LAYERED:*v=ds?slot->dsLayered:slot->layered;return;
        }
    }
    fail(GL_INVALID_ENUM);
}
