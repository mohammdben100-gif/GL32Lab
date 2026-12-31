#include "api.hpp"
#include "bench.hpp"
#include "tests.hpp"
int main(int argc,char** argv){
    setbuf(stdout,nullptr); SetErrorMode(3);
    bool modern=argc>1&&!strcmp(argv[1],"reject"),native=argc>1&&!strcmp(argv[1],"native");
    bool timing=argc>2&&!strcmp(argv[2],"bench");
    wchar_t path[MAX_PATH]={},exe[MAX_PATH]={};
    GetModuleFileNameW(GetModuleHandleW(L"opengl32.dll"),path,MAX_PATH);
    GetModuleFileNameW(nullptr,exe,MAX_PATH);
    wcscpy(wcsrchr(exe,L'\\')+1,L"opengl32.dll");
    bool beside=!_wcsicmp(path,exe);
    printf("arch=%d module=%s\n",int(8*sizeof(void*)),beside?"application":"system");
    require(native!=beside,"loaded module origin");
    Window w;
    BOOL made=wglMakeCurrent(w.dc,w.rc);DWORD error=GetLastError();
    if(modern){
        require(!made&&error==ERROR_NOT_SUPPORTED&&!wglGetCurrentContext(),"expected software rejection");
        puts("software_rejection=PASS");return 0;
    }
    require(made,"make current (software rendering disabled)");
    printf("renderer=%s\nversion=%s\nglsl=%s\n",glGetString(GL_RENDERER),glGetString(GL_VERSION),glGetString(GL_SHADING_LANGUAGE_VERSION));
    require(!strcmp((const char*)glGetString(GL_VENDOR),"Intel"),"Intel required");
    const char* icd=sizeof(void*)==8?"ig4icd64.dll":"ig4icd32.dll";
    require(GetModuleHandleA(icd)!=nullptr,"Intel driver module");
    printf("ICD=%s\n",icd);
    inspector=(Inspect)wglGetProcAddress("gl32LabInspectV1");
    require((inspector==nullptr)==native,"diagnostic function");
    if(inspector){
        auto st=stats();printf("forwarded_to=%ls\n",st.systemDLL);
        require(_wcsicmp(path,st.systemDLL)&&st.instancing&&st.framebuffer&&st.vao,"Intel backend");
        const char* gap[]={
#include "gap.inc"
        };
        unsigned offered=0;
        std::ofstream table("availability.csv");table<<"command,exposed\n";
        for(auto name:gap){
            bool present=wglGetProcAddress(name)!=nullptr;
            table<<name<<","<<present<<"\n";offered+=present;
        }
        printf("exposed=%u/%zu\n",offered,std::size(gap));
        for(auto name:{"glBindFragDataLocation","glGetFragDataLocation","glMapBufferRange","glFlushMappedBufferRange",
                       "glFenceSync","glIsSync","glDeleteSync","glWaitSync","glClientWaitSync","glGetSynciv",
                       "glDrawElementsBaseVertex","glDrawRangeElementsBaseVertex","glDrawElementsInstancedBaseVertex","glMultiDrawElementsBaseVertex"})
            require(wglGetProcAddress(name)!=nullptr,name);
        require(offered==46&&std::size(gap)==115,"coverage inventory");
        GLint n=0;glGetIntegerv(GL_NUM_EXTENSIONS,&n);
        auto get=(PFNGLGETSTRINGIPROC)wglGetProcAddress("glGetStringi");
        string exts;for(GLint i=0;i<n;i++){if(i)exts+=' ';exts+=(const char*)get(GL_EXTENSIONS,i);}
        string original=(const char*)glGetString(GL_EXTENSIONS);while(original.size()&&original.back()==' ')original.pop_back();
        require(n>0&&exts==original&&!get(GL_EXTENSIONS,n)&&glGetError()==GL_INVALID_VALUE,"glGetStringi native verification");
        printf("indexed_extensions=%d\n",n);
    }
    runDraws(w,timing);
    puts("result=PASS");
}
