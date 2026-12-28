// SPDX-License-Identifier: MIT
#pragma once
#include "core.hpp"
#include <objidl.h>
#include <gdiplus.h>
#pragma comment(lib,"gdiplus.lib")
struct BitmapLibrary {
    ULONG_PTR token{};
    BitmapLibrary(){
        Gdiplus::GdiplusStartupInput init;
        if(Gdiplus::GdiplusStartup(&token,&init,nullptr)!=Gdiplus::Ok)
            throw std::runtime_error("Could not start GDI+");
    }
    ~BitmapLibrary(){Gdiplus::GdiplusShutdown(token);}
};
struct Materials {
    ComPtr<ID3D11ShaderResourceView> maps[3];
    void load(ID3D11Device*d,ID3D11DeviceContext*c){
        BitmapLibrary images;
        const char *scans[]={"metal_plate_02","concrete_wall_008","brushed_concrete"};
        const char *suffix[]={"_diff_2k.jpg","_nor_dx_2k.jpg","_arm_1k.jpg"};
        for(int k=0;k<3;k++){
            UINT n=k==2?1024:2048;
            D3D11_TEXTURE2D_DESC desc{};
            desc.Width=desc.Height=n;desc.ArraySize=3;desc.SampleDesc.Count=1;
            desc.MipLevels=k==2?11:12;desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
            desc.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
            desc.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
            ComPtr<ID3D11Texture2D> texture;
            HR(d->CreateTexture2D(&desc,nullptr,&texture));
            for(UINT i=0;i<3;i++){
                fs::path file=root/"assets"/(string(scans[i])+suffix[k]);
                Gdiplus::Bitmap bitmap(file.c_str(),FALSE);
                if(bitmap.GetWidth()!=n||bitmap.GetHeight()!=n)throw std::runtime_error("Check image "+file.string());
                Gdiplus::BitmapData pixels{};
                Gdiplus::Rect rectangle(0,0,n,n);
                if(bitmap.LockBits(&rectangle,Gdiplus::ImageLockModeRead,PixelFormat32bppARGB,&pixels)!=Gdiplus::Ok)
                    throw std::runtime_error("Could not decode "+file.filename().string());
                c->UpdateSubresource(texture.Get(),D3D11CalcSubresource(0,i,desc.MipLevels),nullptr,pixels.Scan0,pixels.Stride,0);
                bitmap.UnlockBits(&pixels);
            }
            HR(d->CreateShaderResourceView(texture.Get(),nullptr,&maps[k]));c->GenerateMips(maps[k].Get());
        }
    }
};
