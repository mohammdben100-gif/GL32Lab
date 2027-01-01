#pragma once
// Convert the two words of an IEEE binary64 vertex component directly to
// binary32. SM4 does not provide a native double precision instruction.
// Keep guard and sticky bits until the final round-to-nearest-even step.
static constexpr char double168[]=R"(
float lab_double168(uint lo168,uint hi168){
    uint sign168=hi168&0x80000000u;
    uint exp168=(hi168>>20u)&2047u;
    uint frac168=hi168&0xfffffu;
    if(exp168==2047u){
        uint nan168=(frac168|lo168)!=0u?(0x400000u|(frac168<<3u)|(lo168>>29u)):0u;
        return asfloat(sign168|0x7f800000u|nan168);
    }
    if(exp168>1150u)return asfloat(sign168|0x7f800000u);
    if(exp168<873u)return asfloat(sign168);
    uint bits168,guard168,more168;
    if(exp168>=897u){
        bits168=((exp168-896u)<<23u)|(frac168<<3u)|(lo168>>29u);
        guard168=lo168&0x10000000u;
        more168=lo168&0x0fffffffu;
    }else{
        uint mant168=frac168|0x100000u;
        uint shift168=926u-exp168;
        if(shift168<=32u){
            bits168=(mant168<<(32u-shift168))|(shift168==32u?0u:(lo168>>(shift168&31u)));
            uint half168=1u<<(shift168-1u);
            guard168=lo168&half168;
            more168=lo168&(half168-1u);
        }else{
            uint top168=shift168-32u;
            bits168=mant168>>top168;
            uint half168=1u<<(top168-1u);
            guard168=mant168&half168;
            more168=(mant168&(half168-1u))|lo168;
        }
    }
    if(guard168!=0u&&(more168!=0u||(bits168&1u)!=0u))bits168++;
    return asfloat(sign168|bits168);
}
)";
static bool words168(E type,U n,uintptr_t off,U stride){
    return type==GL_DOUBLE||(inputBytes98(type)==4&&n!=3&&(off%(4*n)||stride%(4*n)));
}
static string word168(const string& name,const string& start,U k){
    string index="("+start+"+"+std::to_string(k)+"u)";
    return name+"["+index+">>2u]["+index+"&3u]";
}
