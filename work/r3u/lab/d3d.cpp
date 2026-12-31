#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
static void good(HRESULT hr){
    if(FAILED(hr)){printf("HRESULT=%08lx\n",hr);exit(2);}
}
static ID3DBlob* compile(const char* code,const char* profile){
    ID3DBlob* blob=nullptr;ID3DBlob* error=nullptr;
    HRESULT hr=D3DCompile(code,strlen(code),nullptr,nullptr,nullptr,"main",profile,0,0,&blob,&error);
    if(error){printf("%s\n",(const char*)error->GetBufferPointer());error->Release();}
    good(hr);return blob;
}
int main(){
    SetErrorMode(3);setbuf(stdout,nullptr);
    ID3D11Device* dev=nullptr;ID3D11DeviceContext* ctx=nullptr;D3D_FEATURE_LEVEL got;
    D3D_FEATURE_LEVEL requested[]={D3D_FEATURE_LEVEL_10_0};
    good(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,requested,1,D3D11_SDK_VERSION,&dev,&got,&ctx));
    printf("arch=%d hardware_level=%x\n",int(8*sizeof(void*)),got);
    D3D11_TEXTURE2D_DESC d={};d.Width=d.Height=64;d.MipLevels=d.ArraySize=d.SampleDesc.Count=1;
    d.Format=DXGI_FORMAT_R8G8B8A8_UNORM;d.BindFlags=D3D11_BIND_RENDER_TARGET;
    ID3D11Texture2D *tex=nullptr,*cpu=nullptr;
    good(dev->CreateTexture2D(&d,nullptr,&tex));
    d.Usage=D3D11_USAGE_STAGING;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;d.BindFlags=0;
    good(dev->CreateTexture2D(&d,nullptr,&cpu));
    ID3D11RenderTargetView* view=nullptr;good(dev->CreateRenderTargetView(tex,nullptr,&view));
    auto vs=compile("float4 main(uint i:SV_VertexID):SV_Position{float2 q[3]={float2(-.8,-.8),float2(0,.8),float2(.8,-.8)};return float4(q[i],0.5,1);}","vs_4_0");
    auto gs=compile("struct V{float4 p:SV_Position;};[maxvertexcount(3)] void main(triangle V v[3],inout TriangleStream<V> s){s.Append(v[0]);s.Append(v[1]);s.Append(v[2]);s.RestartStrip();}","gs_4_0");
    auto ps=compile("float4 main():SV_Target{return float4(0.2,0.6,0.8,1.0);}","ps_4_0");
    ID3D11VertexShader* vertex=nullptr;ID3D11PixelShader* pixel=nullptr;ID3D11GeometryShader* geometry=nullptr;
    good(dev->CreateVertexShader(vs->GetBufferPointer(),vs->GetBufferSize(),nullptr,&vertex));
    good(dev->CreatePixelShader(ps->GetBufferPointer(),ps->GetBufferSize(),nullptr,&pixel));
    good(dev->CreateGeometryShader(gs->GetBufferPointer(),gs->GetBufferSize(),nullptr,&geometry));
    vs->Release();gs->Release();ps->Release();
    ctx->OMSetRenderTargets(1,&view,nullptr);D3D11_VIEWPORT vp={0,0,64,64,0,1};ctx->RSSetViewports(1,&vp);
    ctx->VSSetShader(vertex,nullptr,0);ctx->GSSetShader(geometry,nullptr,0);ctx->PSSetShader(pixel,nullptr,0);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    float bg[]={0,0,0,1};ctx->ClearRenderTargetView(view,bg);ctx->Draw(3,0);
    ctx->OMSetRenderTargets(0,nullptr,nullptr);ctx->CopyResource(cpu,tex);
    D3D11_MAPPED_SUBRESOURCE m;good(ctx->Map(cpu,0,D3D11_MAP_READ,0,&m));
    auto corner=(unsigned char*)m.pData;auto p=corner+m.RowPitch*32+4*32;
    bool ok=p[0]==51&&p[1]==153&&p[2]==204&&!corner[0]&&!corner[1]&&!corner[2];
    printf("center=%u,%u,%u corner=%u,%u,%u\n",p[0],p[1],p[2],corner[0],corner[1],corner[2]);
    ctx->Unmap(cpu,0);ctx->ClearState();view->Release();tex->Release();cpu->Release();
    vertex->Release();geometry->Release();pixel->Release();ctx->Release();dev->Release();
    puts(ok?"d3d_triangle=PASS":"d3d_triangle=FAIL");return ok?0:2;
}
