// Included inside namespace gpu, before Context.
struct Attribute4{int size=4;E type=GL_FLOAT;I stride=0;const void* data=nullptr;bool enabled=false;};
struct Client4{std::array<Attribute4,15> a{};int unit=0;};
struct Eval4{int dim=3,nu=1,nv=1;double l=0,r=1,b=0,t=1;vector<double> points;};
struct Lamp4{
    Four ambient={0,0,0,1},diffuse={0,0,0,1},specular={0,0,0,1},pos={0,0,1,0},dir={0,0,-1,0};
    F constant=1,linear=0,quad=0,spot=180,power=0;
};
struct Mat4{Four ambient={.2f,.2f,.2f,1},diffuse={.8f,.8f,.8f,1},specular={0,0,0,1},emission={0,0,0,1};F power=0;};
struct Plane4{E gen=GL_EYE_LINEAR;Four obj{},eye{};};
struct Old4 {
    Four normal={0,0,1,0},raster={0,0,0,1},rasterColor={1,1,1,1},clearAccum{},global={.2f,.2f,.2f,1};
    F index=1,clearIndex=0;U indexMask=~0u;bool valid=true,edge=true;
    E shade=GL_SMOOTH,colorFace=GL_FRONT_AND_BACK,material=GL_AMBIENT_AND_DIFFUSE;I pattern=65535,repeat=1;
    std::array<B,128> stipple;std::array<Four,8> clips{};Plane4 coord[4];
    Lamp4 lamp[8];Mat4 mat[2];bool local=false,two=false;
    std::unordered_set<E> enabled;
    Four scale={1,1,1,1},bias{};F zx=1,zy=1;bool mapColor=false;
    Old4(){stipple.fill(255);lamp[0].diffuse=lamp[0].specular={1,1,1,1};coord[0].obj=coord[0].eye={1,0,0,0};coord[1].obj=coord[1].eye={0,1,0,0};}
};
struct Capture4{
    E mode=GL_RENDER,type=GL_2D;int n=0,limit=0,hits=0,selectN=0,feedN=0;
    U* select=nullptr;F* feedback=nullptr;bool overflow=false;vector<U> names;
};
struct Save4{U mask;Old4 old;Four color,uv,aux;F alpha;bool blend,depth,cull,scissor;std::array<bool,8> blendTargets{};std::array<UINT,8> masks{};};
struct Pack116 {U row=0,image=0,rows=0,pixels=0,images=0,swap=0,lsb=0;};
struct ClientSave4{
    U mask,pack,unpack;Client4 client;
    Pack116 packState,unpackState;
    U packName=0,unpackName=0;
};
struct Compat4 {
    Client4 client;vector<ClientSave4> clientStack;vector<Save4> stack;Old4 old;Capture4 capture;
    std::map<E,Eval4> maps;std::map<E,vector<double>> pixelMaps;
    struct Grid{int n=1;double a=0,b=1;double val(int i){return a+(b-a)*i/n;}} grid[3];
    vector<Four> accum;U accumW=0,accumH=0;
    U next=1,base=0,writing=0;bool execute=false;int nesting=0;
    using Ops=vector<std::function<void()>>;std::map<U,Ops> lists;Ops pending;
    std::unordered_map<U,F> priorities;
};
