#pragma once
// Included inside namespace gpu after fbFormat(). ClearRenderTargetView
// takes floats. A raw 16-byte fill preserves low bits past 2^24, signed
// extrema and all possible unsigned values. Restrict partial writes to
// the scissor rectangle, retaining the masked channels exactly.
static bool clearInteger67(I index,const void* data,DXGI_FORMAT format){
    auto& state=c->fb[c->draw];
    if(index<0||index>7)return false;
    auto out=state.output(index);
    if(!out||fbFormat(*out)!=format)return false;
    if(frameStatus(state)!=GL_FRAMEBUFFER_COMPLETE){fail(GL_INVALID_FRAMEBUFFER_OPERATION);return true;}
    auto mask=c->colorMasks[index];
    if(!mask)return true;
    auto& image=c->textures.at(out->tex);
    if(image.target!=GL_TEXTURE_2D||out->layered||out->scaled){fail();return true;}
    int64_t x=0,y=0,endX=out->width,endY=out->height;
    if(c->scissor){
        x=std::max<int64_t>(0,c->box[0]);y=std::max<int64_t>(0,c->box[1]);
        endX=std::min<int64_t>(endX,int64_t(c->box[0])+c->box[2]);
        endY=std::min<int64_t>(endY,int64_t(c->box[1])+c->box[3]);
    }
    if(endX<=x||endY<=y)return true;
    U left=U(x),top=out->height-U(endY),width=U(endX-x),height=U(endY-y);
    U pitch=width*16,rows=std::min(height,(1u<<20)/pitch);
    using Pixel=std::array<U,4>;
    Pixel value;memcpy(value.data(),data,16);
    vector<Pixel> fill;
    Ptr<Tex> staging;
    if(mask==15)fill.assign(size_t(width)*rows,value);
    else{
        D3D11_TEXTURE2D_DESC d={width,rows,1,1,format,{1,0},D3D11_USAGE_STAGING,0,
             D3D11_CPU_ACCESS_READ|D3D11_CPU_ACCESS_WRITE,0};
        if(!valid(c->dev->CreateTexture2D(&d,nullptr,&staging)))return true;
    }
    for(U row=0;row<height;row+=rows){
        U count=std::min(rows,height-row);
        D3D11_BOX box={left,top+row,0,left+width,top+row+count,1};
        if(mask==15){
            c->io->UpdateSubresource(image.mem.Get(),0,&box,fill.data(),pitch,0);
            ++c->stat.uploads;
        }else{
            c->io->CopySubresourceRegion(staging.Get(),0,0,0,0,image.mem.Get(),0,&box);
            D3D11_MAPPED_SUBRESOURCE m={};
            if(!valid(c->io->Map(staging.Get(),0,D3D11_MAP_READ_WRITE,0,&m)))return true;
            for(U j=0;j<count;j++){
                BYTE* dest=(BYTE*)m.pData+size_t(j)*m.RowPitch;
                for(U i=0;i<width;i++)for(U k=0;k<4;k++)if(mask&(1u<<k))memcpy(dest+16*i+4*k,&value[k],4);
            }
            c->io->Unmap(staging.Get(),0);++c->stat.reads;
            D3D11_BOX src={0,0,0,width,count,1};
            c->io->CopySubresourceRegion(image.mem.Get(),0,left,top+row,0,staging.Get(),0,&src);
            c->stat.copies+=2;
        }
    }
    return true;
}
