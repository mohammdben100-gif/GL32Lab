// Independent behavior test inspired by the desktop CTS GLSL interpolation
// comparison. No CTS runner or source is linked into this probe.
#define GL32_APP_TEST
#include "lab/probe5.cpp"
#undef main
int main(int argc,char**argv){
    SetErrorMode(3);setbuf(stdout,nullptr);Window w;
    require(argc==2&&wglMakeCurrent(w.dc,w.rc),"context");dx=addr("gl32LabD3DInfoV2")!=nullptr;require(dx,"D3D11");setup();
    string pre="#version "+string(argv[1])+"\n";
    int samples=0;
    for(string q:{"","smooth ","noperspective ","flat "}){
        string v=pre+"in vec2 pos;"+q+"out vec3 value;void main(){"
            "float w=1.0;if(pos.x>0.0)w=2.0;if(pos.y>0.0)w=4.0;"
            "gl_Position=vec4(pos*w,0.0,w);"
            "value=vec3(1.0,0.0,0.0);if(pos.x>0.0)value=vec3(0.0,1.0,0.0);if(pos.y>0.0)value=vec3(0.0,0.0,1.0);}";
        string f=pre+q+"in vec3 value;out vec4 c;void main(){c=vec4(value,1.0);}";
        U p=program(v,f);zero4();draw5();printf("qualifier=%s\n",q.c_str());
        for(int x:{3,24,45,76,94})for(int y:{2,33,61,93}){
            // clip w = (1,2,4). Screen-space barycentrics at half-pixel centers.
            double b=(x+0.5)/192.0,c=(y+0.5)/192.0,a=1.0-b-c;
            if(q=="flat "){a=b=0;c=1;}
            else if(q!="noperspective "){b/=2.;c/=4.;}
            double scale=255./(a+b+c);
            pixel(x,y,int(a*scale+0.5),int(b*scale+0.5),int(c*scale+0.5));++samples;
        }
        drop(p);ok("delete");
    }
    require(samples==80,"pixel count");printf("PASS interpolation %s %d pixels\n",argv[1],samples);
}
