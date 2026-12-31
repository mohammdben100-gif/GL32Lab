#pragma once
// A normalized window is not a valid blit destination for RGBA8UI.
// Keep the incompatible copy as an explicit error check. Then perform
// the required conversion in a shader and check each of the four samples.
static void inspectUnsigned65(I x,I y,I r,I g,I b){
 require(glGetError()==GL_INVALID_OPERATION,"reject mixed integer/normalized blit");
 unbind63();
 auto prog=program(v4,"#version 150\nuniform usampler2DMS src;uniform int pick;out vec4 c;void main(){uvec4 v=texelFetch(src,ivec2(19,23),pick);c=vec4(vec3(v.xyz)/255.,1.);}");
 FN(UNIFORM1I,Uniform1i)(location5(prog,"src"),0);auto pick=location5(prog,"pick");
 for(I i=0;i<4;i++){
    FN(UNIFORM1I,Uniform1i)(pick,i);zero4();draw5();pixel(x,y,r,g,b);
 }
 drop(prog);
}
