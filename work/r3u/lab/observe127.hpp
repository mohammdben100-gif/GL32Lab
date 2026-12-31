#pragma once
// Included inside gpu after routes.inc. Install only for opted-in processes.
// Never call glGetError or read caller memory to collect evidence.
template<class T> static int word127(T v){
    if constexpr(std::is_pointer_v<T>)return v!=nullptr;
    else if constexpr(std::is_floating_point_v<T>){
        float f=float(v);int raw;memcpy(&raw,&f,sizeof raw);return raw;
    }else return int(v);
}
template<size_t I,auto Fn>struct Watch127;
template<size_t I,class R,class... A,R(APIENTRY *Fn)(A...)>
struct Watch127<I,Fn>{
    static R APIENTRY call(A... args){
        const auto name=dispatch[I].name;
        const unsigned before=fault127;
        const int input[]={word127(args)...,0,0,0};
        trace65("gl-enter",name,input[0],input[1],input[2]);
        if constexpr(std::is_void_v<R>){
            Checked<Fn>::call(args...);
            trace65(before==fault127?"gl-return":"gl-error",name,0,0,0);
        }else{
            auto result=Checked<Fn>::call(args...);
            trace65(before==fault127?"gl-return":"gl-error",name,word127(result),0,0);
            return result;
        }
    }
};
static void installTrace127(){
    static const PROC traced[]={
#include "watch127.inc"
    };
    static_assert(std::size(traced)==std::size(dispatch));
    // Installed once before publishing either the slots or the lookup table.
    for(size_t i=0;i<std::size(dispatch);++i)dispatch[i].fn=traced[i];
    trace65("dispatch","checked-GL",int(std::size(traced)),2,0);
}
