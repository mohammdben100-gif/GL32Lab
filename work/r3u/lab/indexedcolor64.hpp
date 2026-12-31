#include "secondary64.hpp"
static void updateColor(){
 auto& s=ex();s.independent=false;
 for(I i=1;i<current->maxDraw&&i<16;i++)if(s.blend[0]!=s.blend[i]||s.colors[0]!=s.colors[i]){s.independent=true;break;}
}
template<class Fn>static void colorPasses(bool clearing,Fn draw){
 if(!enabled()||!ex().independent||!ex().draw){draw();return;}
 auto& s=ex();E saved[16]{},one[16]{};
 int top=0,count=0;
 for(I i=0;i<current->maxDraw&&i<16;i++){
 saved[i]=get(GL_DRAW_BUFFER0+i);
 if(saved[i]!=GL_NONE){top=i+1;count++;}
 }
 if(!count||(count==1&&top==1)){draw();return;}
 // Do not repeat depth or stencil side effects when splitting an MRT draw.
 if(!clearing&&count>1&&(REAL(glIsEnabled)(GL_DEPTH_TEST)||REAL(glIsEnabled)(GL_STENCIL_TEST)))return error();
 auto buffers=ICD64(DRAWBUFFERS,DrawBuffers);
 if(top!=2||saved[0]==GL_NONE||saved[1]==GL_NONE)return error();
 auto use=ICD64(USEPROGRAM,UseProgram);U p=get(GL_CURRENT_PROGRAM),alt=0;
 if(!clearing&&!secondPass(p,alt))return error();
 for(int i=0;i<top;i++){
 auto& c=s.colors[i];REAL(glColorMask)(c[0],c[1],c[2],c[3]);
 if(!clearing){(s.blend[i]?REAL(glEnable):REAL(glDisable))(GL_BLEND);if(i)use(alt);}
 one[0]=saved[i];buffers(1,one);draw();
 }
 if(!clearing)use(p);
 buffers(top,saved);auto& mask=s.colors[0];REAL(glColorMask)(mask[0],mask[1],mask[2],mask[3]);
 if(!clearing)(s.blend[0]?REAL(glEnable):REAL(glDisable))(GL_BLEND);
}
extern "C" void APIENTRY hook_glClear(U bits){
 if(enabled()&&ex().incompleteSamples)return error(GL_INVALID_FRAMEBUFFER_OPERATION);
 PackedPass65 surface(false,bits);if(!surface.valid)return;
 if(enabled()&&ex().grid.n&&!REAL(glIsEnabled)(GL_SCISSOR_TEST)&&!ex().independent){
 auto& g=ex().grid;
 REAL(glPushAttrib)(GL_SCISSOR_BIT);REAL(glEnable)(GL_SCISSOR_TEST);
 REAL(glScissor)(0,0,g.w*g.x(),g.h*g.y());REAL(glClear)(bits);REAL(glPopAttrib)();return;
 }
 if(!enabled()||!ex().independent||!(bits&GL_COLOR_BUFFER_BIT))return REAL(glClear)(bits);
 if(bits&~GL_COLOR_BUFFER_BIT)REAL(glClear)(bits&~GL_COLOR_BUFFER_BIT);
 colorPasses(true,[]{REAL(glClear)(GL_COLOR_BUFFER_BIT);});
}
