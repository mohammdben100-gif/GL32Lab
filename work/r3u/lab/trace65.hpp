#pragma once
// One opt-in switch and one cap across the WGL and renderer translation units.
#include <cstdio>
inline bool traceOn65=false;
inline LONG traceEvents65=0;
inline void trace65(const char* event,const char* token="",int a=0,int b=0,int d=0){
 DWORD saved=GetLastError();
 if(InterlockedIncrement(&traceEvents65)<=4000){
    HANDLE f=CreateFileW(L"logs\\gl32-events.log",FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,
                         nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f!=INVALID_HANDLE_VALUE){
       char line[256]={};DWORD written=0;
       int n=snprintf(line,sizeof line,"%lu tid=%lu %s %.100s %d %d %d\r\n",GetTickCount(),GetCurrentThreadId(),event,token?token:"",a,b,d);
       if(n>0&&size_t(n)<sizeof line)WriteFile(f,line,n,&written,nullptr);
       CloseHandle(f);
    }
 }
 SetLastError(saved);
}
// Use the actual caller's location. The log contains no shader text, object
// pointers or full source paths. Restoring LastError covers formatting too.
inline void site125(const char* action,const char* file,const char* fn,int line,int code,int detail,bool debug=false){
    DWORD saved=GetLastError();
    const char* base=file;
    for(auto p=file;*p;++p)if(*p=='/'||*p=='\\')base=p+1;
    char where[100]={};snprintf(where,sizeof where,"%.42s/%.52s",base,fn);
    if(traceOn65)trace65(action,where,line,code,detail);
    if(debug&&IsDebuggerPresent()){
        char msg[200]={};snprintf(msg,sizeof msg,"GL32 %s %s:%d error=0x%x\n",action,where,line,code);
        OutputDebugStringA(msg);
    }
    SetLastError(saved);
}
