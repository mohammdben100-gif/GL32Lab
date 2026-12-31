// Semantic draw counters. Internal replays, point quads and secondary
// feedback destinations are not additional OpenGL primitives.
static U* queryBinding91(E target){
    switch(target){
    case GL_SAMPLES_PASSED:return &c->query;
    case GL_PRIMITIVES_GENERATED:return &c->generated91;
    case GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN:return &c->written91;
    default:return nullptr;
    }
}
using Counter91=Context::Counter91;
static bool issue91(bool stream,Counter91 mode,Ptr<ID3D11Query>& obj){
    if(!c->generated91&&!(stream&&c->written91))return true;
    D3D11_QUERY_DESC d={stream?D3D11_QUERY_SO_STATISTICS:D3D11_QUERY_PIPELINE_STATISTICS,0};
    if(!valid(c->dev->CreateQuery(&d,&obj)))return false;
    if(c->generated91)c->results91[c->generated91].pieces.push_back({obj,stream?Counter91::Generated:mode});
    if(c->written91&&stream)c->results91[c->written91].pieces.push_back({obj,Counter91::Written});
    c->io->Begin(obj.Get());
    return true;
}
template<class Draw>
static void issueDraw91(Draw draw,bool stream,Counter91 mode){
    if(!c->generated91&&!(stream&&c->written91)){draw();return;}
    Ptr<ID3D11Query> obj;
    if(!issue91(stream,mode,obj))return;
    draw();c->io->End(obj.Get());
}
static bool resolve91(U id,bool wait,UINT64& value){
    auto& result=c->results91.at(id);
    auto start=GetTickCount64();
    while(!result.pieces.empty()){
        auto& piece=result.pieces.front();
        D3D11_QUERY_DATA_SO_STATISTICS so{};
        D3D11_QUERY_DATA_PIPELINE_STATISTICS pipeline{};
        bool stream=piece.counter==Counter91::Generated||piece.counter==Counter91::Written;
        HRESULT hr=stream?c->io->GetData(piece.object.Get(),&so,sizeof so,0)
                         :c->io->GetData(piece.object.Get(),&pipeline,sizeof pipeline,0);
        if(!valid(hr))return false;
        if(hr!=S_OK){
            if(!wait)return false;
            if(GetTickCount64()-start>=15000){fail();return false;}
            Sleep(1);continue;
        }
        switch(piece.counter){
        case Counter91::Input:result.value+=pipeline.IAPrimitives;break;
        case Counter91::Geometry:result.value+=pipeline.GSPrimitives;break;
        case Counter91::Generated:result.value+=so.PrimitivesStorageNeeded;break;
        case Counter91::Written:result.value+=so.NumPrimitivesWritten;break;
        }
        result.pieces.pop_front();
    }
    value=result.value;return true;
}
