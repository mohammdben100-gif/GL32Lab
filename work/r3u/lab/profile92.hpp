#pragma once
// Profile selection and GL strings use the same implementation records.
// Only the internal integration entry point can request a candidate.
// Publishing requires a separately verified complete GL and GLSL contract.
namespace gl32profile {
enum class Status { Candidate, Conformant };
struct Profile {
    int major,minor,mask;
    Status status;
    const char* version;
    const char* shading;
};
inline constexpr char experimental[]="0.6 GL32Lab experimental D3D11 subset";
inline constexpr char partialGLSL[]="GLSL 1.50 restricted subset";
inline constexpr Profile backend[]={
    {3,2,1,Status::Candidate,experimental,partialGLSL},
    {3,2,2,Status::Candidate,experimental,partialGLSL}
};
inline const Profile* select(int major,int minor,int mask){
    for(auto& impl:backend)
        if(impl.major==major&&impl.minor==minor&&impl.mask==mask)return &impl;
    return nullptr;
}
}
