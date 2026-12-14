#pragma once
#include <d3d11.h>
#include <fstream>
#include <string>
// Read the actual rendered swap-chain texture, independently of desktop occlusion.
inline bool CaptureBackbuffer(ID3D11Device* device, ID3D11DeviceContext* ctx, IDXGISwapChain* swap, const std::string& path) {
    ID3D11Texture2D* source=nullptr;
    if (FAILED(swap->GetBuffer(0,IID_PPV_ARGS(&source)))) return false;
    D3D11_TEXTURE2D_DESC desc; source->GetDesc(&desc);
    desc.Usage=D3D11_USAGE_STAGING; desc.BindFlags=0; desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ; desc.MiscFlags=0;
    ID3D11Texture2D* stage=nullptr;
    if (FAILED(device->CreateTexture2D(&desc,nullptr,&stage))) {source->Release();return false;}
    ctx->CopyResource(stage,source); source->Release();
    D3D11_MAPPED_SUBRESOURCE mapped;
    if (FAILED(ctx->Map(stage,0,D3D11_MAP_READ,0,&mapped))) {stage->Release();return false;}
    BITMAPFILEHEADER header={}; BITMAPINFOHEADER info={};
    header.bfType=0x4D42; header.bfOffBits=sizeof(header)+sizeof(info);header.bfSize=header.bfOffBits+desc.Width*desc.Height*4;
    info.biSize=sizeof(info);info.biWidth=desc.Width;info.biHeight=-(LONG)desc.Height;info.biPlanes=1;info.biBitCount=32;info.biCompression=BI_RGB;
    std::ofstream f(path,std::ios::binary);f.write((char*)&header,sizeof(header));f.write((char*)&info,sizeof(info));
    for(UINT y=0;y<desc.Height;y++) for(UINT x=0;x<desc.Width;x++) {
        const unsigned char* pixel=(unsigned char*)mapped.pData+y*mapped.RowPitch+x*4;
        unsigned char bgra[]={pixel[2],pixel[1],pixel[0],255};f.write((char*)bgra,4);
    }
    ctx->Unmap(stage,0);stage->Release();return f.good();
}
