static long long now(){LARGE_INTEGER val;QueryPerformanceCounter(&val);return val.QuadPart;}
static uint64_t processTime(){
    FILETIME a,b,k,u;require(GetProcessTimes(GetCurrentProcess(),&a,&b,&k,&u),"process timing");
    return (uint64_t(k.dwHighDateTime)<<32)+k.dwLowDateTime+(uint64_t(u.dwHighDateTime)<<32)+u.dwLowDateTime;
}
static void timing(bool compare=false){
    constexpr int frames=600,calls=48;
    LARGE_INTEGER freq;QueryPerformanceFrequency(&freq);double rate=double(freq.QuadPart);
    auto programId=compare?0:program(basicV,frag,geom);
    auto draw=DrawArraysInstanced.fn;
    auto once=[=](){glClear(GL_COLOR_BUFFER_BIT);if(compare)for(int k=0;k<calls;k++)draw(GL_TRIANGLES,0,3,2);
        else for(int k=0;k<calls;k++)glDrawArrays(GL_TRIANGLES,0,3);};
    std::vector<double> per(frames);
    for(int i=0;i<120;i++)once();
    glFinish();ok("warmup");auto a=stats();
    for(int test=0;test<3;test++){
        auto p0=processTime();auto t0=now();
        for(int i=0;i<frames;i++){auto t=now();once();per[i]=(now()-t)*1e6/rate;}
        auto submitted=now();auto p1=processTime();glFinish();auto finish=now();auto p2=processTime();
        std::sort(per.begin(),per.end());
        printf("%s %d %d %d %.4f %.4f %.4f %.4f %.4f %.4f\n",compare?"PAIRED":"GEOMETRY",test+1,frames,calls,(submitted-t0)*1e3/rate,
            (finish-t0)*1e3/rate,(p1-p0)/1e4,(p2-p0)/1e4,per[frames/2],per[frames*95/100-1]);
    }
    auto b=stats();
    printf("steady_draws=%u gs=%u compiles=%u lookups=%u uploads=%u reads=%u state=%u\n",b.draws-a.draws,b.geometry-a.geometry,
           b.compiled-a.compiled,b.lookups-a.lookups,b.uploads-a.uploads,b.reads-a.reads,b.binds-a.binds);
    require(b.draws-a.draws==3*frames*calls&&b.geometry-a.geometry==(compare?0:3*frames*calls)&&a.compiled==b.compiled&&a.lookups==b.lookups&&a.uploads==b.uploads&&a.reads==b.reads&&a.binds==b.binds,"steady state");
    if(compare){pixel(48,32,51,204,102);puts("");}
    else{pixel(72,48,204,153,51);puts("");UseProgram(0);DeleteProgram(programId);}
}
static void paired(bool measure){
    auto read=[](const char* name){std::ifstream f(name,std::ios::binary);require(f.good(),name);return string(std::istreambuf_iterator<char>(f),{});};
    string v=read("case150.vert"),f=read("case150.frag");
    U p=program(v.c_str(),f.c_str(),nullptr,nullptr,"color");
    U tex,fb;glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,64,64,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    GenFramebuffers(1,&fb);BindFramebuffer(GL_FRAMEBUFFER,fb);FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
    U vao;GenVertexArrays(1,&vao);BindVertexArray(vao);
    F data[]={-.8f,-.8f,.8f,-.8f,0,.8f};U b=buffer(GL_ARRAY_BUFFER,sizeof data,data);
    VertexAttribPointer(0,2,GL_FLOAT,0,0,nullptr);EnableVertexAttribArray(0);
    glViewport(0,0,64,64);clear();DrawArraysInstanced(GL_TRIANGLES,0,3,2);
    printf("paired");pixel(16,32,102,102,102);pixel(48,32,51,204,102);pixel(32,32,0,0,0);puts("");
    std::vector<unsigned char> rgba(64*64*4);glReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());
    std::ofstream file("paired.rgba",std::ios::binary);file.write((const char*)rgba.data(),rgba.size());require(file.good(),"pair capture");
    if(measure)timing(true);
    DeleteVertexArrays(1,&vao);DeleteBuffers(1,&b);
    BindFramebuffer(GL_FRAMEBUFFER,0);DeleteFramebuffers(1,&fb);glDeleteTextures(1,&tex);
    glViewport(0,0,96,96);UseProgram(0);DeleteProgram(p);ok("paired cleanup");
}
