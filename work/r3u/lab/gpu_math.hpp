#pragma once
#include <string>
// The first matrix subscript is a column on GLSL and a row on HLSL.
// In either convention the adjugate stores cofactor(j,i) at [i][j].
namespace shader_math {
using std::string;
static string minorExpr(unsigned rows,unsigned cols){
    unsigned row=0;
    while(!(rows&(1u<<row)))++row;
    rows^=1u<<row;
    string expr="(";unsigned n=0;
    for(int j=0;j<4;j++)if(cols&(1u<<j)){
        if(n)expr+=(n%2?"-":"+");
        expr+="m["+std::to_string(row)+"]["+std::to_string(j)+"]";
        if(rows)expr+="*"+minorExpr(rows,cols^(1u<<j));
        ++n;
    }
    return expr+")";
}
static string definitions(bool hlsl,bool inv,bool det){
    string code;
    for(int n=2;n<=4;n++){
        const string t=std::to_string(n),type=hlsl?"float"+t+"x"+t:"mat"+t;
        unsigned mask=(1u<<n)-1;
        if(det)code+="float g32lab_det("+type+" m){return "+minorExpr(mask,mask)+";}\n";
        if(!inv)continue;
        code+=type+" g32lab_inv("+type+" m){"+type+" a="+type+"(";
        for(int i=0;i<n;i++)for(int j=0;j<n;j++){
            if(i||j)code+=",";
            if((i+j)%2)code+="-";
            code+=minorExpr(mask^(1u<<j),mask^(1u<<i));
        }
        code+=");float d=";
        for(int j=0;j<n;j++){
            if(j)code+="+";
            auto idx=std::to_string(j);code+="m[0]["+idx+"]*a["+idx+"][0]";
        }
        code+=";return a/d;}\n";
    }
    return code;
}
}
