std::unordered_map<string,string> inputs64,outputs64;
    bool defaultRow=false;
    for(size_t j=0;j+3<t.size();j++){
        if(vs&&t[j+3].val==";"&&(t[j].val=="in"||t[j].val=="out"))
            (t[j].val=="in"?inputs64:outputs64)[t[j+2].val]=t[j+1].val;
        bool row=defaultRow;
        if(t[j].val=="layout"&&t[j+1].val=="("&&(t[j+2].val=="std140"||t[j+2].val=="row_major"||t[j+2].val=="column_major")){
            auto k=j+2;
            for(;;){
                if(k+1>=t.size())return fail(t[j].line,"incomplete block layout");
                if(t[k].val=="row_major"||t[k].val=="column_major")row=t[k].val=="row_major";
                else if(t[k].val!="std140")return fail(t[k].line,"unsupported block qualifier");
                ++k;if(t[k].val==")")break;
                if(t[k++].val!=",")return fail(t[j].line,"layout separator");
            }
            if(k+2>=t.size()||t[k+1].val!="uniform")return fail(t[j].line,"expected uniform block");
            while(j<=k)t[j++].val.clear();
            if(t[j+1].val==";"){defaultRow=row;t[j].val.clear();t[++j].val.clear();continue;}
            if(j+2>=t.size()||t[j+2].val!="{")return fail(t[j].line,"expected uniform block");
        }
        if(t[j].val!="uniform"||t[j+2].val!="{")continue;
        Block64 b;b.name=t[j+1].val;b.vs=vs;b.fs=!vs;
        size_t k=j+3;string decl;
        while(k<t.size()&&t[k].val!="}"){
            bool order=row;
            if(t[k].val=="layout"){
                if(k+4>=t.size()||t[k+1].val!="("||t[k+3].val!=")"||
                   (t[k+2].val!="row_major"&&t[k+2].val!="column_major"))return fail(t[k].line,"matrix order");
                order=t[k+2].val=="row_major";k+=4;
            }
            if(k+2>=t.size())return fail(t[k].line,"incomplete std140 member");
            auto type=t[k].val;auto name=t[k+1].val;
            Field64 f{type,name};
            auto dimension=[](char v){return v>='2'&&v<='4'?v-'0':0;};
            if(type=="float"||type=="int"||type=="bool")f.rows=1;
            else if((type.size()==4&&type.substr(0,3)=="vec")||
                    (type.size()==5&&(type.substr(0,4)=="ivec"||type.substr(0,4)=="bvec")))f.rows=dimension(type.back());
            else if((type.size()==4||(type.size()==6&&type[4]=='x'))&&type.substr(0,3)=="mat"){
                f.columns=dimension(type[3]);f.rows=dimension(type.back());f.rowMajor=order;
            }else return fail(t[k].line,"block type "+type);
            if(!f.rows||!f.columns)return fail(t[k].line,"matrix or vector dimension");
            if(f.columns>1&&f.columns!=f.rows&&!minorVersion)return fail(t[k].line,"non-square matrix requires GLSL 1.20");
            int bytes=f.columns>1?16*(order?f.rows:f.columns):f.rows*4;
            int alignment=bytes>=12?16:bytes;
            k+=2;string suffix;
            if(t[k].val=="["){
                size_t begin=++k;int n=Extent65(t,k).evaluate(k);
                if(k==begin||k>=t.size()||t[k].val!="]"||n<1||n>4096)return fail(t[begin-1].line,"invalid std140 array size");
                k++;f.count=n;alignment=16;f.stride=(bytes+15)&~15;bytes=f.stride*n;suffix="["+std::to_string(n)+"]";
            }
            if(k>=t.size()||t[k].val!=";")return fail(t[j].line,"expected member terminator");
            b.bytes=(b.bytes+alignment-1)&~(alignment-1);
            if(b.bytes+bytes>65536)return fail(t[j].line,"block exceeds supported size");
            f.offset=b.bytes;b.fields.push_back(f);b.bytes+=bytes;
            decl+="uniform "+type+" "+name+suffix+";";++k;
        }
        if(k+1>=t.size()||t[k+1].val!=";"||b.fields.empty())return fail(t[j].line,"expected anonymous instance");
        b.bytes=(b.bytes+15)&~15;meta.blocks.push_back(b);prefix64+=decl+"\n";
        while(j<=k+1)t[j++].val.clear();--j;
    }
    if(vs)for(auto& x:outputs64){
        string type=x.second;int width=type=="float"?1:type=="vec2"?2:type=="vec3"?3:type=="vec4"?4:0;
        if(!width)continue;
        int writes=0;string var;
        for(size_t i=0;i+3<t.size();i++){
            if(t[i].val!=x.first||t[i+1].val==";")continue;
            ++writes;
            if(t[i+1].val=="="&&t[i+3].val==";"&&inputs64[t[i+2].val]==type)var=t[i+2].val;
        }
        if(writes==1&&!var.empty())meta.copies[x.first]={var,width};
    }
