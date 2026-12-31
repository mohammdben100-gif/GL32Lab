#include <d3d11.h>
#include <wrl/client.h>
#include <cstdio>
#include <initializer_list>
using Microsoft::WRL::ComPtr;
int main(){
 ComPtr<ID3D11Device> d;ComPtr<ID3D11DeviceContext> ctx;
 D3D_FEATURE_LEVEL lv{};
 auto hr=D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,nullptr,0,7,&d,&lv,&ctx);
 printf("hr=%lx lvl=%x\n",hr,lv);if(FAILED(hr))return 2;
 for(auto format:{DXGI_FORMAT_R8G8B8A8_UNORM,DXGI_FORMAT_R8G8B8A8_UINT,DXGI_FORMAT_R8G8B8A8_SINT,DXGI_FORMAT_D24_UNORM_S8_UINT,DXGI_FORMAT_R32G32B32A32_UINT,DXGI_FORMAT_R32G32B32A32_SINT,DXGI_FORMAT_R32_UINT}){
 UINT mask=0;if(FAILED(d->CheckFormatSupport(format,&mask)))return 3;
 printf("format=%u support=%x 3d=%d RT=%d",format,mask,!!(mask&D3D11_FORMAT_SUPPORT_TEXTURE3D),!!(mask&D3D11_FORMAT_SUPPORT_RENDER_TARGET));
 for(int j:{1,2,4,8,16}){UINT n=0;hr=d->CheckMultisampleQualityLevels(format,j,&n);printf(" %d:%u(hr=%08lx)",j,n,hr);}
 puts("");}
 D3D11_TEXTURE3D_DESC td={64,64,4,1,DXGI_FORMAT_R8G8B8A8_UNORM,D3D11_USAGE_DEFAULT,D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE,0,0};
 ComPtr<ID3D11Texture3D> tex;ComPtr<ID3D11RenderTargetView> v;
 hr=d->CreateTexture3D(&td,nullptr,&tex);printf("3D create=%lx ",hr);
 if(SUCCEEDED(hr)){D3D11_RENDER_TARGET_VIEW_DESC r={};r.Format=td.Format;r.ViewDimension=D3D11_RTV_DIMENSION_TEXTURE3D;r.Texture3D={0,2,1};hr=d->CreateRenderTargetView(tex.Get(),&r,&v);printf("RT3Dslice=%lx\n",hr);}
}
