#pragma once
// Only included in the instrumented test binary. Bracket render work,
// collect after a real glFinish. No GetData spin or implicit flush.
namespace gpu {
static BOOL WINAPI time138(UINT op,double* values){
    if(!c||!values)return FALSE;
    GroupLock67 guard(*c->group);c->select();
    auto& t=c->time138;
    if(!op){
        if(t.phase)return FALSE;
        if(!t.disjoint){
            D3D11_QUERY_DESC desc={D3D11_QUERY_TIMESTAMP_DISJOINT,0};
            HRESULT hr=c->dev->CreateQuery(&desc,&t.disjoint);
            desc.Query=D3D11_QUERY_TIMESTAMP;
            if(SUCCEEDED(hr))hr=c->dev->CreateQuery(&desc,&t.first);
            if(SUCCEEDED(hr))hr=c->dev->CreateQuery(&desc,&t.last);
            if(FAILED(hr)){values[0]=hr;t={};return FALSE;}
        }
        t.sleeps=0;t.ticks=0;
        c->io->Begin(t.disjoint.Get());c->io->End(t.first.Get());t.phase=1;return TRUE;
    }
    if(op==1&&t.phase==1){
        c->io->End(t.last.Get());c->io->End(t.disjoint.Get());t.phase=2;return TRUE;
    }
    if(op==2&&t.phase==2){
        t.phase=0;
        LARGE_INTEGER f;QueryPerformanceFrequency(&f);
        values[1]=t.sleeps;values[2]=double(t.ticks)*1000/f.QuadPart;values[3]=t.events;
        D3D11_QUERY_DATA_TIMESTAMP_DISJOINT q{};UINT64 a=0,b=0;
        auto get=[&](ID3D11Query* p,auto& v){return c->io->GetData(p,&v,sizeof(v),D3D11_ASYNC_GETDATA_DONOTFLUSH);};
        if(get(t.disjoint.Get(),q)!=S_OK||q.Disjoint||!q.Frequency||
           get(t.first.Get(),a)!=S_OK||get(t.last.Get(),b)!=S_OK||b<a)return FALSE;
        values[0]=double(b-a)*1000/q.Frequency;return TRUE;
    }
    return FALSE;
}
}
