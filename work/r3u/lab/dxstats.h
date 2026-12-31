#pragma once
struct DXStats {
 unsigned size=sizeof(DXStats),vendor=0,device=0,level=0,msaa=0,draws=0,geometry=0,stream=0,compiled=0,layouts=0,uploads=0,reads=0,copies=0,lookups=0,binds=0;
 unsigned ssaa=0,resolves=0;
 long lastHR=0;
};
using DXInfo=BOOL (WINAPI*)(DXStats*);
