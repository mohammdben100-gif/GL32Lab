#pragma once
namespace gpu {
// A public varying has one name/type/count. Stream output has one
// TEXCOORD entry per array element and per column, in declaration order.
template<class Schema>
static bool expandOutput77(Shader& stage,const Schema& types,const string& type,const string& name,int length,bool flat,bool linear){
    stage.outputLocals77+=htype(type)+" "+name+(length?"["+std::to_string(length)+"]":"")+";";
    const size_t limit=stage.type==GL_GEOMETRY_SHADER?gsOut67:maxOutputs66;
    auto descend=[&](auto&& self,const string& t,const string& base,int len,unsigned depth)->bool{
        if(depth>64||len<0||size_t(len)>limit||base.size()>2048)return false;
        for(int i=0;i<std::max(1,len);i++){
            string elem=base+(len?"["+std::to_string(i)+"]":"");
            auto fields=types.find(t);
            if(fields!=types.end()){
                for(auto& field:fields->second)
                    if(!self(self,field.type,elem+"."+field.name,field.length,depth+1))return false;
                continue;
            }
            if(!utype(t)||textureSampler(t)||bufferSampler65(t))return false;
            const bool matrix=matrixType(t);
            U columns=matrix?U(t[3]-'0'):1u;
            if(stage.out.size()+columns>limit)return false;
            for(U col=0;col<columns;col++){
                string suffix=matrix?"["+std::to_string(col)+"]":"";
                Input leaf{matrix?string("vec")+t.back():t,elem+suffix,-1,0,flat,linear};
                leaf.group77=base;leaf.element77=elem;leaf.token77=utype(t);
                leaf.count77=U(std::max(1,len));leaf.columns77=columns;
                // htype uses HLSL row indexing for GLSL column-major matrices.
                if(matrix)leaf.expression77="transpose("+elem+")"+suffix;
                stage.out.push_back(std::move(leaf));
            }
        }
        return true;
    };
    return descend(descend,type,name,length,0);
}
static bool captureField77(Program& p,const vector<Input>& output,const string& name){
    if(name.empty())return false;
    for(U i=0;i<output.size();++i){
        auto& x=output[i];bool whole=x.token77&&name==x.group77;
        if(!whole&&(x.token77?x.element77!=name:x.name!=name))continue;
        U size=whole?x.count77:1u,entries=size*x.columns77;
        E type=x.token77?x.token77:utype(x.type);
        if(!type||!entries||entries>output.size()-i||entries>maxOutputs66)return false;
        U width=entries*components(x.type),total=width;
        for(auto& old:p.linkedCapture){
            if(i<old.semantic+old.entries&&old.semantic<i+entries)return false;
            total+=old.width;
        }
        if(total>64||(p.streamMode==GL_SEPARATE_ATTRIBS&&width>4))return false;
        p.linkedCapture.push_back({name,i,width,type,size,entries});return true;
    }
    return false;
}
}
