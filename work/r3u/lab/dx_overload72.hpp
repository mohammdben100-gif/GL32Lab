#pragma once
namespace gpu {
// GLSL overload resolution must precede HLSL's implicit vector truncation.
// Resolve unambiguous sampler symbols and infer arguments from the same
// expression parser used for arithmetic. Unknown types stay unresolved.
static bool samplerCalls72(const vector<string>& a,E stage,string& error){
    std::map<string,string> samplers;
    for(size_t j=1;j<a.size();j++)if((textureSampler(a[j-1])||bufferSampler65(a[j-1]))&&Expressions67::identifier(a[j])){
        auto old=samplers.emplace(a[j],a[j-1]);
        if(!old.second&&old.first->second!=a[j-1])old.first->second.clear();
    }
    if(samplers.empty())return true;
    vector<string> tokens=a;
    Expressions67 infer(tokens);infer.declarations();
    for(size_t i=0;i+3<a.size();++i){
        const string& op=a[i];
        if((op.find("texture")!=0&&op.find("texelFetch")!=0)||a[i+1]!="(")continue;
        auto it=samplers.find(a[i+2]);if(it==samplers.end()||it->second.empty()||(a[i+3]!=","&&a[i+3]!=")"))continue;
        const auto& t=it->second;
        bool rect=t.find("Rect")!=string::npos,ms=t.find("MS")!=string::npos,buf=bufferSampler65(t);
        bool cube=t.find("Cube")!=string::npos,array=t.find("Array")!=string::npos,sh=shadow72(t);
        bool proj=op.find("Proj")!=string::npos,lod=op.find("Lod")!=string::npos,grad=op.find("Grad")!=string::npos;
        bool offset=op.find("Offset")!=string::npos,fetch=op.find("texelFetch")==0;
        unsigned dim=buf||t.find("1D")!=string::npos?1:cube||t.find("3D")!=string::npos?3:2;
        auto bad=[&](string why){error=op+"("+t+"): "+why;return false;};
        if(op!="textureSize"&&((proj&&(array||cube))||(offset&&(cube||ms||buf))||
            (fetch&&(sh||cube))||(!fetch&&(buf||ms))||(lod&&(rect||(sh&&(cube||(array&&dim==2)))))))
            return bad("no matching overload");
        // Split at top-level commas only, then parse each expression.
        size_t k=i+3;unsigned count=0;Expressions67::Type args[6]{};
        while(k<a.size()&&a[k]==","){
            if(count>=6)return bad("too many arguments");
            size_t start=++k;int depth=0;
            while(k<a.size()){
                if(!depth&&(a[k]==","||a[k]==")"))break;
                if(a[k]=="("||a[k]=="[")++depth;
                if(a[k]==")"||a[k]=="]")--depth;
                if(depth<0||depth>160)return bad("malformed expression");
                ++k;
            }
            if(k==start||k==a.size())return bad("missing argument");
            infer.pos=start;infer.error.clear();
            auto value=infer.expr(1,0);
            if(infer.pos==k&&infer.error.empty())args[count]=value;
            ++count;
        }
        if(k==a.size()||a[k]!=")")return bad("unclosed call");
        auto valid=[&](unsigned j,unsigned width,bool integer){
            if(j>=count)return false;
            auto v=args[j];if(!v.kind)return true;
            return !v.array&&v.width==width&&(integer?v.kind=='i':v.kind!='b');
        };
        if(op=="textureSize"){
            if((buf||ms||rect)?count!=0:count!=1||!valid(0,1,true))return bad("invalid level argument");
            continue;
        }
        unsigned width=dim+int(array)+int(sh);
        if(sh&&width<3)width=3;
        if(proj){
            if(!valid(0,4,false)&&!(!sh&&dim<3&&valid(0,dim+1,false)))return bad("projective coordinate type");
        }else if(!valid(0,width,fetch))return bad("coordinate type");
        unsigned next=1;
        if(fetch&&!buf&&!rect&&!valid(next++,1,true))return bad("integer level or sample required");
        if(lod&&!valid(next++,1,false))return bad("level type");
        if(grad&&(!valid(next++,dim,false)||!valid(next++,dim,false)))return bad("gradient type");
        if(offset&&!valid(next++,dim,true))return bad("offset type");
        if(count==next+1&&!fetch&&!lod&&!grad&&stage==GL_FRAGMENT_SHADER&&!rect&&!(sh&&dim==2&&array)&&valid(next,1,false))++next;
        if(count!=next)return bad("argument count");
    }
    return true;
}
}
