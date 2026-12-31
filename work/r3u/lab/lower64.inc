// Semantic rewrites run on comment-free, preprocessed tokens with source positions.
    std::unordered_map<string,bool> integralColors;
    for(size_t j=0;j<t.size();j++){
        auto& v=t[j].val;
        if(!vs&&v=="out"&&j+3<t.size()&&t[j+3].val==";"&&(t[j+1].val=="uvec4"||t[j+1].val=="ivec4")){
            integralColors[t[j+2].val]=t[j+1].val=="ivec4";
        }
        if(v=="uint"||v=="uvec2"||v=="uvec3"||v=="uvec4"){
            if(j&&t[j-1].val=="in"&&vs)v=v=="uint"?"float":v.substr(1);
            else v=v=="uint"?"int":"i"+v.substr(1);
        }
        if((v=="u"||v=="U")&&j&&t[j-1].b==t[j].a&&isdigit((unsigned char)t[j-1].val[0])){v.clear();continue;}
        if(v=="layout"&&j+8<t.size()&&t[j+1].val=="("&&t[j+2].val=="location"&&t[j+3].val=="="){
            size_t k=j+4;int location=0;
            while(k<t.size()&&t[k].val.size()==1&&isdigit((unsigned char)t[k].val[0])&&location<1000)location=10*location+t[k++].val[0]-'0';
            if(k==j+4||k+4>=t.size()||t[k].val!=")"||t[k+1].val!=(vs?"in":"out")||location>=(vs?16:maxDraw))return fail(t[j].line,"invalid layout location");
            auto& mapping=vs?meta.inputs:meta.outputs;
            for(auto& x:mapping)if(x.second==location)return fail(t[j].line,"duplicate layout location");
            mapping[t[k+3].val]=location;
            for(;j<=k;j++)t[j].val.clear();
            --j;continue;
        }
        if(v=="uniform"&&j+3<t.size()){
            auto& type=t[j+1].val;auto name=t[j+2].val;
            const bool typed=type=="usampler2DMS"||type=="isampler2DMS"||
                             type=="usampler2DMSArray"||type=="isampler2DMSArray";
            const bool signedTexture=typed&&type[0]=='i';
            auto normalized=typed?type.substr(1):type;
            int kind=normalized=="sampler2DMS"?0:normalized=="sampler2DMSArray"?1:type=="sampler2DArray"?4:type=="samplerBuffer"?2:type=="sampler2D"?3:-1;
            if(kind<0||t[j+3].val!=";")continue;
            if(kind==3){
                bool extra=false;
                for(size_t q=0;q+2<t.size();++q)if((t[q].val=="textureSize"||t[q].val=="texelFetch")&&t[q+2].val==name)extra=true;
                if(!extra)continue;
            }
            type="sampler2D";meta.samplers[name]=kind;
            if(typed)meta.integerSampler[name]=signedTexture?GL_RGBA8I:GL_RGBA8UI;
            string info="g32lab_s_"+name;
            prefix64+="uniform vec4 "+info+";\n";
            if(kind==4){
                prefix64+="vec4 g32lab_sample_"+name+"(vec3 p){float z=clamp(floor(p.z+0.5),0.0,"+info+".z-1.0);return texture3D("+name+",vec3(p.xy,(z+0.5)/"+info+".z));}\n";
                prefix64+="vec4 g32lab_fetch_"+name+"(ivec3 p,int lod){return texture3D("+name+",(vec3(p)+vec3(0.5))/"+info+".xyz);}\n";
            }else if(kind==1){
                prefix64+="vec4 g32lab_fetch_"+name+"(ivec3 p,int sampleIndex){vec4 s="+info+";vec2 q=vec2(s.w>=8.0?4.0:(s.w>=2.0?2.0:1.0),s.w>=4.0?2.0:1.0);float idx=float(sampleIndex);vec2 xy=vec2(p.xy)+(vec2(mod(idx,q.x),floor(idx/q.x))+vec2(0.5))/q;return texture2D("+name+",vec2(xy.x/s.x,(xy.y/s.y+float(p.z))/s.z));}\n";
            }else if(kind==0){
                prefix64+="vec4 g32lab_fetch_"+name+"(ivec2 p,int sampleIndex){vec2 q="+info+".zw;float idx=float(sampleIndex);return texture2D("+name+",(vec2(p)+(vec2(mod(idx,q.x),floor(idx/q.x))+vec2(0.5))/q)/"+info+".xy);}\n";
            }else if(kind==2){
                prefix64+="vec4 g32lab_fetch_"+name+"(int i){return texture2D("+name+",(vec2(mod(float(i),"+info+".x),floor(float(i)/"+info+".x))+0.5)/"+info+".xy);}\n";
            }else{
                prefix64+="vec4 g32lab_fetch_"+name+"(ivec2 p,int lod){return texture2D("+name+",(vec2(p)+vec2(0.5))/"+info+".xy);}\n";
            }
            if(typed){
                string coord=kind==1?"ivec3":"ivec2";
                prefix64+="ivec4 g32lab_fetch_int_"+name+"("+coord+" p,int sampleIndex){return ivec4(floor(g32lab_fetch_"+name+"(p,sampleIndex)*255.0+0.5))"+(signedTexture?"-ivec4(128)":"")+";}\n";
            }
            // Place helpers after their sampler declarations.
            for(size_t k=j;k<=j+3;k++)t[k].val.clear();
            prefix64=string(kind==4?"uniform sampler3D ":"uniform sampler2D ")+name+";\n"+prefix64;
        }
    }
    for(size_t j=0;j+3<t.size();j++){
        if(t[j].val=="texture"&&t[j+1].val=="("&&t[j+3].val==","&&meta.samplers.count(t[j+2].val)&&meta.samplers.at(t[j+2].val)==4){
           t[j].val="g32lab_sample_"+t[j+2].val;t[j+2].val.clear();t[j+3].val.clear();continue;}
        if(t[j].val!="textureSize"&&t[j].val!="texelFetch")continue;
        string name=t[j+2].val;auto it=meta.samplers.find(name);
        if(it==meta.samplers.end()||t[j+1].val!="(")continue;
        if(t[j].val=="textureSize"){
            size_t k=j+3;
            if((it->second==3||it->second==4)&&k+2<t.size()&&t[k].val==","&&t[k+1].val=="0")k+=2;
            if(t[k].val!=")")return fail(t[j].line,"invalid textureSize parameters or nonzero level");
            t[j].val=(it->second==1||it->second==4)?"ivec3(g32lab_s_"+name+".xyz)":it->second==2?"int(g32lab_s_"+name+".z)":"ivec2(g32lab_s_"+name+".xy)";
            while(j<k)t[++j].val.clear();
        }else{
            if(t[j+3].val!=",")return fail(t[j].line,"missing texelFetch coordinate");
            if(it->second==3||it->second==4){
                size_t k=j+3;int depth=1;
                while(++k<t.size()&&depth){if(t[k].val=="(")depth++;else if(t[k].val==")")depth--;}
                if(k<3||depth||t[k-2].val!="0"||t[k-3].val!=",")return fail(t[j].line,"texelFetch requires base level zero");
            }
            t[j].val=string(meta.integerSampler.count(name)?"g32lab_fetch_int_":"g32lab_fetch_")+name;t[j+2].val.clear();t[j+3].val.clear();
        }
    }
    for(auto& x:t)if(x.val.empty())std::fill(in.begin()+x.a,in.begin()+x.b,' ');
    t.erase(std::remove_if(t.begin(),t.end(),[](const Token& x){return x.val.empty();}),t.end());
