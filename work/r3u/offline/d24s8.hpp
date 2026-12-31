#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <limits>
// D24 in the low 24 bits, S8 in the upper byte. Origin for pixel rectangles
// is GL lower left. Data rows are top down as returned by ID3D11DeviceContext::Map.
// Source and destination must be independent snapshots. No scaling or resolving.
namespace offline67 {
struct Plane {uint32_t* data; size_t words,pitch; int width,height,cols,rows;};
struct Rect {int x0,y0,x1,y1;};
inline bool valid(const Plane& p) {
    if(!p.data||p.width<=0||p.height<=0||p.width>8192||p.height>8192)return false;
    if(!((p.cols==1&&p.rows==1)||(p.cols==2&&(p.rows==1||p.rows==2))||(p.cols==4&&p.rows==2)))return false;
    return p.pitch>=size_t(p.width*p.cols)&&p.pitch<=p.words/size_t(p.height*p.rows);
}
inline bool copyPlane(const Plane& a,const Plane& b,Rect src,Rect dst,Rect scissor,bool depth,bool stencil) {
    using i64=int64_t;
    if(!valid(a)||!valid(b)||a.data==b.data||a.cols!=b.cols||a.rows!=b.rows)return false;
    i64 sx=i64(src.x1)-src.x0, sy=i64(src.y1)-src.y0;
    i64 dx=i64(dst.x1)-dst.x0, dy=i64(dst.y1)-dst.y0;
    if((sx!=dx&&sx!=-dx)||(sy!=dy&&sy!=-dy))return false;
    if(!dx||!dy||(!depth&&!stencil))return true;
    int x0=std::max({0,scissor.x0,std::min(dst.x0,dst.x1)});
    int y0=std::max({0,scissor.y0,std::min(dst.y0,dst.y1)});
    int x1=std::min({b.width,scissor.x1,std::max(dst.x0,dst.x1)});
    int y1=std::min({b.height,scissor.y1,std::max(dst.y0,dst.y1)});
    if(x0>=x1||y0>=y1)return true;
    const uint32_t keep=(depth?0:0xffffffu)|(stencil?0:0xff000000u);
    const i64 bx=sx==dx?i64(src.x0)-dst.x0:i64(src.x0)+dst.x0-1;
    const i64 by=sy==dy?i64(src.y0)-dst.y0:i64(src.y0)+dst.y0-1;
    for(int y=y0;y<y1;y++){
        i64 ay=by+(dy==sy?y:-y);
        if(ay<0||ay>=a.height)continue;
        for(int j=0;j<a.rows;j++){
            const uint32_t* from=a.data+size_t((a.height-1-ay)*a.rows+j)*a.pitch;
            uint32_t* to=b.data+size_t((b.height-1-y)*b.rows+j)*b.pitch;
            for(int x=x0;x<x1;x++){
                i64 ax=bx+(dx==sx?x:-x);
                if(ax<0||ax>=a.width)continue;
                for(int k=0;k<a.cols;k++){
                    auto& v=to[x*b.cols+k];
                    auto z=from[ax*a.cols+k];
                    v=(v&keep)|(z&~keep);
                }
            }
        }
    }
    return true;
}
}
