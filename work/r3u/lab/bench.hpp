#pragma once
static long long ticks(){LARGE_INTEGER v;QueryPerformanceCounter(&v);return v.QuadPart;}
static double tickRate(){LARGE_INTEGER v;QueryPerformanceFrequency(&v);return double(v.QuadPart);}
static unsigned long long ft(FILETIME t){return ((unsigned long long)t.dwHighDateTime<<32)|t.dwLowDateTime;}
static unsigned long long cpu(){
    FILETIME a,b,k,u;
    require(GetProcessTimes(GetCurrentProcess(),&a,&b,&k,&u),"GetProcessTimes");return ft(k)+ft(u);
}
static void bench(API& gl){
    const int N=600,draws=48;
    double freq=tickRate();std::vector<double> samples(N);
    auto frame=[&](){
        glClear(GL_COLOR_BUFFER_BIT);
        for(int j=0;j<draws;++j)gl.DrawArraysInstanced(GL_TRIANGLES,0,3,2);
    };
    for(int j=0;j<120;j++)frame();
    glFinish();
    auto before=stats();
    for(int trial=0;trial<3;trial++){
        auto c=cpu();auto t=ticks();
        for(int j=0;j<N;j++){
            auto b=ticks();frame();samples[j]=(ticks()-b)*1e6/freq;
        }
        auto submitted=ticks();auto submitCpu=cpu();
        glFinish();auto done=ticks();auto ct=cpu();
        ok("bench");
        std::sort(samples.begin(),samples.end());
        printf("BENCH %d %d %d %.4f %.4f %.4f %.4f %.4f %.4f\n",trial+1,N,draws,
            (submitted-t)*1e3/freq,(done-t)*1e3/freq,(submitCpu-c)/1e4,(ct-c)/1e4,samples[N/2],samples[N*95/100-1]);
    }
    auto after=stats();
    require(before.translates==after.translates&&before.lookups==after.lookups&&before.hits==after.hits,"steady state");
    printf("steady_lookups=%u steady_translations=%u\n",after.lookups-before.lookups,after.translates-before.translates);
}
